// Copyright (C) 2017 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <QtCore>
#include <QTest>
#include <QQmlFile>

using namespace Qt::StringLiterals;

class tst_qqmlfile : public QObject
{
    Q_OBJECT

public:
    tst_qqmlfile() {}

private Q_SLOTS:
    void isLocalFile_data();
    void isLocalFile();

    void urlToLocalFileOrQrcOverloads_data();
    void urlToLocalFileOrQrcOverloads();

    void urlToLocalFileOrQrcConsistency_data();
    void urlToLocalFileOrQrcConsistency();

    void urlToLocalFileOrQrcUnsafe_data();
    void urlToLocalFileOrQrcUnsafe();

    void isSynchronous_data();
    void isSynchronous();

private:
    void urlData();
};


void tst_qqmlfile::urlData()
{
    QTest::addColumn<QString>("urlString");
    QTest::addColumn<bool>("isLocal");
    QTest::addColumn<QString>("localPath");

    const QString invalid;
    const QString relative = QStringLiteral("foo/bar");
    const QString absolute = QStringLiteral("/foo/bar");

    QTest::addRow("plain empty")     << QStringLiteral("") << false << invalid;
    QTest::addRow("plain no slash")  << QStringLiteral("foo/bar") << false << invalid;
    QTest::addRow("plain 1 slash")   << QStringLiteral("/foo/bar") << false << invalid;
    QTest::addRow("plain 2 slashes") << QStringLiteral("//foo/bar") << false << invalid;
    QTest::addRow("plain 3 slashes") << QStringLiteral("///foo/bar") << false << invalid;

    QTest::addRow(": empty")     << QStringLiteral(":") << false << invalid;
    QTest::addRow(": no slash")  << QStringLiteral(":foo/bar") << false << invalid;
    QTest::addRow(": 1 slash")   << QStringLiteral(":/foo/bar") << false << invalid;
    QTest::addRow(": 2 slashes") << QStringLiteral("://foo/bar") << false << invalid;
    QTest::addRow(": 3 slashes") << QStringLiteral(":///foo/bar") << false << invalid;

    QTest::addRow("C empty")     << QStringLiteral("C:") << false << invalid;
    QTest::addRow("C no slash")  << QStringLiteral("C:foo/bar") << false << invalid;
    QTest::addRow("C 1 slash")   << QStringLiteral("C:/foo/bar") << false << invalid;
    QTest::addRow("C 2 slashes") << QStringLiteral("C://foo/bar") << false << invalid;
    QTest::addRow("C 3 slashes") << QStringLiteral("C:///foo/bar") << false << invalid;

    QTest::addRow("file empty")     << QStringLiteral("file:") << true << QString();
    QTest::addRow("file no slash")  << QStringLiteral("file:foo/bar") << true << relative;
    QTest::addRow("file 1 slash")   << QStringLiteral("file:/foo/bar") << true << absolute;
    QTest::addRow("file 2 slashes") << QStringLiteral("file://foo/bar") << true << QStringLiteral("//foo/bar");
    QTest::addRow("file 3 slashes") << QStringLiteral("file:///foo/bar") << true << absolute;

    QTest::addRow("qrc empty")     << QStringLiteral("qrc:") << true << QStringLiteral(":");
    QTest::addRow("qrc no slash")  << QStringLiteral("qrc:foo/bar") << true << u':' + relative;
    QTest::addRow("qrc 1 slash")   << QStringLiteral("qrc:/foo/bar") << true << u':' + absolute;
    QTest::addRow("qrc 2 slashes") << QStringLiteral("qrc://foo/bar") << false << invalid;
    QTest::addRow("qrc 3 slashes") << QStringLiteral("qrc:///foo/bar") << true << u':' + absolute;
    QTest::addRow("qrc empty fragment") << QStringLiteral("qrc:#module") << true << QStringLiteral(":");
    QTest::addRow("qrc 2 slashes fragment") << QStringLiteral("qrc://foo#module") << false << invalid;
    QTest::addRow("qrc fragment")  << QStringLiteral("qrc:/foo/bar#module") << true << u':' + absolute;
    QTest::addRow("qrc query")     << QStringLiteral("qrc:/foo/bar?x=1#module") << true << u':' + absolute;
    QTest::addRow("qrc 3 slashes fragment") << QStringLiteral("qrc:///foo/bar#module") << true << u':' + absolute;

    QTest::addRow("file+stuff empty")     << QStringLiteral("file+stuff:") << false << invalid;
    QTest::addRow("file+stuff no slash")  << QStringLiteral("file+stuff:foo/bar") << false << invalid;
    QTest::addRow("file+stuff 1 slash")   << QStringLiteral("file+stuff:/foo/bar") << false << invalid;
    QTest::addRow("file+stuff 2 slashes") << QStringLiteral("file+stuff://foo/bar") << false << invalid;
    QTest::addRow("file+stuff 3 slashes") << QStringLiteral("file+stuff:///foo/bar") << false << invalid;

    // "assets:" and "content:" URLs are only treated as local files on android. In contrast to
    // "qrc:" and "file:" we're not trying to be clever about multiple slashes. Two slashes are
    // prohibited as that says part of what we would recognize as path is actually a URL authority.
    // Everything else is android's problem.

#ifdef Q_OS_ANDROID
    const bool hasAssetsAndContent = true;
#else
    const bool hasAssetsAndContent = false;
#endif

    const QString assetsEmpty = hasAssetsAndContent ? QStringLiteral("assets:") : invalid;
    const QString assetsRelative = hasAssetsAndContent ? (QStringLiteral("assets:") + relative) : invalid;
    const QString assetsAbsolute = hasAssetsAndContent ? (QStringLiteral("assets:") + absolute) : invalid;
    const QString assetsThreeSlashes = hasAssetsAndContent ? (QStringLiteral("assets://") + absolute) : invalid;

    QTest::addRow("assets empty")     << QStringLiteral("assets:") << hasAssetsAndContent << assetsEmpty;
    QTest::addRow("assets no slash")  << QStringLiteral("assets:foo/bar") << hasAssetsAndContent << assetsRelative;
    QTest::addRow("assets 1 slash")   << QStringLiteral("assets:/foo/bar") << hasAssetsAndContent << assetsAbsolute;
    QTest::addRow("assets 2 slashes") << QStringLiteral("assets://foo/bar") << false << invalid;
    QTest::addRow("assets 3 slashes") << QStringLiteral("assets:///foo/bar") << hasAssetsAndContent << assetsThreeSlashes;

    const QString contentEmpty = hasAssetsAndContent ? QStringLiteral("content:") : invalid;
    const QString contentRelative = hasAssetsAndContent ? (QStringLiteral("content:") + relative) : invalid;
    const QString contentAbsolute = hasAssetsAndContent ? (QStringLiteral("content:") + absolute) : invalid;
    const QString contentThreeSlashes = hasAssetsAndContent ? (QStringLiteral("content://") + absolute) : invalid;

    QTest::addRow("content empty")     << QStringLiteral("content:") << hasAssetsAndContent << contentEmpty;
    QTest::addRow("content no slash")  << QStringLiteral("content:foo/bar") << hasAssetsAndContent << contentRelative;
    QTest::addRow("content 1 slash")   << QStringLiteral("content:/foo/bar") << hasAssetsAndContent << contentAbsolute;
    QTest::addRow("content 2 slashes") << QStringLiteral("content://foo/bar") << false << invalid;
    QTest::addRow("content 3 slashes") << QStringLiteral("content:///foo/bar") << hasAssetsAndContent << contentThreeSlashes;

#ifdef Q_OS_HARMONY
    const bool hasRawFile = true;
#else
    const bool hasRawFile = false;
#endif

    const QString rawFileEmpty = hasRawFile ? QStringLiteral("rawfile:") : invalid;
    const QString rawFileRelative = hasRawFile ? (QStringLiteral("rawfile:") + relative) : invalid;
    const QString rawFileAbsolute = hasRawFile ? (QStringLiteral("rawfile:") + absolute) : invalid;

    QTest::addRow("rawfile empty") << QStringLiteral("rawfile:") << hasRawFile << rawFileEmpty;
    QTest::addRow("rawfile no slash") << QStringLiteral("rawfile:foo/bar") << hasRawFile << rawFileRelative;
    QTest::addRow("rawfile 1 slash") << QStringLiteral("rawfile:/foo/bar") << hasRawFile << rawFileAbsolute;
    QTest::addRow("rawfile 2 slashes") << QStringLiteral("rawfile://foo/bar") << false << invalid;
    QTest::addRow("rawfile 3 slashes") << QStringLiteral("rawfile:///foo/bar") << hasRawFile << rawFileAbsolute;
    QTest::addRow("RAWFILE 1 slash") << QStringLiteral("RAWFILE:/foo/bar") << hasRawFile << rawFileAbsolute;

    // These are local files everywhere. Their paths are only meaningful on android, though.
    // The inner slashes of the path do not influence the URL parsing.

    QTest::addRow("file:assets empty")     << QStringLiteral("file:assets:") << true << QStringLiteral("assets:");
    QTest::addRow("file:assets no slash")  << QStringLiteral("file:assets:foo/bar") << true << QStringLiteral("assets:foo/bar");
    QTest::addRow("file:assets 1 slash")   << QStringLiteral("file:assets:/foo/bar") << true << QStringLiteral("assets:/foo/bar");
    QTest::addRow("file:assets 2 slashes") << QStringLiteral("file:assets://foo/bar") << true << QStringLiteral("assets://foo/bar");
    QTest::addRow("file:assets 3 slashes") << QStringLiteral("file:assets:///foo/bar") << true << QStringLiteral("assets:///foo/bar");

    QTest::addRow("file:content empty")     << QStringLiteral("file:content:") << true << QStringLiteral("content:");
    QTest::addRow("file:content no slash")  << QStringLiteral("file:content:foo/bar") << true << QStringLiteral("content:foo/bar");
    QTest::addRow("file:content 1 slash")   << QStringLiteral("file:content:/foo/bar") << true << QStringLiteral("content:/foo/bar");
    QTest::addRow("file:content 2 slashes") << QStringLiteral("file:content://foo/bar") << true << QStringLiteral("content://foo/bar");
    QTest::addRow("file:content 3 slashes") << QStringLiteral("file:content:///foo/bar") << true << QStringLiteral("content:///foo/bar");

    const QString contentExternalstoragePath = hasAssetsAndContent ?
                QStringLiteral("content://com.android.externalstorage.documents/foo") : invalid;
    const QString contentDownloadsPath = hasAssetsAndContent ?
                QStringLiteral("content://com.android.providers.downloads.documents/foo") : invalid;
    const QString contentMediaPath = hasAssetsAndContent ?
                QStringLiteral("content://com.android.providers.media.documents") : invalid;

    QTest::addRow("content externalstorage")     << QStringLiteral("content://com.android.externalstorage.documents/foo")
                                                 << hasAssetsAndContent << contentExternalstoragePath;
    QTest::addRow("content downloads documents") << QStringLiteral("content://com.android.providers.downloads.documents/foo")
                                                 << hasAssetsAndContent << contentDownloadsPath;
    QTest::addRow("content media documents")     << QStringLiteral("content://com.android.providers.media.documents")
                                                 << hasAssetsAndContent << contentMediaPath;

    QTest::addRow("assets externalstorage")      << QStringLiteral("assets://com.android.externalstorage.documents/foo")
                                                 << false << invalid;
    QTest::addRow("assets downloads documents")  << QStringLiteral("assets://com.android.providers.downloads.documents/foo")
                                                 << false << invalid;
    QTest::addRow("assets media documents")      << QStringLiteral("assets://com.android.providers.media.documents")
                                                 << false << invalid;
}

