import QtQml

QtObject {
    function f(a: int, b = a): int { return a + b }
    objectName: "" + f(1) + f(2, 5)
}
