// Copyright (C) 2020 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only WITH Qt-GPL-exception-1.0
// Qt-Security score:significant

#include "qqmljsimporter_p.h"
#include "qqmljstypedescriptionreader_p.h"
#include "qqmljstypereader_p.h"
#include "qqmljsimportvisitor_p.h"
#include "qqmljslogger_p.h"
#include "qqmljsutils_p.h"

#include <QtQml/private/qqmlimportresolver_p.h>

#include <QtCore/qfileinfo.h>
#include <QtCore/qdiriterator.h>

QT_BEGIN_NAMESPACE

using namespace Qt::StringLiterals;

static const QLatin1String SlashQmldir        = QLatin1String("/qmldir");
static const QLatin1String PluginsDotQmltypes = QLatin1String("plugins.qmltypes");
static const QLatin1String JsrootDotQmltypes  = QLatin1String("jsroot.qmltypes");


QQmlJS::Import::Import(QString prefix, QString name, QTypeRevision version, bool isFile,
                       bool isDependency) :
      m_prefix(std::move(prefix)),
      m_name(std::move(name)),
      m_version(version),
      m_isFile(isFile),
      m_isDependency(isDependency)
{
}

bool QQmlJS::Import::isValid() const
{
    return !m_name.isEmpty();
}

static const QString prefixedName(const QString &prefix, const QString &name)
{
    Q_ASSERT(!prefix.endsWith(u'.'));
    return prefix.isEmpty() ? name : (prefix  + QLatin1Char('.') + name);
}

static QString ensureSlashQmldir(const QString &path)
{
    if (path.endsWith(SlashQmldir))
        return path;
    if (path.endsWith(u'/'))
        return path + "qmldir"_L1;
    return path + SlashQmldir;
}

QQmlDirParser QQmlJSImporter::createQmldirParserForFile(const QString &filename, Import *import)
{
    Q_ASSERT(import);
    QFile f(filename);
    QQmlDirParser parser;
    if (f.open(QFile::ReadOnly)) {
        parser.parse(QString::fromUtf8(f.readAll()));
        import->warnings.append(parser.errors(filename));
    } else {
        import->warnings.append({
            QStringLiteral("Could not open qmldir file: ") + filename,
            QtWarningMsg,
            QQmlJS::SourceLocation()
        });
    }

    return parser;
}

void QQmlJSImporter::readQmltypes(const QString &filename, Import *result)
{
    const QFileInfo fileInfo(filename);
    if (!fileInfo.exists()) {
        result->warnings.append({
                              QStringLiteral("QML types file does not exist: ") + filename,
                              QtWarningMsg,
                              QQmlJS::SourceLocation()
                          });
        return;
    }

    if (fileInfo.isDir()) {
        result->warnings.append({
                              QStringLiteral("QML types file cannot be a directory: ") + filename,
                              QtWarningMsg,
                              QQmlJS::SourceLocation()
                          });
        return;
    }

    QFile file(filename);
    if (!file.open(QFile::ReadOnly)) {
        result->warnings.append({
                              QStringLiteral("QML types file cannot be opened: ") + filename,
                              QtWarningMsg,
                              QQmlJS::SourceLocation()
                          });
        return;
    }

    QQmlJSTypeDescriptionReader reader { filename, QString::fromUtf8(file.readAll()) };
    QStringList dependencyStrings;
    auto succ = reader(&result->objects, &dependencyStrings);
    if (!succ)
        result->warnings.append({ reader.errorMessage(), QtCriticalMsg, QQmlJS::SourceLocation() });

    const QString warningMessage = reader.warningMessage();
    if (!warningMessage.isEmpty())
        result->warnings.append({ warningMessage, QtWarningMsg, QQmlJS::SourceLocation() });

    if (dependencyStrings.isEmpty())
        return;

    result->warnings.append({
                          QStringLiteral("Found deprecated dependency specifications in %1."
                                         "Specify dependencies in qmldir and use qmltyperegistrar "
                                         "to generate qmltypes files without dependencies.")
                                .arg(filename),
                          QtWarningMsg,
                          QQmlJS::SourceLocation()
                      });

    for (const QString &dependency : std::as_const(dependencyStrings)) {
        const auto blank = dependency.indexOf(u' ');
        if (blank < 0) {
            result->dependencies.append(
                    QQmlDirParser::Import(dependency, {}, QQmlDirParser::Import::Default));
            continue;
        }

        const QString module = dependency.left(blank);
        const QString versionString = dependency.mid(blank + 1).trimmed();
        if (versionString == QStringLiteral("auto")) {
            result->dependencies.append(
                    QQmlDirParser::Import(module, {}, QQmlDirParser::Import::Auto));
            continue;
        }

        const auto dot = versionString.indexOf(u'.');

        const QTypeRevision version = dot < 0
                ? QTypeRevision::fromMajorVersion(versionString.toUShort())
                : QTypeRevision::fromVersion(versionString.left(dot).toUShort(),
                                             versionString.mid(dot + 1).toUShort());

        result->dependencies.append(
                QQmlDirParser::Import(module, version, QQmlDirParser::Import::Default));
    }
}

static QString internalName(const QQmlJSScope::ConstPtr &scope)
{
    if (const auto *factory = scope.factory())
        return factory->internalName();
    return scope->internalName();
}

static QString filePath(const QQmlJSScope::ConstPtr &scope)
{
    if (const auto *factory = scope.factory())
        return factory->filePath();
    return scope->filePath();
}

static QString moduleName(const QQmlJSScope::ConstPtr &scope)
{
    if (const auto *factory = scope.factory())
        return factory->moduleName();
    return scope->moduleName();
}

static bool isComposite(const QQmlJSScope::ConstPtr &scope)
{
    // The only thing the factory can do is load a composite type.
    return scope.factory() || scope->isComposite();
}

static QStringList aliases(const QQmlJSScope::ConstPtr &scope)
{
    return isComposite(scope)
        ? QStringList()
        : scope->aliases();
}

