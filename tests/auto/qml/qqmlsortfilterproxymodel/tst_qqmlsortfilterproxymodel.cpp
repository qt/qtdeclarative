// Copyright (C) 2025 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

#include <QPointer>
#include <QStandardItemModel>
#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QQmlExpression>
#include <QtQml/qqmlcomponent.h>
#include <QtQuickTestUtils/private/qmlutils_p.h>
#include <QtQmlModels/private/qqmllistmodel_p.h>
#include <QtQmlModels/private/qqmlsortfilterproxymodel_p.h>
#include <QtQmlModels/private/qqmlvaluefilter_p.h>
#include <QtQmlModels/private/qqmlfunctionfilter_p.h>
#include <QtQmlModels/private/qqmlanyoffilter_p.h>
#include <QtQmlModels/private/qqmlalloffilter_p.h>
#include <QtQmlModels/private/qqmlstringsorter_p.h>
#include <QtQmlModels/private/qqmlfunctionsorter_p.h>
#include <QtQmlModels/private/qqmlregexpfilter_p.h>
#include <QtQmlModels/private/qqmlrangefilter_p.h>

class tst_QQmlSortFilterProxyModel : public QQmlDataTest
{
    Q_OBJECT

public:
    tst_QQmlSortFilterProxyModel() : QQmlDataTest(QT_QMLTEST_DATADIR) {}

private slots:
    void checkProxyModel();

    void validateSfpmFilterListProperty();
    void validateSfpmSorterListProperty();

    void validateFilters();
    void multipleFilters();
    void filterAbility();
    void filterInverted();
    void validateValueFilterProperties();
    void validateFunctionFilterProperties();
    void verifyDynamicSortFilterProperty();
    void functionFilterSuperClassMethod();
    void functionFilterParameterTypes_data();
    void functionFilterParameterTypes();

    void validateSorters_data();
    void validateSorters();
    void multipleSorters_data();
    void multipleSorters();
    void sorterAbility_data();
    void sorterAbility();
    void validateRoleSorterProperties_data();
    void validateRoleSorterProperties();
    void validateStringSorterProperties_data();
    void validateStringSorterProperties();
    void validateFunctionSorterProperties_data();
    void validateFunctionSorterProperties();
    void functionSorterSuperClassMethod();

    void primarySorter_data();
    void primarySorter();

    void primaryColumnWithoutSourceModel();
    void queriesWithoutSourceModel();
    void proxyOfProxyWithoutSourceModel();

    void anyOfFilter();
    void allOfFilter();
    void anyOfFilterInverted();
    void anyOfFilterEnabled();
    void nestedCompositeFilters();
    void invalidateParentWhenChildFilterEnabledOrDisabled();
    void invalidateChildWhenParentFilterEnabledOrDisabled();
    void compositeFiltersInQml();

    void validateRegExpFilterProperties();
    void regExpFilterInverted();
    void regExpFilterEnabled();
    void regExpFilterRegularExpression();
    void regExpFilterEmptyPattern();
    void regExpFilterEmptyPatternInQml();
    void regExpFilterInvalidPattern();
    void regExpFilterUnicode();
    void regExpFilterQmlPatterns();

    void validateRangeFilterProperties();
    void rangeFilterMinimumOnly();
    void rangeFilterMaximumOnly();
    void rangeFilterBothBounds();
    void rangeFilterExclusiveBounds();
    void rangeFilterDate();
    void rangeFilterDateTime();
    void rangeFilterString();
    void rangeFilterQmlBounds();

    void crashUntypedCompare_data();
    void crashUntypedCompare();

    void functionSorterCrashWhenOutlivesEngine();
};

class CustomTableModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    static const int s_rowCount = 5;
    static const int s_columnCount = 3;
    CustomTableModel(QObject *parent = nullptr) : QAbstractTableModel(parent) {
        m_data.resize(s_rowCount);
        for (int r = 0; r < s_rowCount; ++r) {
            auto &curRow = m_data[r];
            curRow.resize(s_columnCount);
            for (int c = 0; c < s_columnCount; ++c)
                m_data[r][c] = QString::fromLatin1("Data") + QString::number(r) + QString::number(c);
        }
    }
    QHash<int, QByteArray> roleNames() const override {
        QHash<int, QByteArray> roles;
        for (int columnIndex = 0; columnIndex < s_columnCount; columnIndex++)
            roles.insertOrAssign(Qt::UserRole + columnIndex,
                                 QString(QString::fromLatin1("column") + QString::number(columnIndex)).toUtf8());
        return roles;
    }
    int rowCount(const QModelIndex &parent = QModelIndex()) const override {
        return parent.isValid() ? 0 : m_data.count();
    }
    int columnCount(const QModelIndex &parent = QModelIndex()) const override {
        return parent.isValid() ? 0 : s_columnCount;
    }
    // 0, 1, 2 =>
    // if row == 0:
    //     first = 0
    //     last = count
    // else if (row == rowCount())
    //     first = rowCount - 1
    //     last = rowCount() - 1 + count
    // else
    //     first = row
    //     last = row + count
    bool insertRows(int row, int count, const QModelIndex &parent = QModelIndex()) override {
        int first = (row ? (row < rowCount() ? row : rowCount() - 1) : count - 1);
        int last = (row ? (row < rowCount() ? row + count - 1: rowCount() - 1 + count - 1) : count - 1);
        beginInsertRows(parent, first, last);
        int totalRowCount = rowCount() + count;
        m_data.resize(totalRowCount);
        for (int r = 0; r < totalRowCount; ++r) {
            auto &curRow = m_data[r];
            curRow.resize(columnCount());
            for (int c = 0; c < columnCount(); ++c)
                m_data[r][c] = QString::fromLatin1("Data") + QString::number(r) + QString::number(c);
        }
        endInsertRows();
        return true;
    }
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override {
        if ((role < Qt::UserRole && role >= Qt::UserRole + s_columnCount) || !index.isValid() || (index.column() != (role - Qt::UserRole)))
            return QVariant();
        return m_data[index.row()][role - Qt::UserRole];
    }
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override {
        if ((role < Qt::UserRole && role >= Qt::UserRole + s_columnCount) || !index.isValid() || (index.column() != (role - Qt::UserRole)))
            return false;
        m_data[index.row()][role - Qt::UserRole] = value;
        dataChanged(index, index, {role});
        return true;
    }
    QList<QList<QVariant>> m_data;
};

class ExpressionObject : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQmlScriptString scriptString READ scriptString WRITE setScriptString)

public:
    ExpressionObject(QObject *parent = nullptr) : QObject(parent) {}

    QQmlScriptString scriptString() const { return m_scriptString; }
    void setScriptString(QQmlScriptString scriptString) { m_scriptString = scriptString; }

private:
    QQmlScriptString m_scriptString;
};

void tst_QQmlSortFilterProxyModel::checkProxyModel()
{
    std::unique_ptr<QStandardItemModel> standardModel(new QStandardItemModel(2, 2, this));
    std::unique_ptr<QQmlSortFilterProxyModel> proxyModel(new QQmlSortFilterProxyModel(this));

    // Set the standard model as the source model to the proxy
    proxyModel->setSourceModel(standardModel.get());

    // Test proxy model to ensure that it abides by the rules of item models
    // QAbstractItemModelTester verifies it internally when its created
    {
        std::unique_ptr<QAbstractItemModelTester> abstractModelTest(new QAbstractItemModelTester(proxyModel.get(), this));
    }

    // Set data in the source model and verify the same can be accessed through the proxy model
    for (int row = 0; row < standardModel->rowCount(); ++row) {
        for (int column = 0; column < standardModel->columnCount(); ++column) {
            QString testData;
            testData += QString("Data") + QString::number(row) + QString::number(column);
            standardModel->setData(standardModel->index(row, column), testData, Qt::DisplayRole);
        }
    }

    // Reset the model to the standard model
    proxyModel->setSourceModel(standardModel.get());
    QCOMPARE(proxyModel->rowCount(), standardModel->rowCount());
    QCOMPARE(proxyModel->columnCount(), standardModel->columnCount());
    for (int row = 0; row < proxyModel->rowCount(); ++row) {
        for (int column = 0; column < proxyModel->columnCount(); ++column) {
            QString testData;
            testData += QString("Data") + QString::number(row) + QString::number(column);
            QCOMPARE(testData, proxyModel->data(proxyModel->index(row, column, QModelIndex()), Qt::DisplayRole));
        }
    }
}

void tst_QQmlSortFilterProxyModel::validateSfpmFilterListProperty()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    QSignalSpy filterChangedSignal(sfpmModel, SIGNAL(filtersChanged()));
    QVERIFY(filterChangedSignal.isValid());
    auto filters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    auto *valueFilter = object->property("valueFilter").value<QQmlValueFilter *>();
    QVERIFY(valueFilter);

    // Append filter to the sfpm filters list
    sfpmModel->filters().append(&filters, valueFilter);
    QCOMPARE(filterChangedSignal.count(), 1);
    QCOMPARE(filters.count(&filters), 1);

    auto *functionFilter = object->property("functionFilter0").value<QQmlFunctionFilter *>();
    QVERIFY(functionFilter);
    sfpmModel->filters().append(&filters, functionFilter);
    // Validate the count of the filters in the list
    QCOMPARE(filterChangedSignal.count(), 2);
    QCOMPARE(filters.count(&filters), 2);

    // Access the filters in the filter list
    QCOMPARE(filters.at(&filters, 0), valueFilter);
    QCOMPARE(filters.at(&filters, 1), functionFilter);

    // Clear the filter list
    sfpmModel->filters().clear(&filters);
    QCOMPARE(filterChangedSignal.count(), 3);
    QCOMPARE(filters.count(&filters), 0);
}

void tst_QQmlSortFilterProxyModel::validateFilters()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    CustomTableModel tableModel;
    QCOMPARE(tableModel.rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(tableModel.columnCount(), CustomTableModel::s_columnCount);

    // Set the value filter in Qml SFPM
    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&tableModel);
    auto filters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();

    auto resetFilters = [sfpmModel, &filters] {
        sfpmModel->filters().clear(&filters);
        QCOMPARE(sfpmModel->rowCount(), CustomTableModel::s_rowCount);
        QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
    };

    // Value filter
    {
        auto *valueFilter = object->property("valueFilter").value<QQmlValueFilter *>();
        QVERIFY(valueFilter);
        valueFilter->setValue(tableModel.data(tableModel.index(0, 0, QModelIndex()), Qt::UserRole));
        valueFilter->setColumn(0);
        valueFilter->setRoleName(QString::fromLatin1("column0"));

        sfpmModel->filters().append(&filters, valueFilter);
        QCOMPARE(sfpmModel->rowCount(), 1);
        QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0, QModelIndex()), Qt::UserRole),
                 tableModel.data(tableModel.index(0, 0, QModelIndex()), Qt::UserRole));
    }

    // Function filter
    {
        resetFilters();
        auto *functionFilter = object->property("functionFilter1").value<QQmlFunctionFilter *>();
        QVERIFY(functionFilter);
        functionFilter->setProperty("expression", "Data01");

        sfpmModel->filters().append(&filters, functionFilter);
        QCOMPARE(sfpmModel->rowCount(), 1);
        QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
    }

    resetFilters();
}

void tst_QQmlSortFilterProxyModel::multipleFilters()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    CustomTableModel tableModel;
    QCOMPARE(tableModel.rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(tableModel.columnCount(), CustomTableModel::s_columnCount);

    // Set the value filter in Qml SFPM
    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&tableModel);
    auto *functionFilter = object->property("functionFilter0").value<QQmlFunctionFilter *>();
    QVERIFY(functionFilter);
    functionFilter->setProperty("expression", "Data00");

    auto *valueFilter = object->property("valueFilter").value<QQmlValueFilter *>();
    QVERIFY(valueFilter);
    valueFilter->setValue(tableModel.data(tableModel.index(0, 0, QModelIndex()), Qt::UserRole));
    valueFilter->setColumn(0);
    valueFilter->setRoleName(QString::fromLatin1("column0"));

    auto filters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    QSignalSpy filterChangedSignal(sfpmModel, SIGNAL(filtersChanged()));
    sfpmModel->filters().append(&filters, functionFilter);
    QCOMPARE(filterChangedSignal.count(), 1);
    sfpmModel->filters().append(&filters, valueFilter);
    QCOMPARE(filterChangedSignal.count(), 2);
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), 3);
}

