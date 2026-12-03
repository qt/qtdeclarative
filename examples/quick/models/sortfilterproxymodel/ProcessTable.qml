// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQml.Models

ColumnLayout {
    id: root

    required property ProcessModel sourceModel

    readonly property list<string> columnRoles: ["pid", "name", "uid", "state", "cpuUsage", "memory"]
    readonly property int nameColumn: root.columnRoles.indexOf("name")
    property int sortColumn: 4
    property int sortOrder: Qt.DescendingOrder

    readonly property int cellWidth: 140
    readonly property int cellHeight: 30

    //! [sort by]
    function sortBy(column: int) {
        if (column === root.sortColumn) {
            root.sortOrder = root.sortOrder === Qt.AscendingOrder
                    ? Qt.DescendingOrder : Qt.AscendingOrder
        } else {
            root.sortColumn = column
            root.sortOrder = Qt.AscendingOrder
        }
        columnSorter.sortOrder = root.sortOrder
        nameSorter.sortOrder = column === root.nameColumn ? root.sortOrder : Qt.AscendingOrder
    }
    //! [sort by]

    SortFilterProxyModel {
        id: processProxyModel
        sourceModel: root.sourceModel

        filters: [
            //! [regexp filter]
            RegExpFilter {
                roleName: "name"
                regExp: new RegExp(searchField.text.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"), "i")
            },
            //! [regexp filter]
            //! [value filter]
            ValueFilter {
                enabled: stateBox.currentIndex > 0
                roleName: "state"
                value: stateBox.currentText
            },
            //! [value filter]
            //! [range filter]
            RangeFilter {
                roleName: "cpuUsage"
                minimum: cpuRange.first.value
                maximum: cpuRange.second.value
            },
            //! [range filter]
            //! [allof filter]
            AllOfFilter {
                enabled: matchAll.checked
                ValueFilter {
                    enabled: runningFilterToggle.checked
                    roleName: "state"
                    value: "Running"
                }
                RangeFilter {
                    enabled: cpuFilterToggle.checked
                    roleName: "cpuUsage"
                    minimum: exclusive(50)
                }
                RangeFilter {
                    enabled: memoryFilterToggle.checked
                    roleName: "memory"
                    minimum: exclusive(500)
                }
            },
            //! [allof filter]
            //! [anyof filter]
            AnyOfFilter {
                enabled: matchAny.checked
                ValueFilter {
                    enabled: runningFilterToggle.checked
                    roleName: "state"
                    value: "Running"
                }
                RangeFilter {
                    enabled: cpuFilterToggle.checked
                    roleName: "cpuUsage"
                    minimum: exclusive(50)
                }
                RangeFilter {
                    enabled: memoryFilterToggle.checked
                    roleName: "memory"
                    minimum: exclusive(500)
                }
            }
            //! [anyof filter]
        ]

        //! [sorters]
        sorters: [
            RoleSorter {
                id: columnSorter
                enabled: root.sortColumn !== root.nameColumn
                roleName: root.columnRoles[root.sortColumn]
                sortOrder: Qt.DescendingOrder
                priority: 0
            },
            StringSorter {
                id: nameSorter
                roleName: "name"
                caseSensitivity: Qt.CaseInsensitive
                priority: 1
            }
        ]
        //! [sorters]
    }

    RowLayout {
        Layout.fillWidth: true

        SearchField {
            id: searchField
            placeholderText: qsTr("Search process name")
            Layout.fillWidth: true
        }
        ComboBox {
            id: stateBox
            implicitContentWidthPolicy: ComboBox.WidestText
            model: [qsTr("All states"), "Running", "Sleeping", "Stopped"]
        }
    }

    RowLayout {
        Layout.fillWidth: true

        Label {
            text: qsTr("CPU %1-%2 %").arg(Math.round(cpuRange.first.value))
                                     .arg(Math.round(cpuRange.second.value))
        }
        RangeSlider {
            id: cpuRange
            from: 0
            to: 100
            first.value: 0
            second.value: 100
            Layout.fillWidth: true
        }
    }

    GroupBox {
        title: qsTr("Conditions")
        Layout.fillWidth: true

        ColumnLayout {
            RowLayout {
                CheckBox {
                    id: runningFilterToggle
                    text: qsTr("Running")
                }
                CheckBox {
                    id: cpuFilterToggle
                    text: qsTr("Busy (CPU > 50 %)")
                }
                CheckBox {
                    id: memoryFilterToggle
                    text: qsTr("High memory (> 500 MB)")
                }
            }
            RowLayout {
                RadioButton {
                    id: matchAll
                    checked: true
                    text: qsTr("Match all conditions")
                }
                RadioButton {
                    id: matchAny
                    text: qsTr("Match any condition")
                }
            }
        }
    }

    Label {
        text: qsTr("%1 of %2 processes shown")
                .arg(tableView.rows)
                .arg(root.sourceModel ? root.sourceModel.count : 0)
    }

    HorizontalHeaderView {
        id: header
        syncView: tableView
        clip: true
        Layout.fillWidth: true

        delegate: HorizontalHeaderViewDelegate {
            id: headerDelegate

            required property int column

            implicitWidth: root.cellWidth
            implicitHeight: root.cellHeight

            background: Rectangle {
                color: Color.tint(headerDelegate.palette.button,
                               Color.transparent(headerDelegate.palette.windowText, 0.15))
                border.color: headerDelegate.palette.mid

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 2
                    color: headerDelegate.palette.highlight
                }
            }

            contentItem: Label {
                horizontalAlignment: Text.AlignLeft
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                text: headerDelegate.model[headerDelegate.headerView.textRole]
                      + (headerDelegate.column !== root.sortColumn ? ""
                         : root.sortOrder === Qt.AscendingOrder ? " \u25B2" : " \u25BC")
            }

            TapHandler {
                onTapped: root.sortBy(headerDelegate.column)
            }
        }
    }

    TableView {
        id: tableView
        clip: true
        implicitWidth: root.columnRoles.length * root.cellWidth
        implicitHeight: (root.sourceModel ? root.sourceModel.count : 0) * root.cellHeight
        Layout.fillWidth: true
        Layout.fillHeight: true
        model: processProxyModel
        editTriggers: TableView.NoEditTriggers

        delegate: TableViewDelegate {
            implicitWidth: root.cellWidth
            implicitHeight: root.cellHeight
            leftPadding: 8
            rightPadding: 8
        }
    }
}