/*!
    \class QQmlJSImporter
    \internal
*/
QQmlJSImporter::QQmlJSImporter(const QStringList &importPaths, QQmlJSResourceFileMapper *mapper,
                               QQmlJSImporterFlags flags)
    : m_importPaths(importPaths),
      m_mapper(mapper),
      m_flags(flags),
      m_importVisitor([](QQmlJS::AST::Node *rootNode, QQmlJSImporter *self,
                         const ImportVisitorPrerequisites &p) {
          auto visitor = std::unique_ptr<QQmlJS::AST::BaseVisitor>(new QQmlJSImportVisitor(
                  self, p.m_logger, p.m_implicitImportDirectory, p.m_qmldirFiles));
          QQmlJS::AST::Node::accept(rootNode, visitor.get());
      })
{
}

static QString resolvePreferredPath(const QString &qmldirPath, const QString &prefer,
                                    const QQmlJSResourceFileMapper *mapper)
{
    if (prefer.isEmpty())
        return qmldirPath;

    if (!prefer.endsWith(u'/')) {
        qWarning() << "Ignoring invalid prefer path" << prefer << "(has to end with slash)";
        return qmldirPath;
    }

    if (prefer.startsWith(u':')) {
        // Resource path: Resolve via resource file mapper if possible.
        if (!mapper)
            return qmldirPath;

        Q_ASSERT(prefer.endsWith(u'/'));
        const auto entry = mapper->entry(
                QQmlJSResourceFileMapper::resourceFileFilter(ensureSlashQmldir(prefer.mid(1))));

        // This can be empty if the .qrc files does not belong to this module.
        // In that case we trust the given qmldir file.
        return entry.filePath.endsWith(SlashQmldir)
                ? entry.filePath
                : qmldirPath;
    }

    // Host file system path. This should be rare. We don't generate it.
    const QFileInfo f(ensureSlashQmldir(prefer));
    const QString canonical = f.canonicalFilePath();
    if (canonical.isEmpty())
        return qmldirPath;
    return canonical;
}

QQmlJSImporter::Import QQmlJSImporter::readQmldir(const QString &modulePath)
{
    Import result;
    const QString moduleQmldirPath = ensureSlashQmldir(modulePath);
    auto reader = createQmldirParserForFile(moduleQmldirPath, &result);

    const QString resolvedQmldirPath
            = resolvePreferredPath(moduleQmldirPath, reader.preferredPath(), m_mapper);
    if (resolvedQmldirPath != moduleQmldirPath)
        reader = createQmldirParserForFile(resolvedQmldirPath, &result);

    // Leave the trailing slash
    Q_ASSERT(resolvedQmldirPath.endsWith(SlashQmldir));
    QStringView resolvedPath = QStringView(resolvedQmldirPath).chopped(SlashQmldir.size() - 1);

    result.name = reader.typeNamespace();

    result.isStaticModule = reader.isStaticModule();
    result.isSystemModule = reader.isSystemModule();
    result.hasPlugins = !reader.plugins().isEmpty();
    result.hasTypeInfo = !reader.typeInfos().isEmpty();
    result.hasQmldirComponentsOrScripts =
            !reader.components().isEmpty() || !reader.scripts().isEmpty();
    result.type = Import::Qmldir;
    result.imports.append(reader.imports());
    result.dependencies.append(reader.dependencies());
    result.exports.append(reader.exports());

    if (result.isSystemModule) {
        // Import jsroot first, so that the builtins override it.
        const QString jsrootPath = resolvedPath + JsrootDotQmltypes;
        if (QFile::exists(jsrootPath)) {
            readQmltypes(jsrootPath, &result);
        } else {
            result.warnings.append({
                QStringLiteral("System module at %1 does not contain jsroot.qmltypes")
                                             .arg(resolvedPath),
                QtWarningMsg,
                QQmlJS::SourceLocation()
            });
        }
    }

    const auto typeInfos = reader.typeInfos();
    for (const auto &typeInfo : typeInfos) {
        const QString typeInfoPath = QFileInfo(typeInfo).isRelative()
                ? resolvedPath + typeInfo
                : typeInfo;
        readQmltypes(typeInfoPath, &result);
    }

    if (typeInfos.isEmpty() && !reader.plugins().isEmpty()) {
        const QString defaultTypeInfoPath = resolvedPath + PluginsDotQmltypes;
        if (QFile::exists(defaultTypeInfoPath)) {
            result.warnings.append({
                                  QStringLiteral("typeinfo not declared in qmldir file: ")
                                    + defaultTypeInfoPath,
                                  QtWarningMsg,
                                  QQmlJS::SourceLocation()
                              });
            readQmltypes(defaultTypeInfoPath, &result);
        }
    }

    QHash<QString, QQmlJSExportedScope> qmlComponents;
    const auto components = reader.components();
    for (auto it = components.begin(), end = components.end(); it != end; ++it) {
        const QString filePath = resolvedPath + it->fileName;
        if (!QFile::exists(filePath)) {
            result.warnings.append({
                                  it->fileName + QStringLiteral(" is listed as component in ")
                                        + resolvedQmldirPath
                                        + QStringLiteral(" but does not exist.\n"),
                                  QtWarningMsg,
                                  QQmlJS::SourceLocation()
                              });
            continue;
        }

        auto mo = qmlComponents.find(it->fileName);
        if (mo == qmlComponents.end()) {
            QQmlJSScope::Ptr imported = localFile2QQmlJSScope(filePath);
            if (auto factory = imported.factory())
                factory->setIsSingleton(it->singleton);
            else
                imported->setIsSingleton(it->singleton);
            mo = qmlComponents.insert(it->fileName, {imported, QList<QQmlJSScope::Export>() });
        }

        mo->exports.append(QQmlJSScope::Export(
                               reader.typeNamespace(), it.key(), it->version, QTypeRevision()));
    }
    for (auto it = qmlComponents.begin(), end = qmlComponents.end(); it != end; ++it)
        result.objects.append(it.value());

    const auto scripts = reader.scripts();
    for (const auto &script : scripts) {
        const QString filePath = resolvedPath + script.fileName;
        auto mo = result.scripts.find(script.fileName);
        if (mo == result.scripts.end())
            mo = result.scripts.insert(script.fileName, { localFile2QQmlJSScope(filePath), {} });

        mo->exports.append(QQmlJSScope::Export(
                               reader.typeNamespace(), script.nameSpace,
                               script.version, QTypeRevision()));
    }
    return result;
}