void tst_QQmlSortFilterProxyModel::filterAbility()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    CustomTableModel tableModel;
    QCOMPARE(tableModel.rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(tableModel.columnCount(), CustomTableModel::s_columnCount);

    // Set the value filter in Qml SFPM
    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&tableModel);

    auto *functionFilter = object->property("functionFilter0").value<QQmlFunctionFilter *>();
    QVERIFY(functionFilter);
    // Filter first two rows of data through regex
    functionFilter->setProperty("useRegularExpression", true);
    functionFilter->setProperty("expression", "Data[0-1]{2}");

    auto *valueFilter = object->property("valueFilter").value<QQmlValueFilter *>();
    QVERIFY(valueFilter);
    valueFilter->setValue(tableModel.data(tableModel.index(0, 0, QModelIndex()), Qt::UserRole));
    valueFilter->setColumn(0);
    valueFilter->setRoleName(QString::fromLatin1("column0"));

    auto filters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    QSignalSpy filterChangedSignal(sfpmModel, SIGNAL(filtersChanged()));
    sfpmModel->filters().append(&filters, functionFilter);
    QCOMPARE(filterChangedSignal.count(), 1);
    sfpmModel->filters().append(&filters, valueFilter);
    QCOMPARE(filterChangedSignal.count(), 2);
    // Function and role both filters the data
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), 3);
    // Disable the value filter and check the filtered data
    valueFilter->setEnabled(false);
    QCOMPARE(sfpmModel->filters().count(&filters), 2);
    // Function filter still enabled in the filters list
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->columnCount(), 3);
}

void tst_QQmlSortFilterProxyModel::filterInverted()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    CustomTableModel tableModel;
    QCOMPARE(tableModel.rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(tableModel.columnCount(), CustomTableModel::s_columnCount);

    // Set the value filter in Qml SFPM
    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&tableModel);
    auto *valueFilter = object->property("valueFilter").value<QQmlValueFilter *>();
    QVERIFY(valueFilter);
    valueFilter->setValue(tableModel.data(tableModel.index(0, 0, QModelIndex()), Qt::UserRole));
    valueFilter->setColumn(0);
    valueFilter->setRoleName(QString::fromLatin1("column0"));
    valueFilter->setInverted(true);
    auto filters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    QSignalSpy filterChangedSignal(sfpmModel, SIGNAL(filtersChanged()));
    sfpmModel->filters().append(&filters, valueFilter);
    QCOMPARE(filterChangedSignal.count(), 1);
    QCOMPARE(sfpmModel->rowCount(), 4);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
}

void tst_QQmlSortFilterProxyModel::validateValueFilterProperties()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    CustomTableModel tableModel;
    QCOMPARE(tableModel.rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(tableModel.columnCount(), CustomTableModel::s_columnCount);

    // Set the value filter in Qml SFPM
    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&tableModel);
    auto filters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    auto *valueFilter = object->property("valueFilter").value<QQmlValueFilter *>();
    QVERIFY(valueFilter);
    sfpmModel->filters().append(&filters, valueFilter);
    QCOMPARE(sfpmModel->filters().count(&filters), 1);

    QSignalSpy valueChngdSpy(valueFilter, &QQmlValueFilter::valueChanged);
    QVERIFY(valueChngdSpy.isValid());
    QSignalSpy roleNameChangedSpy(valueFilter, &QQmlValueFilter::roleNameChanged);
    QVERIFY(roleNameChangedSpy.isValid());
    QSignalSpy columnChangedSpy(valueFilter, &QQmlValueFilter::columnChanged);
    QVERIFY(columnChangedSpy.isValid());

    valueFilter->setRoleName(QString::fromLatin1("column1"));
    QCOMPARE(roleNameChangedSpy.count(), 1);
    valueFilter->setColumn(1);
    QCOMPARE(columnChangedSpy.count(), 1);
    valueFilter->setValue(tableModel.data(tableModel.index(1, 1, QModelIndex()), Qt::UserRole + 1));
    QCOMPARE(valueChngdSpy.count(), 1);
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 1, QModelIndex()), Qt::UserRole + 1),
             tableModel.data(tableModel.index(1, 1, QModelIndex()), Qt::UserRole + 1));

    valueFilter->setRoleName(QString::fromLatin1("column2"));
    QCOMPARE(roleNameChangedSpy.count(), 2);
    QCOMPARE(sfpmModel->rowCount(), 0);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
    valueFilter->setValue(tableModel.data(tableModel.index(2, 2, QModelIndex()), Qt::UserRole + 2));
    QCOMPARE(valueChngdSpy.count(), 2);
    valueFilter->setColumn(2);
    QCOMPARE(columnChangedSpy.count(), 2);
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 2, QModelIndex()), Qt::UserRole + 2),
             tableModel.data(tableModel.index(2, 2, QModelIndex()), Qt::UserRole + 2));

    valueFilter->setColumn(-1);
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 2, QModelIndex()), Qt::UserRole + 2),
             tableModel.data(tableModel.index(2, 2, QModelIndex()), Qt::UserRole + 2));
}

void tst_QQmlSortFilterProxyModel::validateFunctionFilterProperties()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    CustomTableModel tableModel;
    QCOMPARE(tableModel.rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(tableModel.columnCount(), CustomTableModel::s_columnCount);

    // Set the value filter in Qml SFPM
    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&tableModel);
    auto filters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();

    auto *functionFilter = object->property("functionFilter1").value<QQmlFunctionFilter *>();
    QVERIFY(functionFilter);
    functionFilter->setProperty("useRegularExpression", true);
    functionFilter->setProperty("expression", ".*");

    filters.append(&filters, functionFilter);
    QCOMPARE(sfpmModel->rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);

    functionFilter->setProperty("expression", "Data01");
    // Need to reset here because the model does not see the change in the filter's expression.
    filters.clear(&filters);
    filters.append(&filters, functionFilter);

    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
}

void tst_QQmlSortFilterProxyModel::verifyDynamicSortFilterProperty()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    CustomTableModel tableModel;
    QCOMPARE(tableModel.rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(tableModel.columnCount(), CustomTableModel::s_columnCount);

    // Set the value filter in Qml SFPM
    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&tableModel);
    QCOMPARE(sfpmModel->rowCount(), CustomTableModel::s_rowCount);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);

    auto filters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    QCOMPARE(filters.count(&filters), 0);

    auto *functionFilter = object->property("functionFilter1").value<QQmlFunctionFilter *>();
    functionFilter->setProperty("expression", "Data01");
    QVERIFY(functionFilter);
    filters.append(&filters, functionFilter);
    QCOMPARE(filters.count(&filters), 1);
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);

    QCOMPARE(sfpmModel->dynamicSortFilter(), true);
    sfpmModel->setDynamicSortFilter(false);
    QCOMPARE(sfpmModel->dynamicSortFilter(), false);
    tableModel.setData(tableModel.index(0, 1), QString::fromLatin1("Data99"), Qt::UserRole + 1);
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);

    sfpmModel->invalidate();
    QCOMPARE(sfpmModel->rowCount(), 0);
}

void tst_QQmlSortFilterProxyModel::validateSfpmSorterListProperty()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    QSignalSpy sorterChangedSignal(sfpmModel, SIGNAL(sortersChanged()));
    QVERIFY(sorterChangedSignal.isValid());
    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    auto *roleSorter = object->property("roleSorter").value<QQmlRoleSorter *>();
    QVERIFY(roleSorter);

    // Append filter to the sfpm filters list
    sfpmModel->sorters().append(&sorters, roleSorter);
    QCOMPARE(sorterChangedSignal.count(), 1);
    QCOMPARE(sorters.count(&sorters), 1);

    auto *stringSorter = object->property("stringSorter").value<QQmlStringSorter *>();
    QVERIFY(stringSorter);
    sfpmModel->sorters().append(&sorters, stringSorter);
    // Validate the count of the filters in the list
    QCOMPARE(sorterChangedSignal.count(), 2);
    QCOMPARE(sorters.count(&sorters), 2);

    // Access the filters in the filter list
    QCOMPARE(sorters.at(&sorters, 0), roleSorter);
    QCOMPARE(sorters.at(&sorters, 1), stringSorter);

    // Clear the filter list
    sfpmModel->sorters().clear(&sorters);
    QCOMPARE(sorterChangedSignal.count(), 3);
    QCOMPARE(sorters.count(&sorters), 0);
}

void tst_QQmlSortFilterProxyModel::validateSorters_data()
{
    QTest::addColumn<QString>("sorterType");
    QTest::addColumn<Qt::SortOrder>("sortOrder");
    QTest::addColumn<QStringList>("initial");
    QTest::addColumn<QStringList>("expected");

    QTest::newRow("role sorter ascending") << "roleSorter"
                                           << Qt::AscendingOrder
                                           << QStringList{"canvas", "test", "shine", "beneficiary", "withdrawal"}
                                           << QStringList{"beneficiary", "canvas", "shine", "test", "withdrawal"};
    QTest::newRow("role sorter descending") << "roleSorter"
                                            << Qt::DescendingOrder
                                            << QStringList{"canvas", "test", "shine", "beneficiary", "withdrawal"}
                                            << QStringList{"withdrawal", "test", "shine", "canvas", "beneficiary"};

    QTest::newRow("string sorter ascending") << "stringSorter"
                                             << Qt::AscendingOrder
                                             << QStringList{"æfgt", "abcd", "zyd", "Æagt", "Øtyu"}
                                             << QStringList{"abcd", "zyd", "Æagt", "æfgt", "Øtyu"};
    QTest::newRow("string sorter descending") << "stringSorter"
                                              << Qt::DescendingOrder
                                             << QStringList{"æfgt", "abcd", "zyd", "Æagt", "Øtyu"}
                                             << QStringList{"Øtyu", "æfgt", "Æagt", "zyd", "abcd"};


    QTest::newRow("function sorter ascending") << "functionSorter"
                                                 << Qt::AscendingOrder
                                                 << QStringList{"I", "X", "IV", "IX", "V"}
                                                 << QStringList{"I", "IV", "V", "IX", "X"};
    QTest::newRow("function sorter descending") << "functionSorter"
                                                  << Qt::DescendingOrder
                                                  << QStringList{"I", "X", "IV", "IX", "V"}
                                                  << QStringList{"X", "IX", "V", "IV", "I"};
}

void tst_QQmlSortFilterProxyModel::validateSorters()
{
    QFETCH(QString, sorterType);
    QFETCH(Qt::SortOrder, sortOrder);
    QFETCH(QStringList, initial);
    QFETCH(QStringList, expected);

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    QStandardItemModel standardModel;
    for (const auto &data : initial)
        standardModel.appendRow(new QStandardItem(data));

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);
    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    auto *sorter = object->property(sorterType.toLatin1()).value<QQmlSorterBase *>();
    QVERIFY(sorter);
    sorter->setSortOrder(sortOrder);

    // Set the language and terrritory for the collation
    if (auto stringSorter = qobject_cast<QQmlStringSorter *>(sorter))
        stringSorter->setLocale(QLocale(QLocale::NorwegianBokmal, QLocale::Country::Norway));

    // Create expression on the fly and use it for the function sorter
    if (auto functionSorter = qobject_cast<QQmlFunctionSorter *>(sorter)) {
        functionSorter->setProperty("expression",
                                    "(sfpmTestObject.getValue(lhsData.display) < sfpmTestObject.getValue(rhsData.display)) ? -1 : \
                                     (sfpmTestObject.getValue(lhsData.display) === sfpmTestObject.getValue(rhsData.display)) ? 0 : 1");
    }

    sorters.append(&sorters, sorter);
    QCOMPARE(sorters.count(&sorters), 1);
    int row = 0;
    for (const auto &data: expected)
        QCOMPARE(sfpmModel->data(sfpmModel->index(row++, 0, QModelIndex())), data);
}

