// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#ifndef QQSTYLEKITGLOBALLIST_P_H
#define QQSTYLEKITGLOBALLIST_P_H

//
//  W A R N I N G
//  -------------
//
// This file is not part of the Qt API.  It exists purely as an
// implementation detail.  This header file may change from version to
// version without notice, or even be removed.
//
// We mean it.
//

#include <QtCore/qlist.h>
#include <QtCore/qscopeguard.h>

#include <functional>

QT_BEGIN_NAMESPACE

/* A list of all the living objects of a given type, which can be traversed
 * safely even if objects are created or deleted while the traversal is ongoing.
 * The list is typically a static member of the class it contains, with the
 * objects appending themselves from their constructor, and removing themselves
 * from their destructor. */

template <typename T>
class QQStyleKitGlobalList
{
public:
    void append(T *object)
    {
        m_objects.append(object);
    }

    /* Removes \a object from the list.
     * If we're inside forEach(), removing the entry would shift every object
     * behind it one position down, and make the loop index in the traversal skip
     * the next object. So we leave a tombstone behind instead, which is removed
     * once the outermost traversal is done. */
    void remove(T *object)
    {
        const qsizetype index = m_objects.indexOf(object);
        if (index == -1)
            return;

        if (m_forEachRecursionDepth > 0)
            m_objects[index] = nullptr;
        else
            m_objects.removeAt(index);
    }

    /* Calls \a f once for each object in the list.
     * Calling f() typically emits signals, and the handlers and bindings that run
     * as a result can create or delete objects while we iterate. Appending a new
     * object to the list can reallocate it, so we iterate by index rather than
     * with a range-for to avoid dangling references.
     * Deleting an object from QML is fine, since the deletion is posted (using
     * destroy()). From C++, however, objects can be deleted right away. TableView,
     * for example, deletes the delegates in its reuse pool directly. Removing an
     * entry immediately would shift the objects behind it down and make our loop
     * index skip one. Therefore, to be on the safe side, a deleted object instead
     * leaves a nullptr tombstone behind (see remove()), which is cleaned up before
     * the outermost call to forEach() returns. */
    void forEach(const std::function<void (T *object)> &f)
    {
        ++m_forEachRecursionDepth;
        const auto cleanup = qScopeGuard([this] {
            if (--m_forEachRecursionDepth == 0)
                m_objects.removeAll(nullptr);
        });

        for (qsizetype i = 0; i < m_objects.size(); ++i) {
            T *object = m_objects.at(i);
            if (!object)
                continue; // deleted while traversing

            f(object);
        }
    }

private:
    QList<T *> m_objects;
    int m_forEachRecursionDepth = 0;
};

QT_END_NAMESPACE

#endif // QQSTYLEKITGLOBALLIST_P_H
