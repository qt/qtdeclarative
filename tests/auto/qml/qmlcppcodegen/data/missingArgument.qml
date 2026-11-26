import QtQml

QtObject {
    function callee(value: var): bool {
        return true
    }

    function callee2(a: int, c: var): string {
        return "" + a + c
    }

    // Invoke through Function.prototype.call() to force the dynamic call path.
    property bool direct: callee()
    property bool viaCall: callee.call(this)
    property string several: callee2.call(this)
}