void tst_QQmlSortFilterProxyModel::multipleSorters_data()
{
    QTest::addColumn<QStringList>("sortersList");
    QTest::addColumn<Qt::SortOrder>("sortOrder");
    QTest::addColumn<QList<QVariantList>>("initialColumnData");
    QTest::addColumn<QList<QVariantList>>("expectedColumnData");

    QTest::newRow("multiple sorters") << QStringList({"roleSorter", "stringSorter"})
                                      << Qt::AscendingOrder
                                      << QList<QVariantList>({{"abc", "ghi", "def", "xyz", "abc"}, {25, 36, 20, 30, 17}})
                                      << QList<QVariantList>({{"abc", "abc", "def", "ghi", "xyz"}, {17, 25, 20, 36, 30}});
}

void tst_QQmlSortFilterProxyModel::multipleSorters()
{
    QFETCH(QStringList, sortersList);
    QFETCH(Qt::SortOrder, sortOrder);
    QFETCH(QList<QVariantList>, initialColumnData);
    QFETCH(QList<QVariantList>, expectedColumnData);

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    QStandardItemModel standardModel(initialColumnData.at(0).count(), initialColumnData.count());
    int column = -1;
    for (const auto &columndata : initialColumnData) {
        int row = 0; ++column;
        for (const auto &data: columndata)
            standardModel.setData(standardModel.index(row++, column, QModelIndex()), data, Qt::DisplayRole);
    }

    auto *sorter1 = object->property(sortersList.at(0).toLatin1()).value<QQmlSorterBase *>(); // RoleSorter
    QVERIFY(sorter1);
    sorter1->setSortOrder(sortOrder);
    sorter1->setColumn(1);

    auto *sorter2 = object->property(sortersList.at(1).toLatin1()).value<QQmlSorterBase *>(); // StringSorter
    QVERIFY(sorter2);
    sorter2->setSortOrder(sortOrder);
    sorter2->setColumn(0);

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);
    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    sorters.append(&sorters, sorter2); // String sorter (for column 0)
    sorters.append(&sorters, sorter1); // Role sorter (for column 1)

    int expcolumn = -1;
    for (const auto &columndata : expectedColumnData) {
        int row = 0; ++expcolumn;
        for (const auto &data: columndata)
            QCOMPARE(sfpmModel->data(sfpmModel->index(row++, expcolumn, QModelIndex()), Qt::DisplayRole), data);
    }
}

void tst_QQmlSortFilterProxyModel::sorterAbility_data()
{
    QTest::addColumn<QStringList>("sortersList");
    QTest::addColumn<QVariantList>("sortersAbility");
    QTest::addColumn<Qt::SortOrder>("sortOrder");
    QTest::addColumn<QList<QVariantList>>("initialColumnData");
    QTest::addColumn<QList<QVariantList>>("expectedColumnData");

    QTest::newRow("enable or disable sorter") << QStringList({"roleSorter", "stringSorter"})
                                      << QVariantList({false, true})
                                      << Qt::AscendingOrder
                                      << QList<QVariantList>({{"abc", "ghi", "def", "xyz", "abc"}, {25, 36, 20, 30, 17}})
                                      << QList<QVariantList>({{"abc", "abc", "def", "ghi", "xyz"}, {25, 17, 20, 36, 30}});
}

void tst_QQmlSortFilterProxyModel::sorterAbility()
{
    QFETCH(QStringList, sortersList);
    QFETCH(Qt::SortOrder, sortOrder);
    QFETCH(QVariantList, sortersAbility);
    QFETCH(QList<QVariantList>, initialColumnData);
    QFETCH(QList<QVariantList>, expectedColumnData);

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    QStandardItemModel standardModel(initialColumnData.at(0).count(), initialColumnData.count());
    int column = -1;
    for (const auto &columnData : initialColumnData) {
        int row = 0; ++column;
        for (const auto &data: columnData)
            standardModel.setData(standardModel.index(row++, column, QModelIndex()), data, Qt::DisplayRole);
    }

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);

    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    auto *sorter1 = object->property(sortersList.at(0).toLatin1()).value<QQmlSorterBase *>();
    QVERIFY(sorter1);
    sorter1->setSortOrder(sortOrder);
    auto *sorter2 = object->property(sortersList.at(1).toLatin1()).value<QQmlSorterBase *>();
    QVERIFY(sorter2);
    sorter2->setSortOrder(sortOrder);

    sorters.append(&sorters, sorter2);
    sorters.append(&sorters, sorter1);

    // Disable the role sorter and thus sorting shall be restored to the previous state
    if (!sortersAbility.at(0).value<bool>())
        sorter1->setEnabled(false);

    column = -1;
    for (const auto &columnData : expectedColumnData) {
        int row = 0; ++column;
        for (const auto &data: columnData)
            QCOMPARE(sfpmModel->data(sfpmModel->index(row++, column, QModelIndex()), Qt::DisplayRole), data);
    }
}

void tst_QQmlSortFilterProxyModel::validateRoleSorterProperties_data()
{
    QTest::addColumn<QString>("sorterType");
    QTest::addColumn<Qt::SortOrder>("sortOrder");
    QTest::addColumn<int>("sortColumn");
    QTest::addColumn<bool>("sorterAbility");
    QTest::addColumn<QList<QVariantList>>("initialColumnData");
    QTest::addColumn<QList<QVariantList>>("expectedColumnData");

    QTest::newRow("role sorter enabled_ascend_column0") << "roleSorter"
                                            << Qt::AscendingOrder << 0 << true
                                            << QList<QVariantList>({{"abc", "ghi", "def", "xyz", "abc"}, {25, 36, 20, 30, 17}})
                                            << QList<QVariantList>({{"abc", "abc", "def", "ghi", "xyz"}, {25, 17, 20, 36, 30}});

    QTest::newRow("role sorter enabled_descend_column1") << "roleSorter"
                                            << Qt::DescendingOrder << 1 << true
                                            << QList<QVariantList>({{"abc", "ghi", "def", "xyz", "abc"}, {25, 36, 20, 30, 17}})
                                            << QList<QVariantList>({{"ghi", "xyz", "abc", "def", "abc"}, {36, 30, 25, 20, 17}});

    QTest::newRow("role sorter disabled_descend_column0") << "roleSorter"
                                            << Qt::AscendingOrder << 0 << false
                                            << QList<QVariantList>({{"abc", "ghi", "def", "xyz", "abc"}, {25, 36, 20, 30, 17}})
                                            << QList<QVariantList>({{"abc", "ghi", "def", "xyz", "abc"}, {25, 36, 20, 30, 17}});
}

void tst_QQmlSortFilterProxyModel::validateRoleSorterProperties()
{
    QFETCH(QString, sorterType);
    QFETCH(Qt::SortOrder, sortOrder);
    QFETCH(int, sortColumn);
    QFETCH(bool, sorterAbility);
    QFETCH(QList<QVariantList>, initialColumnData);
    QFETCH(QList<QVariantList>, expectedColumnData);

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    QStandardItemModel standardModel(initialColumnData.at(0).count(), initialColumnData.count());
    int column = -1;
    for (const auto &columnData: initialColumnData) {
        int row = 0; ++column;
        for (const auto &data: columnData)
            standardModel.setData(standardModel.index(row++, column, QModelIndex()), data, Qt::DisplayRole);
    }

    auto *sorter = object->property(sorterType.toLatin1()).value<QQmlSorterBase *>();
    QVERIFY(sorter);
    sorter->setColumn(sortColumn);
    sorter->setSortOrder(sortOrder);
    sorter->setEnabled(sorterAbility);

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    sfpmModel->setSourceModel(&standardModel);
    sorters.append(&sorters, sorter);

    column = -1;
    for (const auto &columnData : expectedColumnData) {
        int row = 0; ++column;
        for (const auto &data: columnData)
            QCOMPARE(sfpmModel->data(sfpmModel->index(row++, column, QModelIndex()), Qt::DisplayRole), data);
    }
}

void tst_QQmlSortFilterProxyModel::validateStringSorterProperties_data()
{
    QTest::addColumn<QString>("sorterType");
    QTest::addColumn<bool>("ignorePunctuation");
    QTest::addColumn<QString>("locale");
    QTest::addColumn<bool>("numericMode");

    QTest::addColumn<QVariantList>("initialColumnData");
    QTest::addColumn<QVariantList>("expectedColumnData");

    QTest::newRow("string sorter incorrect locale") << "stringSorter"
                                                    << false << "en_GB" << false
                                                    << QVariantList({"æfgt", "abcd", "zyd", "Æagt", "Øtyu"})
                                                    << QVariantList({"abcd", "Æagt", "æfgt", "Øtyu", "zyd"});

    QTest::newRow("string sorter correct locale") << "stringSorter"
                                                << false << "nb_NO" << false
                                                << QVariantList({"æfgt", "abcd", "zyd", "Æagt", "Øtyu"})
                                                << QVariantList({"abcd", "zyd", "Æagt", "æfgt", "Øtyu"});

    QTest::newRow("string sorter ignore punctuation") << "stringSorter"
                                                << true << "nb_NO" << false
                                                << QVariantList({"æfgt", "&abcd", "!zyd", "Æagt", "Øtyu"})
                                                << QVariantList({"&abcd", "!zyd", "Æagt", "æfgt", "Øtyu"});

    QTest::newRow("string sorter enable punctuation") << "stringSorter"
                                                << false << "nb_NO" << false
                                                << QVariantList({"æfgt", "&abcd", "!zyd", "Æagt", "Øtyu"})
                                                << QVariantList({"!zyd", "&abcd", "Æagt", "æfgt", "Øtyu"});

    QTest::newRow("string sorter enable numeral mode") << "stringSorter"
                                                   << false << "nb_NO" << true
                                                   << QVariantList({"æ97fgt", "1000abcd", "30zyd", "100Æagt", "99Øtyu"})
                                                   << QVariantList({"30zyd", "99Øtyu", "100Æagt", "1000abcd", "æ97fgt"});

    QTest::newRow("string sorter unset numeral mode") << "stringSorter"
                                               << false << "nb_NO" << false
                                               << QVariantList({"æ97fgt", "1000abcd", "30zyd", "100Æagt", "99Øtyu"})
                                               << QVariantList({"1000abcd", "100Æagt", "30zyd", "99Øtyu", "æ97fgt"});
}

void tst_QQmlSortFilterProxyModel::validateStringSorterProperties()
{
    QFETCH(QString, sorterType);
    QFETCH(bool, ignorePunctuation);
    QFETCH(QString, locale);
    QFETCH(bool, numericMode);

    QFETCH(QVariantList, initialColumnData);
    QFETCH(QVariantList, expectedColumnData);

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    QStandardItemModel standardModel(initialColumnData.count(), 1);
    int row = -1;
    for (const auto &data: initialColumnData)
        standardModel.setData(standardModel.index(++row, 0, QModelIndex()), data, Qt::DisplayRole);

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);

    auto *sorter = object->property(sorterType.toLatin1()).value<QQmlStringSorter *>();
    QVERIFY(sorter);
    sorter->setIgnorePunctuation(ignorePunctuation);
    sorter->setNumericMode(numericMode);
    sorter->setLocale(QLocale(locale));

    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    sorters.append(&sorters, sorter);

    row = -1;
    for (const auto &data: expectedColumnData)
        QCOMPARE(sfpmModel->data(sfpmModel->index(++row, 0, QModelIndex()), Qt::DisplayRole), data);
}