static QList<QQmlJS::Export> createExports(const QString &name)
{
    QList<QQmlJS::Export> exports;
    const bool hasExport = name.front().isUpper();
    if (hasExport)
        exports << QQmlJSScope::Export(QString(), name, QTypeRevision(), QTypeRevision());
    return exports;
}

QQmlJSImporter::Import QQmlJSImporter::readDirectory(const QString &directory)
{
    Import import;
    import.type = Import::Directory;
    if (directory.startsWith(u':')) {
        if (m_mapper) {
            const auto resources = m_mapper->filter(
                        QQmlJSResourceFileMapper::resourceQmlDirectoryFilter(directory.mid(1)));
            for (const auto &entry : resources) {
                const QString name = QFileInfo(entry.resourcePath).baseName();
                import.objects.append(
                        { localFile2QQmlJSScope(entry.filePath), createExports(name) });
            }
        } else {
            qWarning() << "Cannot read files from resource directory" << directory
                       << "because no resource file mapper was provided";
        }

        return import;
    }

    // The engine doesn't really care whether a file is hidden, so we need to include them
    QDirListing::IteratorFlags listingFlags = QDirListing::IteratorFlag::Default
            | QDirListing::IteratorFlag::IncludeHidden
            | QDirListing::IteratorFlag::FilesOnly;
    QDirListing dirListing(
            directory,
            QStringList() << QLatin1String("*.qml"),
            listingFlags
    );
    for (const QDirListing::DirEntry &entry: dirListing) {
        QString name = entry.completeBaseName();

        // .ui.qml is fine
        if (name.endsWith(u".ui"))
            name = name.chopped(3);

        // Names with dots in them cannot be imported either.
        if (name.contains(u'.'))
            continue;

        import.objects.append({ localFile2QQmlJSScope(entry.filePath()), createExports(name) });
    }
    return import;
}

/*!
 * \internal
 * Like the engine, resolve an import version that lacks a minor version to the
 * latest version of the module that matches it.
 */
std::optional<QTypeRevision> QQmlJSImporter::resolveImportVersion(const Import &import,
                                                                  QTypeRevision version)
{
    // Can't import something that has only a minor version.
    Q_ASSERT(version.hasMajorVersion() || !version.hasMinorVersion());

    QTypeRevision resolved;
    bool hasVersions = false;
    const auto resolve = [&](const auto &exports, const auto &getVersion) {
        for (const auto &exportEntry : exports) {
            const QTypeRevision exportVersion = getVersion(exportEntry);
            if (!exportVersion.hasMajorVersion())
                continue;
            hasVersions = true;
            if (version.hasMajorVersion() && exportVersion.majorVersion() != version.majorVersion())
                continue;

            if (version.hasMinorVersion() && exportVersion >= version) {
                resolved = version;
                return true; // Found a definite answer. No more searching necessary.
            }

            if (!resolved.isValid() || exportVersion > resolved)
                resolved = exportVersion;
        }

        // There may be a better match down the line.
        return false;
    };

    if (resolve(import.exports, [](const QQmlDirParser::Export &e) { return e; }))
        return resolved;

    // The explicit export versions can be overridden by individual components if those
    // declare higher versions. That's not intentional but history dictates it.
    const auto scopeExportVersion = [](const QQmlJSScope::Export &e) { return e.version(); };
    for (const QQmlJSExportedScope &object : import.objects) {
        if (resolve(object.exports, scopeExportVersion))
            return resolved;
    }
    for (const QQmlJSExportedScope &script : import.scripts) {
        if (resolve(script.exports, scopeExportVersion))
            return resolved;
    }

    if (resolved.isValid())
        return resolved;

    // Nothing matches.
    // a module that declares no components or scripts in its qmldir may still be importable.
    if (import.type != Import::Qmldir || import.hasQmldirComponentsOrScripts)
        return std::nullopt;

    // Pure redirection: accept any version.
    if (!import.hasPlugins && (!import.imports.isEmpty() || import.hasTypeInfo))
        return version;

    if (import.hasPlugins && !hasVersions)
        return version;

    return std::nullopt;
}

static QString moduleWithVersion(const QString &module, QTypeRevision version)
{
    if (version.hasMajorVersion() && version.hasMinorVersion()) {
        return u"%1 %2.%3"_s.arg(module, QString::number(version.majorVersion()),
                                 QString::number(version.minorVersion()));
    }
    if (version.hasMajorVersion())
        return u"%1 %2"_s.arg(module, QString::number(version.majorVersion()));
    return module;
}

/*!
 * \internal
 * Imports the "depends" and "import" entries of an import. Returns false if any "import" entry
 * we load cannot be imported: a non-optional one, or a default one if useOptionalImports() is
 * set. The engine doesn't load "depends" entries, so we don't check those.
 */
bool QQmlJSImporter::importDependencies(const QQmlJSImporter::Import &import, quint8 precedence,
                                        QQmlJSImporter::AvailableTypes *types,
                                        const QString &prefix, QTypeRevision resolvedVersion,
                                        QTypeRevision searchVersion, bool isDependency)
{
    // Import the dependencies with an invalid prefix. The prefix will never be matched by actual
    // QML code but the C++ types will be visible.
    for (auto const &dependency : std::as_const(import.dependencies)) {
        importHelper(dependency.module, types, precedence + 1, QString(), dependency.version,
                     dependency.version, true);
    }

    bool allImported = true;
    bool hasOptionalImports = false;
    for (auto const &moduleImport : std::as_const(import.imports)) {
        if (moduleImport.flags & QQmlDirParser::Import::Optional) {
            hasOptionalImports = true;
            if (!useOptionalImports()) {
                continue;
            }

            if (!(moduleImport.flags & QQmlDirParser::Import::OptionalDefault))
                continue;
        }

        const bool isAuto = moduleImport.flags & QQmlDirParser::Import::Auto;
        const QTypeRevision importVersion = isAuto ? resolvedVersion : moduleImport.version;
        const bool imported = importHelper(
                moduleImport.module, types, precedence + 1, isDependency ? QString() : prefix,
                importVersion, isAuto ? searchVersion : moduleImport.version, isDependency);

        // Only non-optional imports and, with useOptionalImports(), default ones get here.
        // Don't fail the import over them.
        if (!imported) {
            allImported = false;
            types->warnings.append({
                u"Failed to import %1, which is imported by %2."_s.arg(
                        moduleWithVersion(moduleImport.module, importVersion), import.name),
                QtWarningMsg, QQmlJS::SourceLocation()
            });
        }
    }

    if (hasOptionalImports && !useOptionalImports()) {
        types->warnings.append({
            u"%1 uses optional imports which are not supported. Some types might not be found."_s
                                          .arg(import.name),
            QtCriticalMsg, QQmlJS::SourceLocation()
        });
    }

    return allImported;
}

