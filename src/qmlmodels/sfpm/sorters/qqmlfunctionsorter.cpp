// Copyright (C) 2025 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#include <QtQmlModels/private/qqmlfunctionsorter_p.h>
#include <QtQmlModels/private/qqmlsortfilterproxymodel_p.h>
#include <QtQml/private/qqmlobjectcreator_p.h>
#include <QtQml/qqmlinfo.h>

QT_BEGIN_NAMESPACE

/*!
    \qmltype FunctionSorter
    \inherits Sorter
    \inqmlmodule QtQml.Models
    \since 6.10
    \preliminary
    \brief Sorts data in a \l SortFilterProxyModel using a comparison
    function that you define.

    FunctionSorter sorts the rows of a SortFilterProxyModel by calling a
    function named \c compare that you declare in the FunctionSorter. The
    function receives the data of two rows and returns how they compare,
    much like the comparison function you pass to JavaScript's
    \c{Array.prototype.sort()}.

    \section1 Defining the compare function

    The \c compare function must meet these requirements:

    \list
        \li It takes exactly two parameters.
        \li Both parameters have a type annotation, and both annotations
            name the same type.
        \li It has an \c{: int} return type annotation.
    \endlist

    The parameter type is usually an inline component that declares a
    property for each role you want to compare. Before each call,
    FunctionSorter sets every property whose name matches a role name in
    the source model to that role's data for the row. Properties that don't
    match a role keep their values.

    Return a negative number if the first row sorts before the second, zero
    if the rows are equivalent, and a positive number if the first row
    sorts after the second. This defines ascending order. To reverse it,
    set \l{Sorter::sortOrder}{sortOrder} to \c Qt.DescendingOrder.

    When \c compare returns zero, the next enabled sorter, in
    \l{Sorter::priority}{priority} order, decides the order of the two rows.
    Rows that all sorters consider equivalent keep their order from the
    source model.

    The following example sorts the rows by the \c age role:

    \qml
    SortFilterProxyModel {
        sourceModel: model
        sorters: [
            FunctionSorter {
                component RoleData: QtObject {
                    property real age
                }
                function compare(lhsData: RoleData, rhsData: RoleData) : int {
                    return (lhsData.age < rhsData.age) ? -1 : ((lhsData.age === rhsData.age) ? 0 : 1)
                }
            }
        ]
    }
    \endqml

    When QML creates the FunctionSorter, it checks the \c compare function.
    If the function doesn't meet the requirements, FunctionSorter prints a
    warning and treats every pair of rows as equivalent, so other sorters
    still apply. This includes a function written without type annotations,
    such as \c{function compare(lhsData, rhsData)}. Without an annotated
    type, FunctionSorter can't tell which object to create and fill with
    role data.

    \section1 Updating the sort order

    FunctionSorter doesn't track properties that \c compare reads from
    outside its parameters. When such a property changes, call
    \l{SortFilterProxyModel::invalidateSorter()}{invalidateSorter()} to
    sort the data again.

    \section1 Migrating from sort

    Before Qt 6.12, the comparison function was named \c sort. FunctionSorter
    still accepts a function named \c sort, but prints a deprecation warning.
    Rename the function to \c compare.
*/

QQmlFunctionSorter::QQmlFunctionSorter(QObject *parent)
    : QQmlSorterBase (new QQmlFunctionSorterPrivate, parent)
{
}

QQmlFunctionSorter::~QQmlFunctionSorter()
{
}