void tst_qqmlfile::isLocalFile_data()
{
    urlData();
}

void tst_qqmlfile::isLocalFile()
{
    QFETCH(QString, urlString);
    QFETCH(bool, isLocal);

    const QUrl url(urlString);

    QCOMPARE(QQmlFile::isLocalFile(urlString), isLocal);
    QCOMPARE(QQmlFile::isLocalFile(url), isLocal);
}

void tst_qqmlfile::urlToLocalFileOrQrcOverloads_data()
{
    urlData();
}

void tst_qqmlfile::urlToLocalFileOrQrcOverloads()
{
    QFETCH(QString, urlString);
    QFETCH(QString, localPath);

    const QUrl url(urlString);
    const QString pathForUrlString = QQmlFile::urlToLocalFileOrQrc(urlString);
    const QString pathForUrl = QQmlFile::urlToLocalFileOrQrc(url);

    QCOMPARE(pathForUrlString, localPath);
    QCOMPARE(pathForUrl, localPath);
}

void tst_qqmlfile::urlToLocalFileOrQrcConsistency_data()
{
    QTest::addColumn<QString>("urlPath");
    QTest::addColumn<QString>("localPath");

    // The null QString means that the URL cannot be represented as a local file.
    const QString invalid;

    QTest::addRow("root") << u"/"_s << u"/"_s;
    QTest::addRow("plain") << u"/a.js"_s << u"/a.js"_s;
    QTest::addRow("space") << u"/a%20b.js"_s << u"/a b.js"_s;
    QTest::addRow("utf8") << u"/%C3%A4.js"_s << u"/\u00e4.js"_s;
    QTest::addRow("encoded-percent") << u"/a%25b.js"_s << u"/a%b.js"_s;

    // Only unencoded '?' and '#' delimit the path. Encoded ones are part of it.
    QTest::addRow("encoded-fragment") << u"/a%23b.js"_s << u"/a#b.js"_s;
    QTest::addRow("encoded-query") << u"/a%3Fb.js"_s << u"/a?b.js"_s;
    QTest::addRow("fragment") << u"/a.js#module"_s << u"/a.js"_s;
    QTest::addRow("query") << u"/a.js?x"_s << u"/a.js"_s;
    QTest::addRow("query-fragment") << u"/a.js?x#module"_s << u"/a.js"_s;
    QTest::addRow("fragment-query") << u"/a.js#module?x"_s << u"/a.js"_s;
    QTest::addRow("encoded-fragment-then-fragment") << u"/a%23b.js#module"_s << u"/a#b.js"_s;

    // Escape sequences are decoded once, as UTF-8. Anything that isn't a valid one stays as it is.
    QTest::addRow("utf8-3-bytes") << u"/%E2%82%AC.js"_s << u"/\u20ac.js"_s;
    QTest::addRow("utf8-4-bytes") << u"/%F0%9F%98%80.js"_s << u"/\U0001F600.js"_s;
    QTest::addRow("unencoded-unicode") << u"/\u00e4.js"_s << u"/\u00e4.js"_s;
    QTest::addRow("unencoded-space") << u"/a b.js"_s << u"/a b.js"_s;
    QTest::addRow("utf8-consecutive") << u"/%C3%A4%C3%BC.js"_s << u"/\u00e4\u00fc.js"_s;
    QTest::addRow("utf8-between-ascii") << u"/a%C3%A4b%C3%BCc.js"_s << u"/a\u00e4b\u00fcc.js"_s;
    QTest::addRow("utf8-long-run")
            << u"/%C3%A4%C3%A4%C3%A4%C3%A4%C3%A4%C3%A4%C3%A4%C3%A4%C3%A4%C3%A4.js"_s
            << u"/\u00e4\u00e4\u00e4\u00e4\u00e4\u00e4\u00e4\u00e4\u00e4\u00e4.js"_s;
    QTest::addRow("utf8-split") << u"/%C3x%A4.js"_s << invalid;
    QTest::addRow("invalid-utf8-then-bad") << u"/a%80%zz"_s << u"/a%80%zz"_s;
    QTest::addRow("bad-then-invalid-utf8") << u"/a%zz%80"_s << u"/a%zz%80"_s;
    QTest::addRow("unencoded-special") << u"/a\"b<c>|d{e}^f`g.js"_s << u"/a\"b<c>|d{e}^f`g.js"_s;
    QTest::addRow("lower-case-hex") << u"/a%2fb.js"_s << invalid;
    QTest::addRow("double-encoded") << u"/%2541.js"_s << u"/%41.js"_s;
    QTest::addRow("not-hex") << u"/a%zzb.js"_s << u"/a%zzb.js"_s;
    QTest::addRow("half-hex") << u"/a%2zb.js"_s << u"/a%2zb.js"_s;
    QTest::addRow("trailing-percent") << u"/a%"_s << u"/a%"_s;
    QTest::addRow("trailing-half-escape") << u"/a%2"_s << u"/a%2"_s;
    // QUrl does not decode anything in a path that contains a malformed escape sequence.
    QTest::addRow("percent-then-escape") << u"/a%%41"_s << u"/a%%41"_s;
    QTest::addRow("escape-then-bad") << u"/%41%zz"_s << u"/%41%zz"_s;
    QTest::addRow("bad-then-nul") << u"/%zz%00"_s << u"/%zz%00"_s;
    QTest::addRow("nul-then-bad") << u"/%00%zz"_s << u"/%00%zz"_s;
    QTest::addRow("escape-at-end") << u"/a%41"_s << u"/aA"_s;
#ifdef Q_OS_WIN
    QTest::addRow("backslash") << u"/a\\b.js"_s << invalid;
    QTest::addRow("encoded-backslash") << u"/a%5Cb.js"_s << invalid;
#else
    QTest::addRow("backslash") << u"/a\\b.js"_s << u"/a\\b.js"_s;
    QTest::addRow("encoded-backslash") << u"/a%5Cb.js"_s << u"/a\\b.js"_s;
#endif

    QTest::addRow("nul") << u"/a%00b.js"_s << invalid;
    QTest::addRow("encoded-slash") << u"/a%2Fb.js"_s << invalid;
    QTest::addRow("invalid-utf8") << u"/a%80b.js"_s << invalid;
    QTest::addRow("overlong-utf8") << u"/a%C0%AFb.js"_s << invalid;
    QTest::addRow("truncated-utf8") << u"/a%E2%82"_s << invalid;
    QTest::addRow("utf8-surrogate") << u"/a%ED%A0%80b.js"_s << invalid;
}