static bool isVersionAllowed(const QQmlJSScope::Export &exportEntry,
                             const QQmlJS::Import &importDescription)
{
    const QTypeRevision importVersion = importDescription.version();
    const QTypeRevision exportVersion = exportEntry.version();
    if (!importVersion.hasMajorVersion())
        return true;
    if (importVersion.majorVersion() != exportVersion.majorVersion())
        return false;
    return !importVersion.hasMinorVersion()
            || exportVersion.minorVersion() <= importVersion.minorVersion();
}

void QQmlJSImporter::insertAliases(const QQmlJS::ContextualType &type,
                                   QQmlJSImporter::AvailableTypes *types)
{
    const QStringList cppAliases = aliases(type.scope);
    for (const QString &alias : cppAliases)
        types->cppNames.setType(alias, type);
};

void QQmlJSImporter::insertExport(const QQmlJS::ContextualType &type,
                                  const QQmlJS::Export &valExport, const QString &qmlName,
                                  QHash<QString, QList<QQmlJSScope::Export>> *seenExports,
                                  QQmlJSImporter::AvailableTypes *types) const
{
    if (m_flags.testFlag(TolerateFileSelectors)) {
        if (const QString fileSelector = QQmlJSUtils::fileSelectorFor(type.scope);
            !fileSelector.isEmpty()) {
            types->qmlNames.setFileSelectedType(fileSelector, qmlName, type);
            // If no other variant exists (with either a different or no file selector),
            // insert the current one.
            // A later non-selected variant will replace this entry.
            if (!types->qmlNames.hasType(qmlName)) {
                types->qmlNames.setType(qmlName, type);
                (*seenExports)[qmlName].append(valExport);
            }
            return;
        }
    }
    types->qmlNames.setType(qmlName, type);
    (*seenExports)[qmlName].append(valExport);
}

QQmlJSScope::Export
QQmlJSImporter::resolveConflictingExports(const QQmlJS::Import &importDescription,
                                          const QQmlJSExportedScope &val, quint8 precedence,
                                          QHash<QString, QList<QQmlJSScope::Export>> *seenExports,
                                          QQmlJSImporter::AvailableTypes *types)
{
    QQmlJSScope::Export bestExport;

    for (const auto &valExport : val.exports) {
        const QString qmlName = prefixedName(importDescription.prefix(), valExport.type());
        if (!isVersionAllowed(valExport, importDescription))
            continue;

        // Even if the QML name is overridden by some other type, we still want
        // to insert the C++ type, with the highest revision available.
        if (!bestExport.isValid() || valExport.version() > bestExport.version())
            bestExport = valExport;

        auto insertExportWithConflict = [&](const QQmlJSImportedScope &conflicting) {
            // The same set of exports can declare the same name multiple times for different
            // versions. That's the common thing and we would just continue here when we hit
            // it again after having inserted successfully once.
            // However, it can also declare *different* names. Then we need to do the whole
            // thing again.
            if (conflicting.scope == val.scope && conflicting.revision == valExport.version())
                return;

            const SeenVersion seenVersion = computeSeenVersion(
                    importDescription, seenExports->value(qmlName), valExport.version());

            insertExportWithConflictingVersion(val, precedence, qmlName, valExport,
                                               conflicting.scope, seenExports, types, seenVersion);
        };

        if (const auto it = types->qmlNames.types().find(qmlName);
            it != types->qmlNames.types().end()) {
            insertExportWithConflict(*it);
            continue;
        }

        const auto [it, end] = types->qmlNames.fileSelectionsEqualRange(qmlName);
        if (it == end) {
            insertExport({ val.scope, valExport.version(), precedence }, valExport, qmlName,
                         seenExports, types);
            continue;
        }
        insertExportWithConflict(it->type);
    }
    return bestExport;
}

QQmlJSImporter::SeenVersion
QQmlJSImporter::computeSeenVersion(const QQmlJS::Import &importDescription,
                                   const QList<QQmlJS::Export> &existingExports,
                                   QTypeRevision valExportVersion) const
{
    QQmlJSImporter::SeenVersion seenVersion = LowerVersion;
    for (const QQmlJSScope::Export &entry : existingExports) {
        if (!isVersionAllowed(entry, importDescription))
            continue;

        if (valExportVersion < entry.version()) {
            seenVersion = HigherVersion;
            break;
        }

        if (seenVersion == LowerVersion && valExportVersion == entry.version())
            seenVersion = SameVersion;
    }
    return seenVersion;
}