void tst_QQmlSortFilterProxyModel::validateFunctionSorterProperties_data()
{
    QTest::addColumn<QString>("sorterType");
    QTest::addColumn<QString>("expression");
    QTest::addColumn<QVariantList>("initialColumnData");
    QTest::addColumn<QVariantList>("expectedColumnData");

    QTest::newRow("function sorter no role data")
            << "functionSorter"
            << "(lhsData.display < rhsData.display) ? -1 : 1"
            << QVariantList({"V", "IV", "X", "IX", "III"})
            << QVariantList({"III", "IV", "IX", "V", "X"});

    QTest::newRow("function sorter access incorrect role names")
            << "functionSorter"
            << "(lhsData.display1 < rhsData.display2) ? -1 : 1"
            << QVariantList({"V", "IV", "X", "IX", "III"})
            << QVariantList({"V", "IV", "X", "IX", "III"});

    QTest::newRow("function sorter access valid role name")
            << "functionSorter"
            << "(sfpmTestObject.getValue(lhsData.display) < sfpmTestObject.getValue(rhsData.display) ? 1 : -1)"
            << QVariantList({"V", "IV", "X", "IX", "III"})
            << QVariantList({"X", "IX", "V", "IV", "III"});
}

void tst_QQmlSortFilterProxyModel::functionSorterSuperClassMethod()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmSuperClassFilterSorter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    const QStringList initial = {"cherry", "apple", "banana"};
    QStandardItemModel standardModel;
    for (const auto &data : initial)
        standardModel.appendRow(new QStandardItem(data));

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);

    auto *sorter = object->property("derivedSorter").value<QQmlSorterBase *>();
    QVERIFY(sorter);

    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    sorters.append(&sorters, sorter);
    QCOMPARE(sorters.count(&sorters), 1);

    const QStringList expectedAscending = {"apple", "banana", "cherry"};
    int row = 0;
    for (const auto &data : expectedAscending)
        QCOMPARE(sfpmModel->data(sfpmModel->index(row++, 0, QModelIndex()), Qt::DisplayRole), data);

    auto *sfpmOverrideModel = object->property("sfpmOverrideProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmOverrideModel);
    sfpmOverrideModel->setSourceModel(&standardModel);

    auto *overrideSorter = object->property("overrideSorter").value<QQmlSorterBase *>();
    QVERIFY(overrideSorter);

    auto overrideSorters = sfpmOverrideModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    overrideSorters.append(&overrideSorters, overrideSorter);
    QCOMPARE(overrideSorters.count(&overrideSorters), 1);

    const QStringList expectedDescending = {"cherry", "banana", "apple"};
    row = 0;
    for (const auto &data : expectedDescending)
        QCOMPARE(sfpmOverrideModel->data(sfpmOverrideModel->index(row++, 0, QModelIndex()), Qt::DisplayRole), data);
}

class FunctionFilterTestModel : public QAbstractListModel
{
public:
    enum Roles {
        HashDataRole = Qt::UserRole + 1,
        MapDataRole,
        ListDataRole,
        NestedDataRole,
        IntDataRole
    };

    explicit FunctionFilterTestModel(const QList<int> &values, QObject *parent = nullptr)
        : QAbstractListModel(parent), m_values(values)
    {}

    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : int(m_values.size());
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!checkIndex(index, CheckIndexOption::IndexIsValid))
            return {};

        const int value = m_values.at(index.row());
        switch (role) {
        case Qt::DisplayRole:
            return QString::number(value);
        case HashDataRole: {
            QVariantHash hash;
            hash.insert(QStringLiteral("testValue"), value);
            return hash;
        }
        case MapDataRole: {
            const QVariantMap map = { { QStringLiteral("testValue"), value } };
            return map;
        }
        case ListDataRole:
            return QVariantList{ value, value };
        case NestedDataRole: {
            const QVariantMap map = { { QStringLiteral("testValue"), value } };
            return QVariantMap{ { QStringLiteral("items"), QVariantList{ map } } };
        }
        case IntDataRole:
            return value;
        }
        return {};
    }

    QHash<int, QByteArray> roleNames() const override
    {
        return { { Qt::DisplayRole, "display" },
                 { HashDataRole, "hashData" },
                 { MapDataRole, "mapData" },
                 { ListDataRole, "listData" },
                 { NestedDataRole, "nestedData" },
                 { IntDataRole, "intData" } };
    }

private:
    QList<int> m_values;
};

QStringList displayedRows(const QAbstractItemModel *model)
{
    QStringList rows;
    for (int row = 0; row < model->rowCount(); ++row)
        rows << model->data(model->index(row, 0), Qt::DisplayRole).toString();
    return rows;
}

void tst_QQmlSortFilterProxyModel::functionFilterParameterTypes_data()
{
    QTest::addColumn<QString>("proxyName");

    QTest::newRow("var: QVariantHash") << QStringLiteral("hashModel");
    QTest::newRow("var: QVariantMap") << QStringLiteral("mapModel");
    QTest::newRow("var: QVariantList") << QStringLiteral("listModel");
    QTest::newRow("var: nested containers") << QStringLiteral("nestedModel");
    QTest::newRow("var: int") << QStringLiteral("varIntModel");
    QTest::newRow("int") << QStringLiteral("intModel");
}

void tst_QQmlSortFilterProxyModel::functionFilterParameterTypes()
{
    QFETCH(QString, proxyName);

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmFunctionFilterParameterTypes.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    FunctionFilterTestModel sourceModel({ 42, 7, 42 });
    auto *sfpmModel = object->property(proxyName.toUtf8()).value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&sourceModel);

    // The filter accepts the rows whose value equals its searchValue (42)
    QCOMPARE(displayedRows(sfpmModel), QStringList({ QStringLiteral("42"), QStringLiteral("42") }));

    // The filter receives the values again after a change of searchValue
    auto filters = sfpmModel->filters();
    QCOMPARE(filters.count(&filters), 1);
    QQmlFilterBase *filter = filters.at(&filters, 0);
    QVERIFY(filter->setProperty("searchValue", 7));
    sfpmModel->invalidate();
    QCOMPARE(displayedRows(sfpmModel), QStringList({ QStringLiteral("7") }));
}

void tst_QQmlSortFilterProxyModel::functionFilterSuperClassMethod()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmSuperClassFilterSorter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    const QStringList initial = {"cherry", "apple", "banana"};
    QStandardItemModel standardModel;
    for (const auto &data : initial)
        standardModel.appendRow(new QStandardItem(data));

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);

    auto *filter = object->property("derivedFilter").value<QQmlFilterBase *>();
    QVERIFY(filter);

    auto filters = sfpmModel->filters();
    filters.append(&filters, filter);
    QCOMPARE(filters.count(&filters), 1);

    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0, QModelIndex()), Qt::DisplayRole), QStringLiteral("cherry"));

    auto *sfpmOverrideModel = object->property("sfpmOverrideProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmOverrideModel);
    sfpmOverrideModel->setSourceModel(&standardModel);

    auto *overrideFilter = object->property("overrideFilter").value<QQmlFilterBase *>();
    QVERIFY(overrideFilter);

    auto overrideFilters = sfpmOverrideModel->filters();
    overrideFilters.append(&overrideFilters, overrideFilter);
    QCOMPARE(overrideFilters.count(&overrideFilters), 1);

    QCOMPARE(sfpmOverrideModel->rowCount(), 2);
    QCOMPARE(sfpmOverrideModel->data(sfpmOverrideModel->index(0, 0, QModelIndex()), Qt::DisplayRole), QStringLiteral("apple"));
    QCOMPARE(sfpmOverrideModel->data(sfpmOverrideModel->index(1, 0, QModelIndex()), Qt::DisplayRole), QStringLiteral("banana"));
}

void tst_QQmlSortFilterProxyModel::validateFunctionSorterProperties()
{
    QFETCH(QString, sorterType);
    QFETCH(QString, expression);
    QFETCH(QVariantList, initialColumnData);
    QFETCH(QVariantList, expectedColumnData);

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    QStandardItemModel standardModel(initialColumnData.count(), 1);
    int row = -1;
    for (const auto &data: initialColumnData)
        standardModel.setData(standardModel.index(++row, 0, QModelIndex()), data, Qt::DisplayRole);

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);

    auto *sorter = object->property(sorterType.toLatin1()).value<QQmlFunctionSorter *>();
    QVERIFY(sorter);

    // Custom qml property specifically for testing
    if (!expression.isEmpty())
        sorter->setProperty("expression", expression);

    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    sorters.append(&sorters, sorter);

    row = -1;
    for (const auto &data: expectedColumnData)
        QCOMPARE(sfpmModel->data(sfpmModel->index(++row, 0, QModelIndex()), Qt::DisplayRole), data);
}

void tst_QQmlSortFilterProxyModel::primarySorter_data()
{
    QTest::addColumn<QString>("sorter");
    QTest::addColumn<QString>("primarySorter");
    QTest::addColumn<int>("primarySortColumn");
    QTest::addColumn<Qt::SortOrder>("sortOrder");
    QTest::addColumn<QList<QVariantList>>("initialColumnData");
    QTest::addColumn<QList<QVariantList>>("expectedColumnData");

    QTest::newRow("multiple sorters") << "stringSorter"
                                      << "roleSorter"
                                      << 1
                                      << Qt::AscendingOrder
                                      << QList<QVariantList>({{"abc", "ghi", "def", "xyz", "abc"}, {25, 36, 20, 30, 17}})
                                      << QList<QVariantList>({{"abc", "def", "abc", "xyz", "ghi"}, {17, 20, 25, 30, 36}});
}

void tst_QQmlSortFilterProxyModel::primarySorter()
{
    QFETCH(QString, sorter);
    QFETCH(QString, primarySorter);
    QFETCH(int, primarySortColumn);
    QFETCH(Qt::SortOrder, sortOrder);
    QFETCH(QList<QVariantList>, initialColumnData);
    QFETCH(QList<QVariantList>, expectedColumnData);

    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    QStandardItemModel standardModel(initialColumnData.at(0).count(), initialColumnData.count());
    int column = -1;
    for (const auto &columnData : initialColumnData) {
        int row = 0; ++column;
        for (const auto &data: columnData)
            standardModel.setData(standardModel.index(row++, column, QModelIndex()), data, Qt::DisplayRole);
    }

    auto *sorter1 = object->property(sorter.toLatin1()).value<QQmlSorterBase *>(); // String Sorter
    QVERIFY(sorter1);
    sorter1->setSortOrder(sortOrder);
    sorter1->setColumn(0);
    sorter1->setPriority(0);

    auto *primarySorter1 = object->property(primarySorter.toLatin1()).value<QQmlSorterBase *>(); // Role Sorter as the primary sorter
    QVERIFY(primarySorter1);
    primarySorter1->setSortOrder(sortOrder);
    primarySorter1->setColumn(primarySortColumn);
    primarySorter1->setPriority(1);

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);
    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    sorters.append(&sorters, sorter1);
    sorters.append(&sorters, primarySorter1);

    sfpmModel->setPrimarySorter(primarySorter1);

    column = -1;
    for (const auto &columnData : expectedColumnData) {
        int row = 0; ++column;
        for (const auto &data: columnData)
            QCOMPARE(sfpmModel->data(sfpmModel->index(row++, column, QModelIndex()), Qt::DisplayRole), data);
    }
}

void tst_QQmlSortFilterProxyModel::primaryColumnWithoutSourceModel()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    QVERIFY(!sfpmModel->sourceModel());

    // This used to assert in create_mapping() because no source model was set.
    sfpmModel->setPrimarySortColumn(1);
}

void tst_QQmlSortFilterProxyModel::queriesWithoutSourceModel()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCommon.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    QVERIFY(!sfpmModel->sourceModel());

    // These used to assert in create_mapping() because no source model was set.
    QCOMPARE(sfpmModel->rowCount(), 0);
    QCOMPARE(sfpmModel->columnCount(), 0);
    QVERIFY(!sfpmModel->index(0, 0).isValid());
    QVERIFY(!sfpmModel->headerData(0, Qt::Horizontal).isValid());
    QVERIFY(!sfpmModel->setHeaderData(0, Qt::Horizontal, QStringLiteral("header")));
    QVERIFY(!sfpmModel->insertRows(0, 1));
    QVERIFY(!sfpmModel->insertColumns(0, 1));
    QVERIFY(!sfpmModel->removeRows(0, 1));
    QVERIFY(!sfpmModel->removeColumns(0, 1));
}

