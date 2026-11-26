// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQml
import GcStress

// A pool of JS-owned trees. Every step allocates garbage to keep the incremental GC busy, has C++
// move the children of some roots into a C++-owned tree, drops those roots and some whole trees
// from the pool, and refills it.
QtObject {
    id: root

    required property Adopter adopter
    required property int poolSize
    required property int treeDepth
    required property int treeFanout
    required property int garbagePerStep
    required property int adoptionsPerStep
    required property int dropsPerStep

    property var pool: []
    property int seed: 1

    property Component nodeComponent: Component {
        QtObject {
            property int value: 42
            property var payload: ({ a: [1, 2, 3], s: "x".repeat(32) })
            function ping() { return value }
        }
    }

    // xorshift32, so that every run picks the same trees in the same order.
    function nextIndex() {
        seed ^= seed << 13
        seed ^= seed >>> 17
        seed ^= seed << 5
        return (seed >>> 0) % pool.length
    }

    function createChildren(parentNode, levels) {
        if (levels === 0)
            return
        for (let i = 0; i < treeFanout; ++i)
            createChildren(nodeComponent.createObject(parentNode), levels - 1)
    }

    function refill() {
        while (pool.length < poolSize) {
            const floatingRoot = nodeComponent.createObject(null)
            createChildren(floatingRoot, treeDepth)
            pool.push(floatingRoot)
        }
    }

    function takeFromPool() {
        const index = nextIndex()
        const tree = pool[index]
        pool[index] = pool[pool.length - 1]
        pool.pop()
        return tree
    }

    function step() {
        const garbage = []
        for (let i = 0; i < garbagePerStep; ++i)
            garbage.push({ index: i, text: "g" + i })

        for (let i = 0; i < adoptionsPerStep; ++i)
            adopter.adoptChildren(takeFromPool())

        for (let i = 0; i < dropsPerStep; ++i)
            takeFromPool()

        refill()
    }

    Component.onCompleted: refill()
}