void QQmlJSImporter::insertExportWithConflictingVersion(
        const QQmlJSExportedScope &val, quint8 precedence, const QString &qmlName,
        const QQmlJSScope::Export &valExport, const QQmlJSScope::ConstPtr &scope,
        QHash<QString, QList<QQmlJSScope::Export>> *seenExports,
        QQmlJSImporter::AvailableTypes *types, SeenVersion seenVersion) const
{
    auto onDuplicateImport = [&]() {
        types->warnings.append({ QStringLiteral("Ambiguous type detected. "
                                                "%1 %2.%3 is defined multiple times.")
                                         .arg(qmlName,
                                              QString::number(valExport.version().majorVersion()),
                                              QString::number(valExport.version().minorVersion())),
                                 QtCriticalMsg, QQmlJS::SourceLocation() });

        // Invalidate the type. We don't know which one to use.
        types->qmlNames.clearType(qmlName);
    };
    switch (seenVersion) {
    case LowerVersion:
        insertExport({ val.scope, valExport.version(), precedence }, valExport, qmlName,
                     seenExports, types);
        return;
    case SameVersion: {
        if (!m_flags.testAnyFlag(QQmlJSImporterFlag::TolerateFileSelectors) || !scope) {
            onDuplicateImport();
            return;
        }
        if (const QString fileSelector = QQmlJSUtils::fileSelectorFor(val.scope);
            !fileSelector.isEmpty()) {
            types->qmlNames.setFileSelectedType(fileSelector, qmlName,
                                                { val.scope, valExport.version(), precedence });
            // Ensure type is found if there are no non-file selected versions
            if (!types->qmlNames.hasType(qmlName)) {
                types->qmlNames.setType(qmlName,
                                        { val.scope, valExport.version(), precedence });
                (*seenExports)[qmlName].append(valExport);
            }
            return;
        }
        if (!QQmlJSUtils::fileSelectorFor(scope).isEmpty()) {
            // the first scope we saw is file selected, update to the new one without file selector
            types->qmlNames.setType(qmlName, { val.scope, valExport.version(), precedence });
            (*seenExports)[qmlName].append(valExport);
            return;
        }
        onDuplicateImport();
        return;
    }
    case HigherVersion:
        return;
    }
}

void QQmlJSImporter::insertExports(const QQmlJS::Import &importDescription,
                                   const QQmlJSExportedScope &val, const QString &cppName,
                                   quint8 precedence,
                                   QHash<QString, QList<QQmlJSScope::Export>> *seenExports,
                                   QQmlJSImporter::AvailableTypes *types)
{
    const QQmlJSScope::Export bestExport =
            resolveConflictingExports(importDescription, val, precedence, seenExports, types);
    const QTypeRevision bestRevision =
            bestExport.isValid() ? bestExport.revision() : QTypeRevision::zero();
    const QQmlJS::ContextualType contextualType{ val.scope, bestRevision, precedence };
    types->cppNames.setType(cppName, contextualType);

    insertAliases(contextualType, types);

    const QTypeRevision bestVersion =
            bestExport.isValid() ? bestExport.version() : QTypeRevision::zero();
    types->qmlNames.setType(prefixedName(internalPrefix, cppName),
                            { val.scope, bestVersion, precedence });
};

void QQmlJSImporter::processImport(const QQmlJS::Import &importDescription,
                                   const QQmlJSImporter::Import &import, quint8 precedence,
                                   QQmlJSImporter::AvailableTypes *types)
{
    QHash<QString, QList<QQmlJSScope::Export>> seenExports;

    // Empty type means "this is the prefix"
    if (!importDescription.prefix().isEmpty())
        types->qmlNames.setType(importDescription.prefix(), { {}, precedence });

    if (!importDescription.isDependency()) {
        // Add a marker to show that this module has been imported
        types->qmlNames.setType(prefixedName(modulePrefix, importDescription.name()),
                                { {}, precedence });

        if (import.isStaticModule)
            types->staticModules << import.name;

        if (import.isSystemModule)
            types->hasSystemModule = true;

        types->warnings.append(import.warnings);
    }

    for (auto it = import.scripts.begin(); it != import.scripts.end(); ++it) {
        // You cannot have a script without an export
        Q_ASSERT(!it->exports.isEmpty());
        insertExports(importDescription, *it, prefixedName(anonPrefix, internalName(it->scope)),
                      precedence, &seenExports, types);
    }

    // Like the engine, prefer C++ types over QML types of the same name in the same module.
    QSet<QString> cppExportNames;
    for (const auto &val : import.objects) {
        if (isComposite(val.scope))
            continue;
        for (const auto &valExport : val.exports) {
            if (isVersionAllowed(valExport, importDescription))
                cppExportNames.insert(valExport.type());
        }
    }

    // add objects
    for (const auto &object : import.objects) {
        const bool composite = isComposite(object.scope);
        const QString cppName = composite
                ? prefixedName(anonPrefix, internalName(object.scope))
                : internalName(object.scope);

        // Remove all exports of composite types that clash with exports of
        // non-composite types. These exports of composite types are invisible.
        // TODO: We should probably warn about this, but first we need to fix
        //       QtQuick.Dialogs not to do this anymore (see QTBUG-151326).
        QQmlJSExportedScope val = object;
        if (composite) {
            val.exports.removeIf([&](const QQmlJSScope::Export &valExport) {
                return cppExportNames.contains(valExport.type());
            });
        }

        if (val.exports.isEmpty()) {
            // Opaque placeholders must not shadow the real type of a dependency
            if (!object.scope.factory() && object.scope->isOpaqueType() // current is opaque
                && types->cppNames.hasType(cppName) // there already is an entry for the type
                && !types->cppNames.type(cppName).scope->isOpaqueType()) { // and it's not opaque
                continue;
            }
            const QQmlJS::ContextualType unresolvableDummyName{ val.scope, QTypeRevision(),
                                                                precedence };
            types->qmlNames.setType(prefixedName(internalPrefix, cppName), unresolvableDummyName);
            types->cppNames.setType(cppName, unresolvableDummyName);
            insertAliases(unresolvableDummyName, types);
        } else {
            insertExports(importDescription, val, cppName, precedence, &seenExports, types);
        }
    }

    /* We need to create a temporary AvailableTypes instance here to make builtins available as
       QQmlJSScope::resolveTypes relies on them being available. They cannot be part of the regular
       types as they would keep overwriting existing types when loaded from cache.
       This is only a problem with builtin types as only builtin types can be overridden by any
       sibling import. Consider the following qmldir:

       module Things
       import QtQml 2.0
       import QtQuick.LocalStorage auto

       The module "Things" sees QtQml's definition of Qt, not the builtins', even though
       QtQuick.LocalStorage does not depend on QtQml and is imported afterwards. Conversely:

       module Stuff
       import ModuleOverridingQObject
       import QtQuick

       The module "Stuff" sees QtQml's definition of QObject (via QtQuick), even if
       ModuleOverridingQObject has overridden it.
    */

    QQmlJSImporter::AvailableTypes tempTypes(builtinImportHelper().cppNames);
    tempTypes.cppNames.addTypes(types->cppNames);

    // At present, there are corner cases that couldn't be resolved in a single
    // pass of resolveTypes() (e.g. QQmlEasingEnums::Type). However, such cases
    // only happen when enumerations are involved, thus the strategy is to
    // resolve enumerations (which can potentially create new child scopes)
    // before resolving the type fully
    const QQmlJSScope::ConstPtr arrayType = tempTypes.cppNames.type(u"Array"_s).scope;
    for (auto it = import.objects.begin(); it != import.objects.end(); ++it) {
        if (!it->scope.factory()) {
            QQmlJSScope::resolveEnums(it->scope, tempTypes.cppNames);
            QQmlJSScope::resolveList(it->scope, arrayType);
        }
    }

    for (const auto &val : std::as_const(import.objects)) {
        // Otherwise we have already done it in localFile2ScopeTree()
        if (!val.scope.factory() && val.scope->baseType().isNull()) {

            // ignore the scope currently analyzed by QQmlJSImportVisitor, as its only populated
            // after importing the implicit directory.
            if (val.scope->baseTypeName() == s_inProcessMarker)
                continue;

            // If the base type is still null despite m_importFiles containing the type,
            // it cannot be resolved and there's nothing we can do about it here.
            if (m_importedFiles.contains(
                        QQmlJSUtils::qmlBuildPathFromSourcePath(m_mapper, val.scope->filePath()))) {
                continue;
            }

            // Composite types use QML names, and we should have resolved those already.
            // ... except that old qmltypes files might specify composite types with C++ names.
            // Warn about those.
            if (val.scope->isComposite()) {
                types->warnings.append({
                    QStringLiteral("Found incomplete composite type %1. Do not use qmlplugindump.")
                                      .arg(val.scope->internalName()),
                    QtWarningMsg,
                    QQmlJS::SourceLocation()
                });
            }

            QQmlJSScope::resolveNonEnumTypes(val.scope, tempTypes.cppNames);
        }
    }
}