void tst_QQmlSortFilterProxyModel::proxyOfProxyWithoutSourceModel()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmProxyChain.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    // Setting the outer proxy's source used to assert in create_mapping(),
    // because the inner proxy has no source model of its own.
    QScopedPointer<QObject> object(component.create());
    QVERIFY2(!object.isNull(), qPrintable(component.errorString()));

    auto *innerProxyModel = object->property("innerProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(innerProxyModel);
    QVERIFY(!innerProxyModel->sourceModel());
    auto *outerProxyModel = object->property("outerProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(outerProxyModel);
    QCOMPARE(outerProxyModel->sourceModel(), innerProxyModel);
    QCOMPARE(outerProxyModel->rowCount(), 0);

    // Once the inner proxy gets a source, its rows should show up in the outer one.
    QStandardItemModel sourceModel;
    for (int rowIndex = 0; rowIndex < 3; ++rowIndex)
        sourceModel.appendRow(new QStandardItem(QStringLiteral("item")));
    innerProxyModel->setSourceModel(&sourceModel);
    QCOMPARE(innerProxyModel->rowCount(), 3);
    QCOMPARE(outerProxyModel->rowCount(), 3);
}

void tst_QQmlSortFilterProxyModel::anyOfFilter()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCompositeFilters.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);

    CustomTableModel tableModel;
    sfpmModel->setSourceModel(&tableModel);

    auto *childFilter1 = object->property("anyOfChild1").value<QQmlValueFilter *>();
    QVERIFY(childFilter1);
    auto *childFilter2 = object->property("anyOfChild2").value<QQmlValueFilter *>();
    QVERIFY(childFilter2);
    auto *anyOfFilter  = object->property("anyOfFilter").value<QQmlAnyOfFilter *>();
    QVERIFY(anyOfFilter);

    // child1 matches row 0, child2 matches row 1
    childFilter1->setRoleName("column0");
    childFilter1->setValue(tableModel.data(tableModel.index(0, 0), Qt::UserRole)); // "Data00"
    childFilter2->setRoleName("column0");
    childFilter2->setValue(tableModel.data(tableModel.index(1, 0), Qt::UserRole)); // "Data10"

    auto childFilters = anyOfFilter->filtersListProperty();
    anyOfFilter->filtersListProperty().append(&childFilters, childFilter1);
    anyOfFilter->filtersListProperty().append(&childFilters, childFilter2);

    auto sfpmFilters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    sfpmModel->filters().append(&sfpmFilters, anyOfFilter);

    // OR logic, 2 rows should be visible
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0, QModelIndex()), Qt::UserRole),
             tableModel.data(tableModel.index(0, 0, QModelIndex()), Qt::UserRole));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0, QModelIndex()), Qt::UserRole),
             tableModel.data(tableModel.index(1, 0, QModelIndex()), Qt::UserRole));
}

void tst_QQmlSortFilterProxyModel::allOfFilter()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCompositeFilters.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);

    CustomTableModel tableModel;
    sfpmModel->setSourceModel(&tableModel);

    auto *childFilter1 = object->property("allOfChild1").value<QQmlValueFilter *>();
    QVERIFY(childFilter1);
    auto *childFilter2 = object->property("allOfChild2").value<QQmlValueFilter *>();
    QVERIFY(childFilter2);
    auto *allOfFilter  = object->property("allOfFilter").value<QQmlAllOfFilter *>();
    QVERIFY(allOfFilter);

    // child1 matches row 0 via column0, child2 matches row 0 via column1
    // Only row 0 satisfies both conditions
    childFilter1->setRoleName("column0");
    childFilter1->setValue(tableModel.data(tableModel.index(0, 0), Qt::UserRole)); // "Data00"
    childFilter2->setRoleName("column1");
    childFilter2->setValue(tableModel.data(tableModel.index(0, 1), Qt::UserRole + 1)); // "Data01"

    auto childFilters = allOfFilter->filtersListProperty();
    allOfFilter->filtersListProperty().append(&childFilters, childFilter1);
    allOfFilter->filtersListProperty().append(&childFilters, childFilter2);

    auto sfpmFilters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    sfpmModel->filters().append(&sfpmFilters, allOfFilter);

    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->columnCount(), CustomTableModel::s_columnCount);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0, QModelIndex()), Qt::UserRole),
             tableModel.data(tableModel.index(0, 0), Qt::UserRole));
}

void tst_QQmlSortFilterProxyModel::anyOfFilterInverted()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCompositeFilters.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);

    CustomTableModel tableModel;
    sfpmModel->setSourceModel(&tableModel);

    auto *childFilter1 = object->property("anyOfChild1").value<QQmlValueFilter *>();
    QVERIFY(childFilter1);
    auto *childFilter2 = object->property("anyOfChild2").value<QQmlValueFilter *>();
    QVERIFY(childFilter2);
    auto *anyOfFilter = object->property("anyOfFilter").value<QQmlAnyOfFilter *>();
    QVERIFY(anyOfFilter);

    childFilter1->setRoleName("column0");
    childFilter1->setValue(tableModel.data(tableModel.index(0, 0), Qt::UserRole)); // "Data00"
    childFilter2->setRoleName("column0");
    childFilter2->setValue(tableModel.data(tableModel.index(1, 0), Qt::UserRole)); // "Data10"

    auto childFilters = anyOfFilter->filtersListProperty();
    anyOfFilter->filtersListProperty().append(&childFilters, childFilter1);
    anyOfFilter->filtersListProperty().append(&childFilters, childFilter2);
    anyOfFilter->setInverted(true);

    auto sfpmFilters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    sfpmModel->filters().append(&sfpmFilters, anyOfFilter);

    QCOMPARE(sfpmModel->rowCount(), 3);
}

void tst_QQmlSortFilterProxyModel::anyOfFilterEnabled()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCompositeFilters.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);

    CustomTableModel tableModel;
    sfpmModel->setSourceModel(&tableModel);

    auto *childFilter1 = object->property("anyOfChild1").value<QQmlValueFilter *>();
    QVERIFY(childFilter1);
    auto *childFilter2 = object->property("anyOfChild2").value<QQmlValueFilter *>();
    QVERIFY(childFilter2);
    auto *anyOfFilter  = object->property("anyOfFilter").value<QQmlAnyOfFilter *>();
    QVERIFY(anyOfFilter);

    childFilter1->setRoleName("column0");
    childFilter1->setValue(tableModel.data(tableModel.index(0, 0), Qt::UserRole));
    childFilter2->setRoleName("column0");
    childFilter2->setValue(tableModel.data(tableModel.index(1, 0), Qt::UserRole));

    auto childFilters = anyOfFilter->filtersListProperty();
    anyOfFilter->filtersListProperty().append(&childFilters, childFilter1);
    anyOfFilter->filtersListProperty().append(&childFilters, childFilter2);

    auto sfpmFilters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    sfpmModel->filters().append(&sfpmFilters, anyOfFilter);

    QCOMPARE(sfpmModel->rowCount(), 2);

    // Disabling the composite skips the entire group — all rows visible
    anyOfFilter->setEnabled(false);
    QCOMPARE(sfpmModel->rowCount(), CustomTableModel::s_rowCount);

    // Re-enabling restores the filter
    anyOfFilter->setEnabled(true);
    QCOMPARE(sfpmModel->rowCount(), 2);
}

void tst_QQmlSortFilterProxyModel::nestedCompositeFilters()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCompositeFilters.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);

    CustomTableModel tableModel;
    sfpmModel->setSourceModel(&tableModel);

    auto *anyChildFilter1  = object->property("nestedAnyOfChild1").value<QQmlValueFilter *>();
    QVERIFY(anyChildFilter1);
    auto *anyChildFilter2  = object->property("nestedAnyOfChild2").value<QQmlValueFilter *>();
    QVERIFY(anyChildFilter2);
    auto *allChildFilter   = object->property("nestedAllOfChild").value<QQmlValueFilter *>();
    QVERIFY(allChildFilter);
    auto *nestedAnyOfFilter = object->property("nestedAnyOf").value<QQmlAnyOfFilter *>();
    QVERIFY(nestedAnyOfFilter);
    auto *nestedAllOfFilter = object->property("nestedAllOf").value<QQmlAllOfFilter *>();
    QVERIFY(nestedAllOfFilter);

    // AnyOf matches rows 0 and 1
    anyChildFilter1->setRoleName("column0");
    anyChildFilter1->setValue(tableModel.data(tableModel.index(0, 0), Qt::UserRole)); // "Data00"
    anyChildFilter2->setRoleName("column0");
    anyChildFilter2->setValue(tableModel.data(tableModel.index(1, 0), Qt::UserRole)); // "Data10"

    // AllOf's own ValueFilter matches only row 0 (column1 = "Data01")
    allChildFilter->setRoleName("column1");
    allChildFilter->setValue(tableModel.data(tableModel.index(0, 1), Qt::UserRole + 1)); // "Data01"

    auto anyChildFilters = nestedAnyOfFilter->filtersListProperty();
    nestedAnyOfFilter->filtersListProperty().append(&anyChildFilters, anyChildFilter1);
    nestedAnyOfFilter->filtersListProperty().append(&anyChildFilters, anyChildFilter2);

    // AllOf contains: AnyOf (rows 0|1) AND ValueFilter (row 0 only) → row 0
    auto allChildFilters = nestedAllOfFilter->filtersListProperty();
    nestedAllOfFilter->filtersListProperty().append(&allChildFilters, nestedAnyOfFilter);
    nestedAllOfFilter->filtersListProperty().append(&allChildFilters, allChildFilter);

    auto sfpmFilters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    sfpmModel->filters().append(&sfpmFilters, nestedAllOfFilter);

    // AllOf { AnyOf { row0, row1 }, ValueFilter { row0 } } → only row 0
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0, QModelIndex()), Qt::UserRole),
             tableModel.data(tableModel.index(0, 0), Qt::UserRole));
}

void tst_QQmlSortFilterProxyModel::invalidateParentWhenChildFilterEnabledOrDisabled()
{
    // Filter configuration: AllOf { AnyOf { VF1{}, VF2{} } }
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCompositeFilters.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    CustomTableModel tableModel;
    sfpmModel->setSourceModel(&tableModel);

    auto *valueFilter1 = object->property("nestedAnyOfChild1").value<QQmlValueFilter *>();
    QVERIFY(valueFilter1);
    auto *valueFilter2 = object->property("nestedAnyOfChild2").value<QQmlValueFilter *>();
    QVERIFY(valueFilter2);
    auto *innerAnyOfFilter = object->property("nestedAnyOf").value<QQmlAnyOfFilter *>();
    QVERIFY(innerAnyOfFilter);
    auto *outerAllOfFiltler = object->property("nestedAllOf").value<QQmlAllOfFilter *>();
    QVERIFY(outerAllOfFiltler);

    valueFilter1->setRoleName("column0");
    valueFilter1->setValue(tableModel.data(tableModel.index(0, 0), Qt::UserRole));   // "Data00" → row 0
    valueFilter2->setRoleName("column0");
    valueFilter2->setValue(tableModel.data(tableModel.index(1, 0), Qt::UserRole));   // "Data10" → row 1

    auto anyFilters = innerAnyOfFilter->filtersListProperty();
    innerAnyOfFilter->filtersListProperty().append(&anyFilters, valueFilter1);
    innerAnyOfFilter->filtersListProperty().append(&anyFilters, valueFilter2);

    auto allFilters = outerAllOfFiltler->filtersListProperty();
    outerAllOfFiltler->filtersListProperty().append(&allFilters, innerAnyOfFilter);

    auto sfpmFilters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    sfpmModel->filters().append(&sfpmFilters, outerAllOfFiltler);

    QCOMPARE(sfpmModel->rowCount(), 2);

    // Disable one of the value filter and check for the filtered data
    // "Data00" should be filtered out
    valueFilter1->setEnabled(false);
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0, QModelIndex()), Qt::UserRole),
             tableModel.data(tableModel.index(1, 0), Qt::UserRole)); // row 1 ("Data10")

    // Reenable the same value filter and check for the filtered data
    valueFilter1->setEnabled(true);
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0, QModelIndex()), Qt::UserRole),
             tableModel.data(tableModel.index(0, 0), Qt::UserRole)); // row 1 ("Dat00")
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0, QModelIndex()), Qt::UserRole),
             tableModel.data(tableModel.index(1, 0), Qt::UserRole)); // row 2 ("Data10")
}


