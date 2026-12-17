pragma Strict
import QtQml

QtObject {
    id: root
    property AliasOrder source: AliasOrder {}
    property string read

    function poke(): void {
        root.source.first = "a"
        root.source.outside = "b"
        root.source.plain = 1
        root.read = root.source.third + root.source.second + root.source.outside
        root.source.firstChanged()
        root.source.outsideChanged()
    }
}