/*!
 * \internal
 * Imports builtins, but only the subset hardcoded into the parser.
 */
QQmlJSImporter::ImportedTypes QQmlJSImporter::importHardCodedBuiltins()
{
    const auto builtins = builtinImportHelper();

    QQmlJS::ContextualTypes result(
            QQmlJS::ContextualTypes::QML, {}, {}, builtins.cppNames.arrayType());
    for (const QString hardcoded : {
            "void"_L1, "int"_L1, "bool"_L1, "double"_L1, "real"_L1, "string"_L1, "url"_L1,
            "date"_L1, "regexp"_L1, "rect"_L1, "point"_L1, "size"_L1, "variant"_L1, "var"_L1,
         }) {

        const auto type = builtins.qmlNames.type(hardcoded);
        Q_ASSERT(type.scope);
        result.setType(hardcoded, { type, quint8(QQmlJS::PrecedenceValues::Default) });
    }

    return ImportedTypes(std::move(result), {});
}


QQmlJSImporter::AvailableTypes QQmlJSImporter::builtinImportHelper()
{
    if (m_builtins)
        return *m_builtins;

    AvailableTypes builtins(QQmlJS::ContextualTypes(QQmlJS::ContextualTypes::INTERNAL, {}, {}, {}));

    importHelper(u"QML"_s, &builtins, quint8(QQmlJS::PrecedenceValues::Default), QString(),
                 QTypeRevision::fromVersion(1, 0), QTypeRevision());

    QQmlJSScope::ConstPtr arrayType = builtins.cppNames.type(u"Array"_s).scope;
    Q_ASSERT(arrayType);

    m_builtins = AvailableTypes(QQmlJS::ContextualTypes(
            QQmlJS::ContextualTypes::INTERNAL, builtins.cppNames.types(), builtins.cppNames.names(),
            arrayType));
    m_builtins->qmlNames = QQmlJS::ContextualTypes(
            QQmlJS::ContextualTypes::QML, builtins.qmlNames.types(), builtins.qmlNames.names(),
            arrayType);
    m_builtins->staticModules = std::move(builtins.staticModules);
    m_builtins->warnings = std::move(builtins.warnings);
    m_builtins->hasSystemModule = builtins.hasSystemModule;

    return *m_builtins;
}

/*!
 * Imports types from the specified \a qmltypesFiles.
 */
QList<QQmlJS::DiagnosticMessage> QQmlJSImporter::importQmldirs(const QStringList &qmldirFiles)
{
    QList<QQmlJS::DiagnosticMessage> warnings;
    for (const auto &file : qmldirFiles) {
        Import result;
        QString qmldirName;
        if (file.endsWith(SlashQmldir)) {
            result = readQmldir(file.chopped(SlashQmldir.size()));
            setQualifiedNamesOn(result);
            qmldirName = file;
        } else {
            warnings.append({
                QStringLiteral("Argument %1 to -i option is not a qmldir file. Assuming qmltypes.")
                                  .arg(file),
                QtWarningMsg,
                QQmlJS::SourceLocation()
            });

            readQmltypes(file, &result);

            // Append _FAKE_QMLDIR to our made up qmldir name so that if it ever gets used somewhere
            // else except for cache lookups, it will blow up due to a missing file instead of
            // producing weird results.
            qmldirName = file + QStringLiteral("_FAKE_QMLDIR");
        }

        warnings.append(result.warnings);
        m_seenQmldirFilesAndDirectories.insert(qmldirName, result);

        for (const auto &object : std::as_const(result.objects)) {
            for (const auto &ex : object.exports) {
                m_seenImports.insert({ex.package(), ex.version()}, qmldirName);
                // We also have to handle the case that no version is provided
                m_seenImports.insert({ex.package(), QTypeRevision()}, qmldirName);
            }
        }
    }

    return warnings;
}

QQmlJSImporter::ImportedTypes QQmlJSImporter::importModule(const QString &module, quint8 precedence,
                                                           const QString &prefix,
                                                           QTypeRevision version,
                                                           QStringList *staticModuleList)
{
    const AvailableTypes builtins = builtinImportHelper();
    AvailableTypes result(builtins.cppNames);
    if (!importHelper(module, &result, precedence, prefix, version, version)) {
        const QString message = version.hasMajorVersion()
                ? u"Failed to import %1. Is that version available?"_s.arg(
                          moduleWithVersion(module, version))
                : u"Failed to import %1. Are your import paths set up properly?"_s.arg(module);
        result.warnings.append({ message, QtWarningMsg, QQmlJS::SourceLocation() });
    }

    if (staticModuleList)
        *staticModuleList << result.staticModules;

    return ImportedTypes(std::move(result.qmlNames), std::move(result.warnings),
                         std::move(result.moduleImports));
}

