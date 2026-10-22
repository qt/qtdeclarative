import QtQuick

ListView {
    id: view
    property int inset: 0
    property int rangeBegin: 0
    property int headerMode: -1
    property bool hasFooter: false
    // 0: all items have the same size, 1: sizes relative to the view, 2: fixed sizes
    property int sizeMode: 0
    readonly property var factors: [1, 0.5, 0.75]
    readonly property var fixedSizes: [120, 260, 180]
    readonly property real viewSize: orientation === ListView.Horizontal ? width : height

    anchors.fill: parent
    preferredHighlightBegin: rangeBegin
    preferredHighlightEnd: rangeBegin + viewSize - inset
    highlightMoveDuration: 0
    model: 30
    header: headerMode >= 0 ? decoration : null
    headerPositioning: headerMode >= 0 ? headerMode : ListView.InlineHeader
    footer: hasFooter ? decoration : null

    Component {
        id: decoration
        Rectangle {
            width: view.orientation === ListView.Horizontal ? 50 : view.width
            height: view.orientation === ListView.Vertical ? 50 : view.height
            color: "gray"
        }
    }

    delegate: Rectangle {
        required property int index
        readonly property real flowSize: view.sizeMode === 2 ? view.fixedSizes[index % 3]
                : (view.viewSize - view.inset) * (view.sizeMode === 1 ? view.factors[index % 3] : 1)
        width: view.orientation === ListView.Horizontal ? flowSize : view.width
        height: view.orientation === ListView.Vertical ? flowSize : view.height
        color: Qt.rgba(index / 30, 0.3, 0.5, 1)
    }
}