void tst_QQmlSortFilterProxyModel::invalidateChildWhenParentFilterEnabledOrDisabled()
{
    // Filter configuration: AllOf { AnyOf { VF1{}, VF2{} } }
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCompositeFilters.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    CustomTableModel tableModel;
    sfpmModel->setSourceModel(&tableModel);

    auto *valueFilter1 = object->property("nestedAnyOfChild1").value<QQmlValueFilter *>();
    QVERIFY(valueFilter1);
    auto *valueFilter2 = object->property("nestedAnyOfChild2").value<QQmlValueFilter *>();
    QVERIFY(valueFilter2);
    auto *innerAnyOfFilter = object->property("nestedAnyOf").value<QQmlAnyOfFilter *>();
    QVERIFY(innerAnyOfFilter);
    auto *outerAllOfFiltler = object->property("nestedAllOf").value<QQmlAllOfFilter *>();
    QVERIFY(outerAllOfFiltler);

    valueFilter1->setRoleName("column0");
    valueFilter1->setValue(tableModel.data(tableModel.index(0, 0), Qt::UserRole));   // "Data00" → row 0
    valueFilter2->setRoleName("column0");
    valueFilter2->setValue(tableModel.data(tableModel.index(1, 0), Qt::UserRole));   // "Data10" → row 1

    auto anyFilters = innerAnyOfFilter->filtersListProperty();
    innerAnyOfFilter->filtersListProperty().append(&anyFilters, valueFilter1);
    innerAnyOfFilter->filtersListProperty().append(&anyFilters, valueFilter2);

    auto allFilters = outerAllOfFiltler->filtersListProperty();
    outerAllOfFiltler->filtersListProperty().append(&allFilters, innerAnyOfFilter);

    auto sfpmFilters = sfpmModel->property("filters").value<QQmlListProperty<QQmlFilterBase>>();
    sfpmModel->filters().append(&sfpmFilters, outerAllOfFiltler);
    QCOMPARE(sfpmModel->rowCount(), 2);

    // Disabling the outer filter make the complete subtree to be disabled
    outerAllOfFiltler->setEnabled(false);
    QCOMPARE(sfpmModel->rowCount(), tableModel.rowCount());

    outerAllOfFiltler->setEnabled(true);
    QCOMPARE(sfpmModel->rowCount(), 2);
}

void tst_QQmlSortFilterProxyModel::compositeFiltersInQml()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmCompositeFilters.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *colorListModel = object->property("colorList").value<QQmlListModel *>();
    QVERIFY(colorListModel);
    const int nameRole = colorListModel->roleNames().key("name", -1);
    QVERIFY(nameRole >= 0);

    auto getNames = [&](QQmlSortFilterProxyModel *model) -> QStringList {
        QStringList names;
        for (int i = 0; i < model->rowCount(); ++i)
            names << model->data(model->index(i, 0, QModelIndex()), nameRole).toString();
        return names;
    };

    // AnyOfFilter: color = "red" OR "blue"
    auto *redOrBlueModel = object->property("redOrBlueModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(redOrBlueModel);
    QCOMPARE(getNames(redOrBlueModel), QStringList({"red1", "red2", "blue1", "blue2"}));

    // AllOfFilter: color = "red" AND active = true (1 row)
    auto *activeRedModel = object->property("activeRedModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(activeRedModel);
    QCOMPARE(getNames(activeRedModel), QStringList({"red1"}));

    // AllOf { AnyOf { red, blue }, active = true } (3 rows)
    auto *activeRedOrBlueModel = object->property("activeRedOrBlueModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(activeRedOrBlueModel);
    QCOMPARE(getNames(activeRedOrBlueModel), QStringList({"red1", "blue1"}));

    // AllOf { AnyOf (disabled) { red, blue }, active = true } (3 rows)
    auto *activeDisabledRedOrBlueModel = object->property("activeDisabledRedOrBlueModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(activeDisabledRedOrBlueModel);
    QCOMPARE(getNames(activeDisabledRedOrBlueModel), QStringList({"red1", "blue1", "green1"}));

    // AllOf { AllOf (inverted) { red, active = true }, active = false } (3 rows)
    auto *invertedAllOfRedAndBlueModel = object->property("invertedAllOfRedAndBlueModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(invertedAllOfRedAndBlueModel);
    QCOMPARE(getNames(invertedAllOfRedAndBlueModel), QStringList({"red2", "blue2", "green2"}));

    // AllOf (inverted) { AnyOf (inverted) { red, blue }, active = false } (5 rows)
    auto *invertedAnyOfAllOfRedOrBlueModel = object->property("invertedAnyOfAllOfRedOrBlueModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(invertedAnyOfAllOfRedOrBlueModel);
    QCOMPARE(getNames(invertedAnyOfAllOfRedOrBlueModel), QStringList({"red1", "red2", "blue1", "blue2", "green1"}));

    // AnyOf { AnyOf { }, active = true } (3 rows)
    auto *nestedEmptyAnyOf = object->property("nestedEmptyAnyOf").value<QQmlSortFilterProxyModel *>();
    QVERIFY(nestedEmptyAnyOf);
    QCOMPARE(getNames(nestedEmptyAnyOf), QStringList({"red1", "blue1", "green1"}));
}

void tst_QQmlSortFilterProxyModel::validateRegExpFilterProperties()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("regExpFilter").value<QQmlRegExpFilter *>();
    QVERIFY(filter);

    // Verify defaults
    QVERIFY(filter->regExp().pattern().isEmpty());
    QCOMPARE(sfpmModel->rowCount(), 6);

    QSignalSpy regExpSpy(filter, &QQmlRegExpFilter::regExpChanged);
    QVERIFY(regExpSpy.isValid());

    // Set regular expression via JS expression — emits regExpChanged
    QQmlContext *ctx = QQmlEngine::contextForObject(filter);
    QQmlExpression expr = QQmlExpression(ctx, filter, QStringLiteral("regExp = /test/"));
    expr.evaluate();
    QCOMPARE(regExpSpy.count(), 1);
    QCOMPARE(filter->regExp().pattern(), QStringLiteral("test"));
}

void tst_QQmlSortFilterProxyModel::regExpFilterInverted()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("regExpFilter").value<QQmlRegExpFilter *>();
    QVERIFY(filter);

    const int labelRole = sfpmModel->roleNames().key("label", -1);
    QVERIFY(labelRole != -1);

    QQmlContext *ctx = QQmlEngine::contextForObject(filter);
    QQmlExpression expr = QQmlExpression(ctx, filter, QStringLiteral("regExp = /berry/i"));
    expr.evaluate();
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), labelRole).toString(), QStringLiteral("blueberry"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), labelRole).toString(), QStringLiteral("cranberry"));

    filter->setInverted(true);
    QCOMPARE(sfpmModel->rowCount(), 4);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), labelRole).toString(), QStringLiteral("apple"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), labelRole).toString(), QStringLiteral("Apricot"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), labelRole).toString(), QStringLiteral("banana"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(3, 0), labelRole).toString(), QStringLiteral("Cherry"));

    filter->setInverted(false);
    QCOMPARE(sfpmModel->rowCount(), 2);
}

void tst_QQmlSortFilterProxyModel::regExpFilterEnabled()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("regExpFilter").value<QQmlRegExpFilter *>();
    QVERIFY(filter);

    const int labelRole = sfpmModel->roleNames().key("label", -1);
    QVERIFY(labelRole != -1);

    QQmlContext *ctx = QQmlEngine::contextForObject(filter);
    QQmlExpression expr = QQmlExpression(ctx, filter, QStringLiteral("regExp = /^b/"));
    expr.evaluate();
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), labelRole).toString(), QStringLiteral("banana"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), labelRole).toString(), QStringLiteral("blueberry"));

    filter->setEnabled(false);
    QVERIFY(!filter->enabled());
    QCOMPARE(sfpmModel->rowCount(), 6);

    filter->setEnabled(true);
    QVERIFY(filter->enabled());
    QCOMPARE(sfpmModel->rowCount(), 2);
}

void tst_QQmlSortFilterProxyModel::regExpFilterRegularExpression()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("regExpFilter").value<QQmlRegExpFilter *>();
    QVERIFY(filter);

    const int labelRole = sfpmModel->roleNames().key("label", -1);
    QVERIFY(labelRole != -1);

    QQmlContext *ctx = QQmlEngine::contextForObject(filter);
    QQmlExpression expr1 =QQmlExpression(ctx, filter, QStringLiteral("regExp = /apple|banana/"));
    expr1.evaluate();
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), labelRole).toString(), QStringLiteral("apple"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), labelRole).toString(), QStringLiteral("banana"));

    QQmlExpression expr2 = QQmlExpression(ctx, filter, QStringLiteral("regExp = /^[ab]/i"));
    expr2.evaluate();
    QCOMPARE(sfpmModel->rowCount(), 4);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), labelRole).toString(), QStringLiteral("apple"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), labelRole).toString(), QStringLiteral("Apricot"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), labelRole).toString(), QStringLiteral("banana"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(3, 0), labelRole).toString(), QStringLiteral("blueberry"));

    QQmlExpression expr3 = QQmlExpression(ctx, filter, QStringLiteral("regExp = /^[a-z]+$/"));
    expr3.evaluate();
    QCOMPARE(sfpmModel->rowCount(), 4);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), labelRole).toString(), QStringLiteral("apple"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), labelRole).toString(), QStringLiteral("banana"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), labelRole).toString(), QStringLiteral("blueberry"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(3, 0), labelRole).toString(), QStringLiteral("cranberry"));
}

void tst_QQmlSortFilterProxyModel::regExpFilterEmptyPattern()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("regExpFilter").value<QQmlRegExpFilter *>();
    QVERIFY(filter);

    QVERIFY(filter->regExp().pattern().isEmpty());
    QCOMPARE(sfpmModel->rowCount(), 6);

    QQmlContext *ctx = QQmlEngine::contextForObject(filter);
    QQmlExpression expr1 = QQmlExpression(ctx, filter, QStringLiteral("regExp = /berry/i"));
    expr1.evaluate();
    QCOMPARE(sfpmModel->rowCount(), 2);

    QQmlExpression expr2 = QQmlExpression(ctx, filter, QStringLiteral("regExp = new RegExp()"));
    expr2.evaluate();
    QVERIFY(filter->regExp().pattern().isEmpty());
    QCOMPARE(sfpmModel->rowCount(), 6);

    // JavaScript spells an empty regular expression literal "/(?:)/", since
    // "//" starts a comment. That is an empty pattern too, so the filter has
    // to stay inactive and let every row pass.
    {
        auto *fruitModelEmptyValue = object->property("fruitModelEmptyValue").value<QQmlListModel *>();
        QVERIFY(fruitModelEmptyValue);
        sfpmModel->setSourceModel(fruitModelEmptyValue);

        QQmlExpression expr3 = QQmlExpression(ctx, filter, QStringLiteral("regExp = /(?:)/"));
        expr3.evaluate();
        QCOMPARE(filter->regExp().pattern(), QStringLiteral("(?:)"));
        QCOMPARE(sfpmModel->rowCount(), 6);
        expr1.evaluate();
        QCOMPARE(sfpmModel->rowCount(), 1);
        QQmlExpression expr4 = QQmlExpression(ctx, filter, QStringLiteral("regExp = new RegExp(\"\")"));
        expr4.evaluate();
        QCOMPARE(filter->regExp().pattern(), QStringLiteral(""));
        QCOMPARE(sfpmModel->rowCount(), 6);
    }

    filter->setRegExp(QRegularExpression());
    QVERIFY(filter->regExp().pattern().isEmpty());
    QCOMPARE(sfpmModel->rowCount(), 6);
}