QQmlJSImporter::ImportedTypes QQmlJSImporter::builtinInternalNames()
{
    auto builtins = builtinImportHelper();
    return ImportedTypes(std::move(builtins.cppNames), std::move(builtins.warnings));
}

bool QQmlJSImporter::getTypesFromCache(AvailableTypes *types, const CachedImportKey &cacheKey,
                                       bool isDependency)
{
    Q_ASSERT(m_cachedImportTypes.contains(cacheKey));

    const auto &cacheEntry = m_cachedImportTypes[cacheKey];

    types->cppNames.addTypes(cacheEntry->cppNames);
    types->staticModules << cacheEntry->staticModules;
    types->hasSystemModule |= cacheEntry->hasSystemModule;

    // No need to import qml names for dependencies
    if (!isDependency) {
        types->warnings.append(cacheEntry->warnings);
        types->qmlNames.addTypes(cacheEntry->qmlNames);
        types->moduleImports.append(cacheEntry->moduleImports);
    }

    return cacheEntry->wasFound;
}

bool QQmlJSImporter::importHelper(const QString &module, AvailableTypes *types, quint8 precedence,
                                  const QString &prefix, QTypeRevision version,
                                  QTypeRevision searchVersion, bool isDependency, bool isFile)
{
    // QtQuick/Controls and QtQuick.Controls are the same module
    const QString moduleCacheName = QString(module).replace(u'/', u'.');

    if (isDependency)
        Q_ASSERT(prefix.isEmpty());

    const QQmlJS::Import importDescription(prefix, moduleCacheName, version, isFile, isDependency);
    const CachedImportKey cacheKey { importDescription, searchVersion };

    // Insert a prefix even if the module was not registered.
    if (!prefix.isEmpty())
        types->qmlNames.setType(prefix, { { }, precedence });

    if (m_cachedImportTypes.contains(cacheKey))
        return getTypesFromCache(types, cacheKey, isDependency);

    auto cacheTypes = QSharedPointer<QQmlJSImporter::AvailableTypes>(
            new QQmlJSImporter::AvailableTypes(QQmlJS::ContextualTypes(
                    QQmlJS::ContextualTypes::INTERNAL, {}, {}, types->cppNames.arrayType())));
    m_cachedImportTypes[cacheKey] = cacheTypes;
    if (!isDependency)
        cacheTypes->moduleImports.append(cacheKey.import);

    const std::pair<QString, QTypeRevision> importId { module, searchVersion };

    const auto doProcess = [&](const QQmlJSImporter::Import &import,
                               QTypeRevision resolvedVersion) {
        if (!importDependencies(import, precedence, cacheTypes.get(), prefix, resolvedVersion,
                                searchVersion, isDependency)) {
            cacheTypes->wasFound = false;
        }
        processImport(importDescription, import, precedence, cacheTypes.get());
    };

    const auto it = m_seenImports.constFind(importId);

    if (it != m_seenImports.constEnd()) {
        if (it->isEmpty()) {
            cacheTypes->wasFound = false;
            return false;
        }

        Q_ASSERT(m_seenQmldirFilesAndDirectories.contains(*it));
        const QQmlJSImporter::Import import = m_seenQmldirFilesAndDirectories.value(*it);

        if (isFile) {
            doProcess(import, QTypeRevision());
            return getTypesFromCache(types, cacheKey, isDependency);
        } else if (const auto resolvedVersion = resolveImportVersion(import, version)) {
            doProcess(import, *resolvedVersion);
            return getTypesFromCache(types, cacheKey, isDependency);
        }
    }

    QStringList modulePaths;
    if (isFile) {
        const auto import = readDirectory(module);
        m_seenQmldirFilesAndDirectories.insert(module, import);
        m_seenImports.insert(importId, module);
        doProcess(import, QTypeRevision());

        // Try to load a qmldir below, on top of the directory import.
        modulePaths.append(module);
    } else if (module == "QML"_L1) {
        // Always load builtins from the resource file system. We don't want any nasty surprises
        // that could surface when loading them from an actual import path. We rely on the builtins
        // to contain a number of types later on. It's better to always use our own copy.
        modulePaths = { ":/qt-project.org/imports/QML"_L1 };
    } else {
        modulePaths = qQmlResolveImportPaths(module, m_importPaths, searchVersion);
    }

    for (auto const &modulePath : std::as_const(modulePaths)) {
        QString qmldirPath = ensureSlashQmldir(modulePath);
        if (modulePath.startsWith(u':')) {
            if (module == "QML"_L1) {
                // Do not try to map the builtins' resource path.
            } else if (m_mapper) {
                const QString resourcePath = ensureSlashQmldir(modulePath.mid(1));
                const auto entry = m_mapper->entry(
                            QQmlJSResourceFileMapper::resourceFileFilter(resourcePath));
                qmldirPath = entry.filePath;
            } else {
                // The builtins are loaded from the resource file system. Don't warn about them.
                qWarning() << "Cannot read files from resource directory" << modulePath
                           << "because no resource file mapper was provided";
            }
        }

        QTypeRevision resolvedVersion;
        const auto tryResolveVersion = [&](const Import &import) {
            if (isFile) {
                resolvedVersion = QTypeRevision();
                return true;
            }

            const auto resolved = resolveImportVersion(import, version);
            if (!resolved)
                return false;

            resolvedVersion = *resolved;
            return true;
        };

        // Take Import by value: doProcess() calls importDependencies(), which may
        // recursively insert into and rehash m_seenQmldirFilesAndDirectories,
        // invalidating iterators and references into it.
        const auto setupImport = [&](QQmlJSImporter::Import import) {
            m_seenImports.insert(importId, qmldirPath);
            doProcess(import, resolvedVersion);
            return getTypesFromCache(types, cacheKey, isDependency);
        };

        // Check whether we need to import again below, reading the qmldir this time.
        const auto it = m_seenQmldirFilesAndDirectories.constFind(qmldirPath);
        const auto end = m_seenQmldirFilesAndDirectories.constEnd();

        if (it != end && it->type == Import::Qmldir && tryResolveVersion(*it))
            return setupImport(*it);

        if (const QFileInfo file(qmldirPath); file.exists()) {
            if (const auto import = readQmldir(file.canonicalPath()); tryResolveVersion(import)) {
                setQualifiedNamesOn(import);
                m_seenQmldirFilesAndDirectories.insert(qmldirPath, import);
                return setupImport(import);
            }
        }

        if (it != end && tryResolveVersion(*it))
            return setupImport(*it);
    }

    if (isFile) {
        // We've loaded the directory above
        return getTypesFromCache(types, cacheKey, isDependency);
    }

    m_seenImports.insert(importId, QString());
    cacheTypes->wasFound = false;
    return false;
}