void tst_qqmlfile::urlToLocalFileOrQrcConsistency()
{
    QFETCH(QString, urlPath);
    QFETCH(QString, localPath);

    // One slash after the scheme, three slashes, and an upper case scheme.
    struct Variant
    {
        QString qrcPrefix;
        QString filePrefix;
    };
    const Variant variants[] = {
        { u"qrc:"_s, u"file:"_s },
        { u"qrc://"_s, u"file://"_s },
        { u"QRC:"_s, u"FILE:"_s },
    };

    for (const auto &[qrcPrefix, filePrefix] : variants) {
        const QString qrc = qrcPrefix + urlPath;
        const QString file = filePrefix + urlPath;

        // The string and QUrl overloads have to agree.
        QCOMPARE(QQmlFile::urlToLocalFileOrQrc(qrc), QQmlFile::urlToLocalFileOrQrc(QUrl(qrc)));
        QCOMPARE(QQmlFile::urlToLocalFileOrQrc(file), QQmlFile::urlToLocalFileOrQrc(QUrl(file)));

        // And file: and qrc: have to convert the path in the same way.
        QCOMPARE(QQmlFile::urlToLocalFileOrQrc(qrc),
                 localPath.isNull() ? localPath : u':' + localPath);
        QCOMPARE(QQmlFile::urlToLocalFileOrQrc(file), localPath);
    }
}

