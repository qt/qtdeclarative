pragma Strict
import QtQml

QtObject {
    id: root
    property SignalOrder source: SignalOrder {}

    function poke(): void {
        root.source.lost()
        root.source.found(10)
        root.source.bump()
        root.source.countChanged()
        root.source.aliasedChanged()
        root.source.receivedChanged()
    }
}