void tst_QQmlSortFilterProxyModel::regExpFilterEmptyPatternInQml()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *sourceModel = object->property("fruitModelEmptyValue").value<QQmlListModel *>();
    QVERIFY(sourceModel);

    QCOMPARE(sfpmModel->rowCount(), sourceModel->count());
}

void tst_QQmlSortFilterProxyModel::regExpFilterInvalidPattern()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("regExpFilter").value<QQmlRegExpFilter *>();
    QVERIFY(filter);

    QQmlContext *ctx = QQmlEngine::contextForObject(filter);
    QQmlExpression expr1 = QQmlExpression(ctx, filter, QStringLiteral("regExp = /apple/"));
    expr1.evaluate();
    QVERIFY(filter->regExp().isValid());
    QCOMPARE(sfpmModel->rowCount(), 1);

    filter->setRegExp(QRegularExpression(QStringLiteral("[invalid")));
    QVERIFY(!filter->regExp().isValid());
    QCOMPARE(sfpmModel->rowCount(), 0);

    QQmlExpression expr2 = QQmlExpression(ctx, filter, QStringLiteral("regExp = /apple/"));
    expr2.evaluate();
    QVERIFY(filter->regExp().isValid());
    QCOMPARE(sfpmModel->rowCount(), 1);
}

void tst_QQmlSortFilterProxyModel::regExpFilterUnicode()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *exactModel = object->property("unicodeExactModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(exactModel);
    const int labelRole = exactModel->roleNames().key("label", -1);
    QVERIFY(labelRole != -1);

    QCOMPARE(exactModel->rowCount(), 1);
    QCOMPARE(exactModel->data(exactModel->index(0, 0), labelRole).toString(),
             QString::fromUtf8(u8"blåbær"));

    auto *endsWithModel = object->property("unicodeEndsWithModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(endsWithModel);
    QCOMPARE(endsWithModel->rowCount(), 3);
    QCOMPARE(endsWithModel->data(endsWithModel->index(0, 0), labelRole).toString(),
             QString::fromUtf8(u8"blåbær"));
    QCOMPARE(endsWithModel->data(endsWithModel->index(1, 0), labelRole).toString(),
             QString::fromUtf8(u8"Bringebær"));
    QCOMPARE(endsWithModel->data(endsWithModel->index(2, 0), labelRole).toString(),
             QString::fromUtf8(u8"jordbær"));

    auto *containsModel = object->property("unicodeContainsModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(containsModel);
    QCOMPARE(containsModel->rowCount(), 1);
    QCOMPARE(containsModel->data(containsModel->index(0, 0), labelRole).toString(),
             QString::fromUtf8(u8"blåbær"));

    auto *sfpmModel = object->property("sfpmUnicodeProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("regExpFilter").value<QQmlRegExpFilter *>();
    QVERIFY(filter);

    QQmlContext *ctx = QQmlEngine::contextForObject(filter);
    QQmlExpression expr = QQmlExpression(ctx, filter, QStringLiteral("regExp = /^[A-Z]/"));
    expr.evaluate();
    QCOMPARE(sfpmModel->rowCount(), 3);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), labelRole).toString(), QStringLiteral("Apricot"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), labelRole).toString(),
             QString::fromUtf8(u8"Bringebær"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), labelRole).toString(), QStringLiteral("Cherry"));
}

void tst_QQmlSortFilterProxyModel::regExpFilterQmlPatterns()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRegExpFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *berryModel = object->property("berryModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(berryModel);
    const int labelRole = berryModel->roleNames().key("label", -1);
    QVERIFY(labelRole != -1);

    QCOMPARE(berryModel->rowCount(), 2);
    QCOMPARE(berryModel->data(berryModel->index(0, 0), labelRole).toString(), QStringLiteral("blueberry"));
    QCOMPARE(berryModel->data(berryModel->index(1, 0), labelRole).toString(), QStringLiteral("cranberry"));

    auto *startsWithBModel = object->property("startsWithBModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(startsWithBModel);
    QCOMPARE(startsWithBModel->rowCount(), 2);
    QCOMPARE(startsWithBModel->data(startsWithBModel->index(0, 0), labelRole).toString(),
             QStringLiteral("banana"));
    QCOMPARE(startsWithBModel->data(startsWithBModel->index(1, 0), labelRole).toString(),
             QStringLiteral("blueberry"));

    auto *regExpWithOrModel = object->property("regExpWithOrModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(regExpWithOrModel);
    QCOMPARE(regExpWithOrModel->rowCount(), 2);
    QCOMPARE(regExpWithOrModel->data(regExpWithOrModel->index(0, 0), labelRole).toString(),
             QStringLiteral("apple"));
    QCOMPARE(regExpWithOrModel->data(regExpWithOrModel->index(1, 0), labelRole).toString(),
             QStringLiteral("banana"));
}

void tst_QQmlSortFilterProxyModel::validateRangeFilterProperties()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("rangeFilter").value<QQmlRangeFilter *>();
    QVERIFY(filter);

    // Defaults
    QVERIFY(!filter->minimum().isValid());
    QVERIFY(!filter->maximum().isValid());
    QCOMPARE(sfpmModel->rowCount(), 5);

    QSignalSpy minSpy(filter, &QQmlRangeFilter::minimumChanged);
    QSignalSpy maxSpy(filter, &QQmlRangeFilter::maximumChanged);
    QVERIFY(minSpy.isValid());
    QVERIFY(maxSpy.isValid());

    filter->setMinimum(QVariant(20));
    QCOMPARE(minSpy.count(), 1);
    QCOMPARE(filter->minimum().toInt(), 20);

    filter->setMaximum(QVariant(40));
    QCOMPARE(maxSpy.count(), 1);
    QCOMPARE(filter->maximum().toInt(), 40);

    // Make maximum exclusive: emits maximumChanged
    filter->setMaximum(QQmlRangeFilter::exclusive(QVariant(40)));
    QCOMPARE(maxSpy.count(), 2);

    // Check enabled property: [20, 40] inclusive: (20, 30, 40)
    filter->setMaximum(QVariant(40));
    QCOMPARE(sfpmModel->rowCount(), 3);
    filter->setEnabled(false);
    QCOMPARE(sfpmModel->rowCount(), 5);
    filter->setEnabled(true);
    QCOMPARE(sfpmModel->rowCount(), 3);

    // Check inverted property
    filter->setInverted(true);
    QCOMPARE(sfpmModel->rowCount(), 2);
    const int priceRole = sfpmModel->roleNames().key("price", -1);
    QVERIFY(priceRole != -1);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 10);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 50);
}

void tst_QQmlSortFilterProxyModel::rangeFilterMinimumOnly()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("rangeFilter").value<QQmlRangeFilter *>();
    QVERIFY(filter);

    const int priceRole = sfpmModel->roleNames().key("price", -1);
    QVERIFY(priceRole != -1);

    // min=30 inclusive (30, 40, 50)
    filter->setMinimum(QVariant(30));
    QCOMPARE(sfpmModel->rowCount(), 3);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 30);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 40);
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), priceRole).toInt(), 50);

    // min=30 exclusive (40, 50)
    filter->setMinimum(QQmlRangeFilter::exclusive(QVariant(30)));
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 40);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 50);

    // Reset minimum — all rows pass
    filter->resetMinimum();
    QCOMPARE(sfpmModel->rowCount(), 5);
}

void tst_QQmlSortFilterProxyModel::rangeFilterMaximumOnly()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("rangeFilter").value<QQmlRangeFilter *>();
    QVERIFY(filter);

    const int priceRole = sfpmModel->roleNames().key("price", -1);
    QVERIFY(priceRole != -1);

    // max=30 inclusive (10, 20, 30)
    filter->setMaximum(QVariant(30));
    QCOMPARE(sfpmModel->rowCount(), 3);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 10);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 20);
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), priceRole).toInt(), 30);

    // max=30 exclusive (10, 20)
    filter->setMaximum(QQmlRangeFilter::exclusive(QVariant(30)));
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 10);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 20);

    // Reset maximum — all rows pass
    filter->resetMaximum();
    QCOMPARE(sfpmModel->rowCount(), 5);
}

void tst_QQmlSortFilterProxyModel::rangeFilterBothBounds()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("rangeFilter").value<QQmlRangeFilter *>();
    QVERIFY(filter);

    const int priceRole = sfpmModel->roleNames().key("price", -1);
    QVERIFY(priceRole != -1);

    // Both inclusive by default (20, 30, 40)
    filter->setMinimum(QVariant(20));
    filter->setMaximum(QVariant(40));
    QCOMPARE(sfpmModel->rowCount(), 3);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 20);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 30);
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), priceRole).toInt(), 40);

    // Narrow maximum to 30 (20, 30)
    filter->setMaximum(QVariant(30));
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 20);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 30);

    // Reset maximum — rows from minimum upward (20, 30, 40, 50)
    filter->resetMaximum();
    QCOMPARE(sfpmModel->rowCount(), 4);
}

void tst_QQmlSortFilterProxyModel::rangeFilterExclusiveBounds()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("rangeFilter").value<QQmlRangeFilter *>();
    QVERIFY(filter);

    const int priceRole = sfpmModel->roleNames().key("price", -1);
    QVERIFY(priceRole != -1);

    filter->setMinimum(QVariant(20));
    filter->setMaximum(QVariant(40));

    // Both inclusive (20, 30, 40)
    QCOMPARE(sfpmModel->rowCount(), 3);

    // Minimum exclusive (30, 40)
    filter->setMinimum(QQmlRangeFilter::exclusive(QVariant(20)));
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 30);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 40);

    // Maximum exclusive too (30 only)
    filter->setMaximum(QQmlRangeFilter::exclusive(QVariant(40)));
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 30);

    // Restore minimum inclusive (20, 30)
    filter->setMinimum(QVariant(20));
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), priceRole).toInt(), 20);
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), priceRole).toInt(), 30);
}

void tst_QQmlSortFilterProxyModel::rangeFilterDate()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("rangeFilter").value<QQmlRangeFilter *>();
    QVERIFY(filter);

    // QML ListModel has no native date type — use QStandardItemModel
    // so that roles carry actual QDate values for type-aware comparison.
    QStandardItemModel dateModel(5, 1);
    const QList<QDate> dates = {
        QDate(2024,  1, 15),   // January
        QDate(2024,  3, 20),   // March
        QDate(2024,  6,  1),   // June
        QDate(2024,  9, 10),   // September
        QDate(2024, 12, 25)    // December
    };
    for (int i = 0; i < dates.size(); ++i)
        dateModel.setData(dateModel.index(i, 0), dates[i], Qt::DisplayRole);

    sfpmModel->setSourceModel(&dateModel);
    filter->setRoleName(QString::fromLatin1("display"));
    QCOMPARE(sfpmModel->rowCount(), 5); // no bounds — all rows pass

    // Minimum >= 2024-03-01 (March, June, September, December)
    filter->setMinimum(QVariant(QDate(2024, 3, 1)));
    QCOMPARE(sfpmModel->rowCount(), 4);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), Qt::DisplayRole).toDate(), QDate(2024,  3, 20));
    QCOMPARE(sfpmModel->data(sfpmModel->index(3, 0), Qt::DisplayRole).toDate(), QDate(2024, 12, 25));

    // Add maximum: [2024-03-01, 2024-09-30] (March, June, September)
    filter->setMaximum(QVariant(QDate(2024, 9, 30)));
    QCOMPARE(sfpmModel->rowCount(), 3);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), Qt::DisplayRole).toDate(), QDate(2024, 3, 20));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), Qt::DisplayRole).toDate(), QDate(2024, 6,  1));
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), Qt::DisplayRole).toDate(), QDate(2024, 9, 10));

    // Exclusive minimum [2024-03-20, 2024-09-30] (June, September)
    filter->setMinimum(QQmlRangeFilter::exclusive(QVariant(QDate(2024, 3, 20))));
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), Qt::DisplayRole).toDate(), QDate(2024, 6,  1));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), Qt::DisplayRole).toDate(), QDate(2024, 9, 10));

    // Exclusive maximum (2024-03-20, 2024-09-10) (June)
    filter->setMaximum(QQmlRangeFilter::exclusive(QVariant(QDate(2024, 9, 10))));
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), Qt::DisplayRole).toDate(), QDate(2024, 6, 1));
}

