// Lancelot test: Material Ripple animations must reach their final values.
//
// Each probe is a yellow box with an opaque blue Ripple, so every colour channel
// changes. Once its animation has finished, the pixel two pixels in from the
// top-left corner must be exactly blue (fade-in, wave) or exactly yellow again
// (fade-out). The wave grows from the centre and only reaches the corners at
// its final size, so a wave that stops a frame short leaves that pixel yellow.
// The pixel is just clear of the antialiased edge of the final wave.
//
// The scene keeps polling those pixels, and each probe's swatch is green while
// its pixel has exactly the final colour and red otherwise, so a small residue
// that the image comparison's fuzz might tolerate is an obvious mismatch. The
// grabber only grabs once the scene has settled.

import QtQuick
import QtQuick.Controls.Material.impl as MaterialImpl

Item {
    id: root
    width: 340
    height: 140

    readonly property color boxColor: "yellow"
    readonly property color rippleColor: "blue"

    component Probe: Column {
        id: probe
        property bool active: false
        property bool pressed: false
        property color expectedColor
        property bool passed: false
        spacing: 4

        Rectangle {
            width: 100
            height: 80
            color: root.boxColor
            MaterialImpl.Ripple {
                anchors.fill: parent
                clip: true
                color: root.rippleColor
                active: probe.active
                pressed: probe.pressed
            }
        }
        Rectangle {
            width: 100
            height: 40
            color: probe.passed ? "lime" : "red"
        }
    }

    Row {
        id: probes
        x: 10
        y: 10
        spacing: 10

        Probe { id: fadeIn; active: true; expectedColor: root.rippleColor }
        Probe { id: fadeOut; active: true; expectedColor: root.boxColor }
        Probe { id: wave; pressed: true; expectedColor: root.rippleColor }
    }

    // Keep grabbing the probes and checking their pixels, every frame.
    // Canvas cannot load a grab's "itemgrabber:" url, but it can draw an Image.
    FrameAnimation {
        id: poll
        property bool busy: false
        running: true
        onTriggered: {
            if (!busy)
                busy = probes.grabToImage(result => grabbed.source = result.url)
        }
    }

    Image {
        id: grabbed
        visible: false
        cache: false
        onStatusChanged: if (status === Image.Ready) reader.check()
    }

    Canvas {
        id: reader
        x: root.width  // outside the grabbed area; must stay visible to paint
        width: probes.width
        height: probes.height

        function check() {
            const ctx = getContext("2d")
            ctx.drawImage(grabbed, 0, 0, width, height)
            const color = p => {
                const d = ctx.getImageData(p.x + 2, 2, 1, 1).data
                return Color.rgba(d[0] / 255, d[1] / 255, d[2] / 255, d[3] / 255)
            }
            for (const p of probes.children)
                p.passed = Color.equal(color(p), p.expectedColor)
            // Fade out once the fade-in has visibly started.
            if (fadeOut.active && !Color.equal(color(fadeOut), root.boxColor))
                fadeOut.active = false
            poll.busy = false
        }
    }
}
