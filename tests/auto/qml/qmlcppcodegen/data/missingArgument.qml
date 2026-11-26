import QtQml

QtObject {
    function callee(value: var): bool {
        return true
    }

    function callee2(a: int, b: string, c: var): string {
        return a + b + c
    }

    function callee3(a: var): real {
        return a
    }

    // Invoke through Function.prototype.call() to force the dynamic call path.
    property bool direct: callee()
    property bool viaCall: callee.call(this)
    property string several: callee2.call(this)
    property real number: callee3.call(this)
}