void tst_QQmlSortFilterProxyModel::rangeFilterDateTime()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("rangeFilter").value<QQmlRangeFilter *>();
    QVERIFY(filter);

    QStandardItemModel dateTimeModel(5, 1);
    const QDate day(2024, 6, 1);
    const QList<QDateTime> dateTimes = {
        QDateTime(day, QTime( 8,  0)),
        QDateTime(day, QTime(10, 30)),
        QDateTime(day, QTime(12,  0)),
        QDateTime(day, QTime(14, 30)),
        QDateTime(day, QTime(16,  0))
    };
    for (int i = 0; i < dateTimes.size(); ++i)
        dateTimeModel.setData(dateTimeModel.index(i, 0), dateTimes[i], Qt::DisplayRole);

    sfpmModel->setSourceModel(&dateTimeModel);
    filter->setRoleName(QString::fromLatin1("display"));
    QCOMPARE(sfpmModel->rowCount(), 5);

    // Minimum >= 10:00 (10:30, 12:00, 14:30, 16:00)
    filter->setMinimum(QVariant(QDateTime(day, QTime(10, 0))));
    QCOMPARE(sfpmModel->rowCount(), 4);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), Qt::DisplayRole).toDateTime(),
             QDateTime(day, QTime(10, 30)));

    // Add maximum: [10:00, 14:00] (10:30, 12:00)
    filter->setMaximum(QVariant(QDateTime(day, QTime(14, 0))));
    QCOMPARE(sfpmModel->rowCount(), 2);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), Qt::DisplayRole).toDateTime(),
             QDateTime(day, QTime(10, 30)));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), Qt::DisplayRole).toDateTime(),
             QDateTime(day, QTime(12,  0)));

    // Exact boundary inclusive: min == max == 12:00 (12:00)
    filter->setMinimum(QVariant(QDateTime(day, QTime(12, 0))));
    filter->setMaximum(QVariant(QDateTime(day, QTime(12, 0))));
    QCOMPARE(sfpmModel->rowCount(), 1);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), Qt::DisplayRole).toDateTime(),
             QDateTime(day, QTime(12, 0)));

    // Exact boundary exclusive minimum: [12:00, 12:00]
    filter->setMinimum(QQmlRangeFilter::exclusive(QVariant(QDateTime(day, QTime(12, 0)))));
    QCOMPARE(sfpmModel->rowCount(), 0);
}

void tst_QQmlSortFilterProxyModel::rangeFilterString()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    auto *filter = object->property("rangeFilter").value<QQmlRangeFilter *>();
    QVERIFY(filter);

    const int nameRole = sfpmModel->roleNames().key("name", -1);
    QVERIFY(nameRole != -1);

    filter->setRoleName(QString::fromLatin1("name"));

    // ["L", "T"] inclusive (Luxury, Premium, Standard)
    filter->setMinimum(QString::fromLatin1("L"));
    filter->setMaximum(QString::fromLatin1("T"));
    QCOMPARE(sfpmModel->rowCount(), 3);
    QCOMPARE(sfpmModel->data(sfpmModel->index(0, 0), nameRole).toString(),
             QString::fromLatin1("Standard"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(1, 0), nameRole).toString(),
             QString::fromLatin1("Premium"));
    QCOMPARE(sfpmModel->data(sfpmModel->index(2, 0), nameRole).toString(),
             QString::fromLatin1("Luxury"));
}

void tst_QQmlSortFilterProxyModel::rangeFilterQmlBounds()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, testFileUrl("sfpmRangeFilter.qml"));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    auto *minimumInclusiveModel = object->property("minimumInclusiveModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(minimumInclusiveModel);
    const int priceRole = minimumInclusiveModel->roleNames().key("price", -1);
    QVERIFY(priceRole != -1);

    // minimum=20 inclusive (20, 30, 40, 50)
    QCOMPARE(minimumInclusiveModel->rowCount(), 4);
    QCOMPARE(minimumInclusiveModel->data(minimumInclusiveModel->index(0, 0), priceRole).toInt(), 20);
    QCOMPARE(minimumInclusiveModel->data(minimumInclusiveModel->index(3, 0), priceRole).toInt(), 50);

    // maximum=30 inclusive (10, 20, 30)
    auto *maximumInclusiveModel = object->property("maximumInclusiveModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(maximumInclusiveModel);
    QCOMPARE(maximumInclusiveModel->rowCount(), 3);
    QCOMPARE(maximumInclusiveModel->data(maximumInclusiveModel->index(0, 0), priceRole).toInt(), 10);
    QCOMPARE(maximumInclusiveModel->data(maximumInclusiveModel->index(2, 0), priceRole).toInt(), 30);

    // minimum=20, maximum=40, both inclusive (20, 30, 40)
    auto *bothInclusiveModel = object->property("bothInclusiveModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(bothInclusiveModel);
    QCOMPARE(bothInclusiveModel->rowCount(), 3);
    QCOMPARE(bothInclusiveModel->data(bothInclusiveModel->index(0, 0), priceRole).toInt(), 20);
    QCOMPARE(bothInclusiveModel->data(bothInclusiveModel->index(1, 0), priceRole).toInt(), 30);
    QCOMPARE(bothInclusiveModel->data(bothInclusiveModel->index(2, 0), priceRole).toInt(), 40);

    // minimum=exclusive(20), maximum=40 (30, 40)
    auto *exclusiveMinimumModel = object->property("exclusiveMinimumModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(exclusiveMinimumModel);
    QCOMPARE(exclusiveMinimumModel->rowCount(), 2);
    QCOMPARE(exclusiveMinimumModel->data(exclusiveMinimumModel->index(0, 0), priceRole).toInt(), 30);
    QCOMPARE(exclusiveMinimumModel->data(exclusiveMinimumModel->index(1, 0), priceRole).toInt(), 40);

    // minimum=20, maximum=exclusive(40) (20, 30)
    auto *exclusiveMaximumModel = object->property("exclusiveMaximumModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(exclusiveMaximumModel);
    QCOMPARE(exclusiveMaximumModel->rowCount(), 2);
    QCOMPARE(exclusiveMaximumModel->data(exclusiveMaximumModel->index(0, 0), priceRole).toInt(), 20);
    QCOMPARE(exclusiveMaximumModel->data(exclusiveMaximumModel->index(1, 0), priceRole).toInt(), 30);

    // minimum=exclusive(20), maximum=exclusive(40) — only 30
    auto *bothExclusiveModel = object->property("bothExclusiveModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(bothExclusiveModel);
    QCOMPARE(bothExclusiveModel->rowCount(), 1);
    QCOMPARE(bothExclusiveModel->data(bothExclusiveModel->index(0, 0), priceRole).toInt(), 30);
}

void tst_QQmlSortFilterProxyModel::crashUntypedCompare_data()
{
    QTest::addColumn<QString>("qmlFile");
    QTest::addColumn<QString>("errorMessage");
    QTest::newRow("qtbug-149043_valid") << "qtbug-149043_valid.qml" << QString();
    QTest::newRow("qtbug-149043_reject1") << "qtbug-149043_rejectNonTypeReturn.qml"
                                          << QStringLiteral("must return int data type");
    QTest::newRow("qtbug-149043_reject2") << "qtbug-149043_rejectNonTypeParameter.qml"
                                          << QStringLiteral("parameters must be type annotated");
    QTest::newRow("deeplyNestedModel") << "recursiveJSData.qml"
                                       << QStringLiteral("Maximum call stack size exceeded.");
}

void tst_QQmlSortFilterProxyModel::crashUntypedCompare()
{
    QFETCH(QString, qmlFile);
    QFETCH(QString, errorMessage);
    QQmlEngine engine;
    QList<QQmlError> warnings;
    QObject::connect(&engine, &QQmlEngine::warnings, this, [&warnings](auto w) { warnings = w; });

    QQmlComponent component(&engine, testFileUrl(qmlFile));
    QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
    QScopedPointer<QObject> object(component.create());
    QVERIFY(!object.isNull());

    if (!errorMessage.isEmpty()) {
        QVERIFY(warnings.first().description().contains(errorMessage));
    }
}


void tst_QQmlSortFilterProxyModel::functionSorterCrashWhenOutlivesEngine()
{
    const QStringList initial = {"cherry", "apple", "banana"};
    QStandardItemModel standardModel;
    for (const auto &data : initial)
        standardModel.appendRow(new QStandardItem(data));

    std::unique_ptr<QQmlEngine> engine(new QQmlEngine);
    std::unique_ptr<QObject> object;
    {
        QQmlComponent component(engine.get(), testFileUrl("sfpmSuperClassFilterSorter.qml"));
        QVERIFY2(component.errorString().isEmpty(), component.errorString().toUtf8());
        object.reset(component.create());
        QVERIFY(object);
    }

    auto *sfpmModel = object->property("sfpmProxyModel").value<QQmlSortFilterProxyModel *>();
    QVERIFY(sfpmModel);
    sfpmModel->setSourceModel(&standardModel);

    auto *sorter = object->property("derivedSorter").value<QQmlSorterBase *>();
    QVERIFY(sorter);

    auto sorters = sfpmModel->property("sorters").value<QQmlListProperty<QQmlSorterBase>>();
    sorters.append(&sorters, sorter);
    QCOMPARE(sorters.count(&sorters), 1);

    const QStringList expected = {"apple", "banana", "cherry"};
    const auto sortedData = [sfpmModel] {
        QStringList actual;
        for (int row = 0; row < sfpmModel->rowCount(); ++row) {
            actual += sfpmModel->data(sfpmModel->index(row, 0, QModelIndex()),
                                      Qt::DisplayRole).toString();
        }
        return actual;
    };

    QCOMPARE(sortedData(), expected);

    QPointer<QObject> lhsObj =
            sorter->findChild<QObject *>(QStringLiteral("lhsData"), Qt::FindDirectChildrenOnly);
    QPointer<QObject> rhsObj =
            sorter->findChild<QObject *>(QStringLiteral("rhsData"), Qt::FindDirectChildrenOnly);

    QVERIFY2(!lhsObj.isNull(), "the compare() parameter objects not parented to the sorter");
    QVERIFY2(!rhsObj.isNull(), "the compare() parameter objects not parented to the sorter");

    gc(*engine);
    QVERIFY2(!lhsObj.isNull(), "the engine destroys parameter object owned by the sorter");
    QVERIFY2(!rhsObj.isNull(), "the engine destroys parameter object owned by the sorter");

    QCOMPARE(QQmlEngine::objectOwnership(lhsObj), QQmlEngine::CppOwnership);
    QCOMPARE(QQmlEngine::objectOwnership(rhsObj), QQmlEngine::CppOwnership);

    sfpmModel->invalidateSorter();
    QCOMPARE(sortedData(), expected);

    // Since the parameter objects owned by the sorter, those shouldnt be destroyed by the engine
    engine.reset();
    QVERIFY2(!lhsObj.isNull(), "the engine destroys parameter object owned by sorter");
    QVERIFY2(!rhsObj.isNull(), "the engine destroys parameter object owned by sorter");

    // Destroy the sorter instance and check whether the parameter objects been destroyed
    object.reset();
    QVERIFY(lhsObj.isNull());
    QVERIFY(rhsObj.isNull());
}

QTEST_MAIN(tst_QQmlSortFilterProxyModel)

#include "tst_qqmlsortfilterproxymodel.moc"