void tst_qqmlfile::urlToLocalFileOrQrcUnsafe_data()
{
    QTest::addColumn<QUrl>("url");
    QTest::addColumn<QString>("localPath");

    // Safe
    QTest::addRow("plain") << QUrl(QStringLiteral("qrc:/a.txt")) << QStringLiteral(":/a.txt");
    QTest::addRow("space") << QUrl(QStringLiteral("qrc:/a%20b.txt")) << QStringLiteral(":/a b.txt");

    // Unsafe
    QTest::addRow("nul") << QUrl(QStringLiteral("qrc:/a%00b.txt")) << QString();
    QTest::addRow("encoded-slash") << QUrl(QStringLiteral("qrc:/a%2Fb.txt")) << QString();
    QTest::addRow("encoded-slash-lower") << QUrl(QStringLiteral("qrc:/a%2fb.txt")) << QString();
    QTest::addRow("invalid-utf8-80") << QUrl(QStringLiteral("qrc:/a%80b.txt")) << QString();
    QTest::addRow("invalid-utf8-e1") << QUrl(QStringLiteral("qrc:/a%E1b.txt")) << QString();
    QTest::addRow("encoded-slash-dotdot") << QUrl(QStringLiteral("qrc:/a/%2F..%2F/b")) << QString();
#ifdef Q_OS_WIN
    QTest::addRow("encoded-backslash") << QUrl(QStringLiteral("qrc:/a%5Cb.txt")) << QString();
#endif
#ifdef Q_OS_HARMONY
    QTest::addRow("rawfile-space") << QUrl(QStringLiteral("rawfile:/a%20b.txt")) << QStringLiteral("rawfile:/a b.txt");
    QTest::addRow("rawfile-encoded-slash") << QUrl(QStringLiteral("rawfile:/a%2Fb.txt")) << QString();
#endif
}

