WorkerScript.onMessage = function(msg) {
    // Look up the same undefined name several times. The lookup has to stay usable after
    // failing to find the name.
    var caught = 0;
    for (var i = 0; i < 3; ++i) {
        try {
            notDefinedAnywhere;
        } catch (e) {
            if (e instanceof ReferenceError)
                ++caught;
        }
    }
    WorkerScript.sendMessage(caught);
}
