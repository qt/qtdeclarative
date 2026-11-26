import QtQml

QtObject {
    function addedLater(): var {
        let o = {};
        o.name = "x";
        return o;
    }

    function overwritten(): var {
        let o = { name: "old" };
        o.name = "x";
        return o;
    }
}