void tst_qqmlfile::urlToLocalFileOrQrcUnsafe()
{
    QFETCH(QUrl, url);
    QFETCH(QString, localPath);

    QCOMPARE(QQmlFile::urlToLocalFileOrQrc(url), localPath);
}

void tst_qqmlfile::isSynchronous_data()
{
    QTest::addColumn<QString>("urlString");
    QTest::addColumn<bool>("synchronous");

    QTest::addRow("file 1 slash")   << QStringLiteral("file:/foo/bar") << true;
    QTest::addRow("file 2 slashes") << QStringLiteral("file://foo/bar") << true;
    QTest::addRow("file 3 slashes") << QStringLiteral("file:///foo/bar") << true;
    QTest::addRow("FILE 1 slash")   << QStringLiteral("FILE:/foo/bar") << true;
    QTest::addRow("file minimal")   << QStringLiteral("file:/") << true;

    QTest::addRow("qrc 1 slash")    << QStringLiteral("qrc:/foo/bar") << true;
    QTest::addRow("qrc 3 slashes")  << QStringLiteral("qrc:///foo/bar") << true;
    QTest::addRow("qrc minimal")    << QStringLiteral("qrc:/") << true;

    QTest::addRow("files 1 slash")      << QStringLiteral("files:/foo/bar") << false;
    QTest::addRow("file+stuff 1 slash") << QStringLiteral("file+stuff:/foo/bar") << false;
    QTest::addRow("http")               << QStringLiteral("http://foo/bar") << false;

#ifdef Q_OS_HARMONY
    const bool hasRawFile = true;
#else
    const bool hasRawFile = false;
#endif

    QTest::addRow("rawfile 1 slash") << QStringLiteral("rawfile:/foo/bar") << hasRawFile;
    QTest::addRow("rawfile 3 slashes") << QStringLiteral("rawfile:///foo/bar") << hasRawFile;
    QTest::addRow("RAWFILE 1 slash") << QStringLiteral("RAWFILE:/foo/bar") << hasRawFile;
    QTest::addRow("rawfile minimal") << QStringLiteral("rawfile:/") << hasRawFile;
}

void tst_qqmlfile::isSynchronous()
{
    QFETCH(QString, urlString);
    QFETCH(bool, synchronous);

    QCOMPARE(QQmlFile::isSynchronous(urlString), synchronous);
    QCOMPARE(QQmlFile::isSynchronous(QUrl(urlString)), synchronous);
}

QTEST_GUILESS_MAIN(tst_qqmlfile)

#include "tst_qqmlfile.moc"
