import QtQml

QtObject {
    property rect r: Qt.rect(1, 2, 3, 4)

    function bump(): int { return 1 }

    function f(): int {
        const copy = r;
        bump();
        return copy.width;
    }
}