QQmlJSScope::Ptr QQmlJSImporter::localFile2QQmlJSScope(const QString &filePath)
{
    // Use the build folder path as the canonical location for a type to prevent scope duplication.
    const QString buildFolderFile = QQmlJSUtils::qmlBuildPathFromSourcePath(m_mapper, filePath);
    const QString sourceFolderFile = preferQmlFilesFromSourceFolder()
            ? QQmlJSUtils::qmlSourcePathFromBuildPath(m_mapper, filePath)
            : filePath;

    const auto seen = m_importedFiles.find(buildFolderFile);
    if (seen != m_importedFiles.end())
        return *seen;

    return *m_importedFiles.insert(
            buildFolderFile,
            { QQmlJSScope::create(),
              QSharedPointer<QDeferredFactory<QQmlJSScope>>(new QDeferredFactory<QQmlJSScope>(
                      this, {}, sourceFolderFile, QString(), false)) });
}

QQmlJSScope::Ptr QQmlJSImporter::importFile(const QString &file)
{
    return localFile2QQmlJSScope(file);
}

QQmlJSImporter::ImportedTypes
QQmlJSImporter::importDirectory(const QString &directory, quint8 precedence, const QString &prefix)
{
    const AvailableTypes builtins = builtinImportHelper();
    QQmlJSImporter::AvailableTypes types(QQmlJS::ContextualTypes(
            QQmlJS::ContextualTypes::INTERNAL, {}, {}, builtins.cppNames.arrayType()));
    importHelper(directory, &types, precedence, prefix, QTypeRevision(), QTypeRevision(), false,
                 true);
    return ImportedTypes(std::move(types.qmlNames), std::move(types.warnings),
                         std::move(types.moduleImports));
}

/*!
    \internal
    Records through which module imports the types in \a imported are visible, so that
    they can later be found again by name at run time. Only call this for the imports a document
    actually has. Directory imports are recorded with the module of the qmldir file in the
    directory and an invalid version, like the QML engine does.
 */
void QQmlJSImporter::registerVersionedImports(const ImportedTypes &imported)
{
    const QList<QQmlJS::Import> &moduleImports = imported.moduleImports();
    const auto findImport = [&](const QString &module) -> const QQmlJS::Import * {
        const auto byName =
                std::find_if(moduleImports.cbegin(), moduleImports.cend(),
                             [&](const QQmlJS::Import &import) { return import.name() == module; });
        if (byName != moduleImports.cend())
            return &*byName;
        const auto byDirectory =
                std::find_if(moduleImports.cbegin(), moduleImports.cend(),
                             [](const QQmlJS::Import &import) { return import.isFile(); });
        return byDirectory != moduleImports.cend() ? &*byDirectory : nullptr;
    };

    const QHash<QString, QQmlJS::ContextualType> &types = imported.contextualTypes().types();
    for (auto it = types.cbegin(), end = types.cend(); it != end; ++it) {
        const QQmlJSScope::ConstPtr &scope = it->scope;
        if (!scope)
            continue;

        const QString module = moduleName(scope);
        if (module.isEmpty())
            continue;

        const QQmlJS::Import *import = findImport(module);
        if (!import)
            continue;

        QString name = it.key();
        if (!import->prefix().isEmpty()) {
            const QString qualifier = import->prefix() + u'.';
            if (!name.startsWith(qualifier))
                continue;
            name = name.mid(qualifier.size());
        }

        // Internal names, anonymous types, and module markers
        if (name.startsWith(u'$'))
            continue;

        const VersionedImport versionedImport {
            module, name, import->isFile() ? QTypeRevision() : import->version()
        };
        QList<VersionedImport> &versionedImports = m_versionedImports[filePath(scope)];
        if (!versionedImports.contains(versionedImport))
            versionedImports.append(versionedImport);
    }
}

void QQmlJSImporter::setImportPaths(const QStringList &importPaths)
{
    if (m_importPaths == importPaths)
        return;

    m_importPaths = importPaths;

    // We have to get rid off all cache elements directly referencing modules, since changing
    // importPaths might change which module is found first
    m_seenImports.clear();
    m_cachedImportTypes.clear();
    // Luckily this doesn't apply to m_seenQmldirFiles
}

void QQmlJSImporter::clearCache()
{
    m_seenImports.clear();
    m_cachedImportTypes.clear();
    m_seenQmldirFilesAndDirectories.clear();
    m_importedFiles.clear();
    m_versionedImports.clear();
    m_builtins.reset();
}

QQmlJSScope::ConstPtr QQmlJSImporter::jsGlobalObject()
{
    return builtinImportHelper().cppNames.type(u"GlobalObject"_s).scope;
}

void QQmlJSImporter::setQualifiedNamesOn(const Import &import)
{
    for (auto &object : import.objects) {
        if (object.exports.isEmpty())
            continue;
        if (auto *factory = object.scope.factory()) {
            factory->setModuleName(import.name);
        } else {
            object.scope->setOwnModuleName(import.name);
        }
    }
}

void QQmlJSImporter::runImportVisitor(QQmlJS::AST::Node *rootNode,
                                      const ImportVisitorPrerequisites &p)
{
    m_importVisitor(rootNode, this, p);
}

QT_END_NAMESPACE