void QQmlFunctionSorter::componentComplete()
{
    Q_D(QQmlFunctionSorter);
    const auto *metaObj = this->metaObject();
    for (int idx = metaObj->methodCount() - 1; idx >= 0; idx--) {
        // Once we find the method signature, break the loop
        QMetaMethod method = metaObj->method(idx);
        if (method.nameView() == "compare") {
            d->m_method = method;
            break;
        } else if (method.nameView() == "sort") {
            qmlWarning(this) << "The 'sort' method is deprecated and will be removed in a future version. Rename it to 'compare'.";
            d->m_method = method;
            break;
        }
    }

    if (!d->m_method.isValid())
        return;

    if (d->m_method.parameterCount() != 2) {
        qmlWarning(this) << d->m_method.name() << " requires two parameters.";
        return;
    }

    QQmlData *data = QQmlData::get(this);
    if (!data || !data->outerContext) {
        qmlWarning(this) << d->m_method.name() << " requires a QML context.";
        return;
    }

    const QMetaType lhsParameterType = d->m_method.parameterMetaType(0);
    const QMetaType rhsParameterType = d->m_method.parameterMetaType(1);

    if (!lhsParameterType.isValid() || !rhsParameterType.isValid()) {
        qmlWarning(this) << d->m_method.name() << " parameters need to be a QML-registered type.";
        return;
    }

    if (lhsParameterType != rhsParameterType) {
        qmlWarning(this) << d->m_method.name() << " parameters need to have matching types.";
        return;
    }

    if (lhsParameterType == QMetaType::fromType<QVariant>()) {
        qmlWarning(this) << d->m_method.name() << " parameters must be type annotated.";
        return;
    }

    const QMetaType returnType = d->m_method.returnMetaType();
    if (returnType != QMetaType::fromType<int>()) {
        qmlWarning(this) << d->m_method.name() << " must return int data type.";
        return;
    }

    auto cu = QQmlMetaType::obtainCompilationUnit(lhsParameterType);
    const QQmlType parameterQmlType = QQmlMetaType::qmlType(lhsParameterType);

    QQmlRefPointer<QQmlContextData> context = data->outerContext;
    QQmlEngine *engine = context->engine();

    // The code below creates an instance of the inline component, composite,
    // or specific C++ QObject types. The created instance, along with the
    // data, are passed as an arguments to the 'compare' method, which is invoked
    // during the call to QQmlFunctionSorter::compare.
    // To create an instance of required component types (be it inline or
    // composite), an executable compilation unit is required, and this can be
    // obtained by looking up via metatype in the type registry
    // (QQmlMetaType::obtainCompilationUnit). Pass it through the QML engine to
    // make it executable. Further, use the executable compilation unit to run
    // an object creator and produce an instance.
    if (lhsParameterType.flags() & QMetaType::PointerToQObject) {
        QObject *created0 = nullptr;
        QObject *created1 = nullptr;
        if (parameterQmlType.isInlineComponentType()) {
            const auto executableCu = engine->handle()->executableCompilationUnit(std::move(cu));
            const QString icName = parameterQmlType.elementName();
            created0 = QQmlObjectCreator(context, executableCu, context, icName).create(
                    executableCu->inlineComponentId(icName), nullptr, nullptr,
                    QQmlObjectCreator::InlineComponent);
            created1 = QQmlObjectCreator(context, executableCu, context, icName).create(
                    executableCu->inlineComponentId(icName), nullptr, nullptr,
                    QQmlObjectCreator::InlineComponent);
        } else if (parameterQmlType.isComposite()) {
            const auto executableCu = engine->handle()->executableCompilationUnit(std::move(cu));
            created0 = QQmlObjectCreator(context, executableCu, context, QString()).create();
            created1 = QQmlObjectCreator(context, executableCu, context, QString()).create();
        } else {
            created0 = parameterQmlType.metaObject()->newInstance();
            created1 = parameterQmlType.metaObject()->newInstance();
        }

        if (!created0 || !created1) {
            qmlWarning(this) << d->m_method.name() << " could not create its parameter objects.";
            delete created0;
            delete created1;
            return;
        }

        QQmlEngine::setObjectOwnership(created0, QQmlEngine::CppOwnership);
        QQmlEngine::setObjectOwnership(created1, QQmlEngine::CppOwnership);
        created0->setParent(this);
        created1->setParent(this);

        const auto names = d->m_method.parameterNames();
        created0->setObjectName(names[0]);
        created1->setObjectName(names[1]);
        d->m_lhsParameterData = QVariant::fromValue(created0);
        d->m_rhsParameterData = QVariant::fromValue(created1);
    } else {
        d->m_lhsParameterData = QVariant(lhsParameterType);
        d->m_rhsParameterData = QVariant(rhsParameterType);
    }
}

/*!
    \internal
*/
QPartialOrdering QQmlFunctionSorter::compare(
        const QModelIndex& sourceLeft, const QModelIndex& sourceRight,
        const QQmlSortFilterProxyModel *proxyModel) const
{
    Q_D(const QQmlFunctionSorter);
    if (!d->m_method.isValid()
            || !d->m_lhsParameterData.isValid()
            || !d->m_rhsParameterData.isValid()) {
        return QPartialOrdering::Unordered;
    }

    int retVal = 0;
    QSortFilterProxyModelHelper::setProperties(&d->m_lhsParameterData, proxyModel, sourceLeft);
    QSortFilterProxyModelHelper::setProperties(&d->m_rhsParameterData, proxyModel, sourceRight);

    void *argv[] = {&retVal, d->m_lhsParameterData.data(), d->m_rhsParameterData.data()};
    QMetaObject::metacall(
            const_cast<QQmlFunctionSorter *>(this), QMetaObject::InvokeMetaMethod,
            d->m_method.methodIndex(), argv);

    return (retVal == 0)
            ? QPartialOrdering::Equivalent
            : ((retVal < 0) ? QPartialOrdering::Less : QPartialOrdering::Greater);
}

QT_END_NAMESPACE

#include "moc_qqmlfunctionsorter_p.cpp"
