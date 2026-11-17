// Copyright (C) 2024 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#include "qquickpopupwindow_p_p.h"
#if QT_CONFIG(quicktemplates2_container)
#include "qquickdialog_p.h"
#endif
#include "qquickpopup_p.h"
#include "qquickpopup_p_p.h"

#include "qquickmenu_p_p.h"
#if QT_CONFIG(quicktemplates2_container)
#include "qquickmenubar_p_p.h"
#endif

#include "qquickpopupitem_p_p.h"
#include <QtGui/private/qguiapplication_p.h>

#include <QtCore/qloggingcategory.h>
#include <QtGui/private/qeventpoint_p.h>
#include <QtQuick/qquickrendercontrol.h>
#include <QtQuick/private/qquickdeliveryagent_p_p.h>
#include <QtQuick/private/qquickitem_p.h>
#include <QtQuick/private/qquickwindowmodule_p.h>
#include <QtQuick/private/qquickwindowmodule_p_p.h>
#include <qpa/qplatformwindow_p.h>

QT_BEGIN_NAMESPACE

Q_STATIC_LOGGING_CATEGORY(lcPopupWindow, "qt.quick.controls.popup.window")

static bool s_popupGrabOk = false;
static QPointer<QWindow> s_grabbedWindow;

#ifdef QT_BUILD_INTERNAL
// Lets auto tests observe which window holds the popup grab, since the grab
// itself is only visible to the window system.
Q_AUTOTEST_EXPORT QWindow *qt_quickpopupwindow_grabbedWindow()
{
    return s_popupGrabOk ? s_grabbedWindow.data() : nullptr;
}
#endif

/*!
    \internal

    Returns \c true if \a flags describe a Qt::Popup window.
    Various other window types have the Qt::Popup bit set, but only pure Qt::Popup windows
    are appended to the QGuiApplicationPrivate::popup_list. Pure Qt::Popup windows are expected
    to do a global pointer grab in Qt, while other window types are not.
*/
static bool isPopupWindowType(Qt::WindowFlags flags)
{
    return (flags & Qt::WindowType_Mask) == Qt::Popup;
}

class QQuickPopupWindowPrivate : public QQuickWindowQmlImplPrivate
{
    Q_DECLARE_PUBLIC(QQuickPopupWindow)

public:
    QPointer<QQuickItem> m_popupItem;
    QPointer<QQuickPopup> m_popup;
    QPointer<QWindow> m_popupParentItemWindow;
    bool m_inHideEvent = false;

protected:
    void setVisible(bool visible) override;

public:
    bool transientParentIsGoingAway() const;

private:
    bool filterPopupSpecialCases(QEvent *event);
};

QQuickPopupWindow::QQuickPopupWindow(QQuickPopup *popup, QWindow *parent)
    : QQuickWindowQmlImpl(*(new QQuickPopupWindowPrivate), nullptr)
{
    Q_D(QQuickPopupWindow);

    d->m_popup = popup;
    d->m_popupItem = popup->popupItem();
    setTransientParent(parent);

    connect(d->m_popup, &QQuickPopup::windowChanged, this, &QQuickPopupWindow::windowChanged);
    connect(d->m_popup, &QQuickPopup::implicitWidthChanged, this, &QQuickPopupWindow::implicitWidthChanged);
    connect(d->m_popup, &QQuickPopup::implicitHeightChanged, this, &QQuickPopupWindow::implicitHeightChanged);
    if (QQuickWindow *nearestParentItemWindow = d->m_popup->window()) {
        d->m_popupParentItemWindow = nearestParentItemWindow;
        connect(d->m_popupParentItemWindow, &QWindow::xChanged, this, &QQuickPopupWindow::parentWindowXChanged);
        connect(d->m_popupParentItemWindow, &QWindow::yChanged, this, &QQuickPopupWindow::parentWindowYChanged);
    }
    setWidth(d->m_popupItem->implicitWidth());
    setHeight(d->m_popupItem->implicitHeight());

    const auto flags = QQuickPopupPrivate::get(popup)->popupWindowFlags();

    // For popup windows, we'll need to draw everything, in order to have enough control over the styling.
    if (flags & Qt::Popup)
        setColor(QColorConstants::Transparent);

    setFlags(flags);

    qCDebug(lcPopupWindow) << "Created popup window" << this << "with parent" << parent;
}

QQuickPopup *QQuickPopupWindow::popup() const
{
    Q_D(const QQuickPopupWindow);
    return d->m_popup;
}

void QQuickPopupWindow::hideEvent(QHideEvent *e)
{
    Q_D(QQuickPopupWindow);
    QQuickWindow::hideEvent(e);
    // Avoid potential infinite recursion, between QWindowPrivate::setVisible(false) and this function.
    QScopedValueRollback<bool>inHideEventRollback(d->m_inHideEvent, true);
    if (d->transientParentIsGoingAway())
        return;

    if (QQuickPopup *popup = d->m_popup) {
#if QT_CONFIG(quicktemplates2_container)
        QQuickDialog *dialog = qobject_cast<QQuickDialog *>(popup);
        if (dialog && QQuickPopupPrivate::get(dialog)->visible)
            dialog->reject();
        else
#endif
            popup->setVisible(false);
    }
}

void QQuickPopupWindow::moveEvent(QMoveEvent *e)
{
    handlePopupPositionChangeFromWindowSystem(e->pos());
}

void QQuickPopupWindow::resizeEvent(QResizeEvent *e)
{
    Q_D(QQuickPopupWindow);
    QQuickWindowQmlImpl::resizeEvent(e);

    if (!d->m_popupItem)
        return;

    qCDebug(lcPopupWindow).nospace() << "A window system event changed the popup's ("
        << d->m_popup << ") size to " << e->size();
    QQuickPopupPrivate *popupPrivate = QQuickPopupPrivate::get(d->m_popup);

    const auto topLeftFromSystem = global2Local(d->geometry.topLeft());
    // We need to use the current topLeft position here, so that reposition()
    // does not move the window
    const auto oldX = popupPrivate->x;
    const auto oldY = popupPrivate->y;

    if (Q_LIKELY(topLeftFromSystem)) {
        popupPrivate->x = topLeftFromSystem->x();
        popupPrivate->y = topLeftFromSystem->y();
    }

    const QMarginsF windowInsets = popupPrivate->windowInsets();

    const QRectF popupItemGeometry(windowInsets.left(),
                                   windowInsets.top(),
                                   e->size().width() - windowInsets.left() - windowInsets.right(),
                                   e->size().height() - windowInsets.top() - windowInsets.bottom());

    d->m_popupItem->setWidth(popupItemGeometry.width());
    d->m_popupItem->setHeight(popupItemGeometry.height());

#if QT_CONFIG(wayland)
    if (popupPrivate->extendedWindowType != QNativeInterface::Private::QWaylandWindow::Default
        && QGuiApplication::platformName().startsWith(QLatin1String("wayland"))) {
        QRegion inputRegion(popupItemGeometry.toRect());
        setMask(inputRegion);
    }
#endif

    // and restore the actual x and y afterwards
    popupPrivate->x = oldX;
    popupPrivate->y = oldY;
}

bool QQuickPopupWindowPrivate::transientParentIsGoingAway() const
{
    Q_Q(const QQuickPopupWindow);
    QWindow *transientParent = q->transientParent();
    if (!transientParent)
        return true;

    auto *quickWindow = qobject_cast<QQuickWindow *>(transientParent);
    return quickWindow && QQuickWindowPrivate::get(quickWindow)->inDestructor;
}

void QQuickPopupWindowPrivate::setVisible(bool visible)
{
    if (m_inHideEvent)
        return;

    // Showing is pointless once the transient parent is going away, but hiding
    // must never be skipped: it is the base implementation that updates the
    // visible state and sends the hide event, and the hide event is what makes
    // QSGThreadedRenderLoop stop rendering into this window. Skipping it leaves
    // the render thread believing the window is still exposed, so it re-creates
    // a swapchain for a window that is about to lose its platform window, and
    // that swapchain is then leaked. (QTBUG-149041)
    if (visible && transientParentIsGoingAway())
        return;

    const bool visibleChanged = QWindowPrivate::visible != visible;

    // Release the grab when the last popup closes.
    if (!visible && visibleChanged && isPopupWindowType(windowFlags)
        && QGuiApplicationPrivate::popupCount() == 1) {
        if (s_grabbedWindow) {
            s_grabbedWindow->setMouseGrabEnabled(false);
            s_grabbedWindow->setKeyboardGrabEnabled(false);
            qCDebug(lcPopupWindow) << "The window " << s_grabbedWindow
                                   << "has disabled global mouse and keyboard grabs.";
        }
        s_popupGrabOk = false;
        s_grabbedWindow = nullptr;
    }

#if QT_CONFIG(wayland)
    Q_Q(QQuickPopupWindow);
    // The parent control geoemtry is used by the wayland compositor when flipping menus and comboboxes.
    if (auto waylandWindow = dynamic_cast<QNativeInterface::Private::QWaylandWindow *>(platformWindow); waylandWindow && visible) {
        waylandWindow->setParentControlGeometry(q->parentControlGeometry());
        QQuickPopupPrivate *popupPrivate = QQuickPopupPrivate::get(m_popup);
        waylandWindow->setCustomMargins(popupPrivate->windowInsets().toMargins());
    }
#endif

    QQuickWindowQmlImplPrivate::setVisible(visible);

    // Similar logic to grabForPopup(QWidget *popup)
    // If the user clicks outside, popups with CloseOnPressOutside*/CloseOnReleaseOutside* need to be able to react,
    // in order to determine if they should close.
    // Pointer press and release events should also be filtered by the top-most popup window, and only be delivered to other windows in rare cases.
    if (visible && visibleChanged && QGuiApplicationPrivate::popupCount() == 1 && !s_popupGrabOk) {
        QWindow *win = m_popup->window();
        if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
            return; // workaround for QTBUG-134009
        s_popupGrabOk = win->setKeyboardGrabEnabled(true);
        if (s_popupGrabOk) {
            s_popupGrabOk = win->setMouseGrabEnabled(true);
            if (!s_popupGrabOk)
                win->setKeyboardGrabEnabled(false);
            s_grabbedWindow = win;
            qCDebug(lcPopupWindow) << "The window" << win << "has enabled global mouse" << (s_popupGrabOk ? "and keyboard" : "") << "grabs.";
        }
    }
}

static QQuickPopupWindow *parentPopupWindow(const QQuickWindow *popupWindow)
{
    return qobject_cast<QQuickPopupWindow *>(popupWindow->transientParent());
}

/*!
    \internal

    Returns \c true if \a window has no hover state left to clear, because it got a
    leave event and no pointer event since. A leave event un-hovers all items (marking
    them with hover id 0, until the next hover delivery prunes them) and clears the last
    mouse position, and the next pointer event that reaches the window's delivery agent
    sets the position again.
*/
static bool hasBeenLeft(const QQuickWindow *window)
{
    const auto *da = QQuickWindowPrivate::get(window)->deliveryAgentPrivate();
    if (!da)
        return true;
    const bool anyItemHovered = std::any_of(da->hoverItems.cbegin(), da->hoverItems.cend(),
                                            [](const auto &state) { return state.hoverId != 0; });
    return da->lastMousePosition.isNull() && !anyItemHovered;
}

/*!
    \internal

    Even if all pointer events are sent to the active popup, there are cases
    where we need to take several popups, or even the menu bar, into account
    to figure out what the event should do.

    - When clicking outside a popup, the closePolicy should determine whether the
      popup should close or not. When closing a menu this way, all other menus
      that are grouped together should also close.

    - We want all open menus and sub menus that belong together to almost act as
      a single popup WRT hover event delivery. This will allow the user to hover
      and highlight MenuItems inside all of them, not just this menu. This function
      will therefore find the menu, or menu bar, under the event's position, and
      forward hover events to it.

    Note that we for most cases want to return false from this function, even if
    the event was actually handled. That way it will be also sent to the DA, to
    let normal event delivery to any potential grabbers happen the usual way. It
    will also allow QGuiApplication to forward the event to the window under the
    pointer if the event was outside of any popups (if supported by e.g
    QPlatformIntegration::ReplayMousePressOutsidePopup).
 */
bool QQuickPopupWindowPrivate::filterPopupSpecialCases(QEvent *event)
{
    Q_UNUSED(event);
#if QT_CONFIG(quicktemplates2_container)
    Q_Q(QQuickPopupWindow);

    if (!event->isPointerEvent())
        return false;

    QQuickPopup *popup = m_popup;
    if (!popup)
        return false;

    auto *pe = static_cast<QPointerEvent *>(event);
    const QPointF globalPos = pe->points().first().globalPosition();
    QQuickPopup *targetPopup = QQuickPopupPrivate::get(popup)->contains(contentItem->mapFromGlobal(globalPos)) ? popup : nullptr;

    // Resolve the Menu or MenuBar under the mouse, if any
    QQuickMenu *menu = qobject_cast<QQuickMenu *>(popup);
    QQuickMenuBar *targetMenuBar = nullptr;
    QObject *menuParent = menu;
    while (menuParent) {
        if (auto *parentMenu = qobject_cast<QQuickMenu *>(menuParent)) {
            QQuickPopupWindow *popupWindow = QQuickMenuPrivate::get(parentMenu)->popupWindow;
            auto *popup_d = QQuickPopupPrivate::get(popupWindow->popup());
            QPointF scenePos = popupWindow->contentItem()->mapFromGlobal(globalPos);
            if (popup_d->contains(scenePos)) {
                targetPopup = parentMenu;
                break;
            }
        } else if (auto *menuBar = qobject_cast<QQuickMenuBar *>(menuParent)) {
            const QPointF menuBarPos = menuBar->mapFromGlobal(globalPos);
            if (menuBar->contains(menuBarPos))
                targetMenuBar = menuBar;
            break;
        }

        menuParent = menuParent->parent();
    }

    auto closePopups = [q, globalPos](QQuickPopup::ClosePolicy closePolicy) {
        static const QQuickPopup::ClosePolicy outsideParentFlags =
                QQuickPopup::CloseOnPressOutsideParent | QQuickPopup::CloseOnReleaseOutsideParent;

        QQuickPopup *current = q->popup();
        while (current && current->closePolicy().testAnyFlags(closePolicy)
               && QQuickPopupPrivate::get(current)->popupWindow) {
            auto *currentPrivate = QQuickPopupPrivate::get(current);
            const QPointF scenePos = currentPrivate->popupWindow->contentItem()->mapFromGlobal(globalPos);
            if (currentPrivate->contains(scenePos))
                break; // clicked inside the popup itself: never closes, regardless of policy

            // CloseOnPress/ReleaseOutsideParent closes the popup only when the click is
            // outside its *parent* too, not merely outside the popup itself - e.g. a click
            // landing on a sibling/ancestor popup's own content must not close this one
            // unless the plain Outside flag (checked above) is also what's asked for here.
            if (current->closePolicy().testAnyFlags(closePolicy & outsideParentFlags)) {
                const QQuickItem *parentItem = current->parentItem();
                if (parentItem && parentItem->contains(parentItem->mapFromGlobal(globalPos)))
                    break;
            }

            qCDebug(lcPopupWindow)
                    << "Closing" << current << "from an outside pointer press or release event.";
            current->close();
            auto *transientParentPopupWindow = parentPopupWindow(currentPrivate->popupWindow);
            current = current->closePolicy().testAnyFlag(QQuickPopup::CloseMultiple)
                            && transientParentPopupWindow
                    ? transientParentPopupWindow->popup()
                    : nullptr;
        }
    };

    if (pe->isBeginEvent()) {
        if (targetMenuBar) {
            // If the press was on top of the menu bar, we close all menus and return
            // true. The latter will stop QGuiApplication from propagating the event
            // to the window under the pointer, and therefore also to the MenuBar.
            // The latter would otherwise cause a menu to reopen again immediately, and
            // undermine that we want to close all popups.
            closePopups(QQuickPopup::CloseOnPressOutside | QQuickPopup::CloseOnPressOutsideParent);
            return true;
        } else if (!targetPopup) {
            // Pressed outside either a popup window, or a menu or menubar that owns a menu using popup windows.
            // Note that A QQuickPopupWindow can be bigger than the
            // menu itself, to make room for a drop-shadow. But if the press was on top
            // of the shadow, targetMenu will still be nullptr.
            // On WASM in particular, it's possible for dialogs to receive the event, when clicking in the non-client area. Don't close in those cases.
            if (event->type() != QEvent::NonClientAreaMouseButtonPress && event->type() != QEvent::NonClientAreaMouseButtonDblClick) {
                const bool isTouchEventFromTouchPad = event->type() == QEvent::TouchBegin
                    && pe->deviceType() == QInputDevice::DeviceType::TouchPad;
                if (!isTouchEventFromTouchPad)
                    closePopups(QQuickPopup::CloseOnPressOutside | QQuickPopup::CloseOnPressOutsideParent);

                // A modal popup must consume the press event so that forwardToPopup() sees the event as handled
                // so that it doesn't propagate to items behind the popup window (QTBUG-131786 etc.)
                // A QTabletEvent in particular is not accepted by default
                if (popup->isModal()) {
                    pe->accept();
                    return true;
                }
            }
            return false;
        }
    } else if (pe->isUpdateEvent()) {
        // While a window holds a global pointer grab, the windowing system sends every pointer event to
        // the grabbing window, and QWindowPrivate::forwardToPopup() passes it to
        // the top-most popup window only. The popup windows below get no leave events and keep
        // their old hover state, so send them leave events here.
        QQuickPopupWindow *hoveredPopupWindow = nullptr;
        // Set after passing a modal popup that isn't the hovered one.
        bool blockedByModal = false;
        for (auto *popupWindow = q; popupWindow; popupWindow = parentPopupWindow(popupWindow)) {
            QQuickPopup *popupInWindow = popupWindow->popup();
            if (!popupInWindow)
                continue;

            const QPointF localPos = popupWindow->mapFromGlobal(globalPos);
            // QQuickPopupWindow::resizeEvent() calls setMask() without the insets on Wayland.
            const QRegion inputMask = popupWindow->mask();
            const bool windowContainsPointer = popupWindow->isVisible()
                    && QRectF(QPointF(), popupWindow->size()).contains(localPos)
                    && (inputMask.isEmpty() || inputMask.contains(localPos.toPoint()));
            if (windowContainsPointer && !hoveredPopupWindow && !blockedByModal) {
                hoveredPopupWindow = popupWindow;
                continue;
            }

            // The pointer is no longer over this popup window. The grab suppressed the leave event,
            // so send it now to clear the hover state. Skip q, because normal delivery below
            // updates its hover state. Also skip the grabbing window, since it will get events
            // that are not accepted by the active popup window.
            if (popupWindow != q && popupWindow != s_grabbedWindow.data()
                && !hasBeenLeft(popupWindow)) {
                QEvent leave(QEvent::Leave);
                QCoreApplication::sendEvent(popupWindow, &leave);
            }
            if (popupInWindow->isModal())
                blockedByModal = true;
        }

        QQuickWindow *targetWindow = hoveredPopupWindow;
        if (!targetWindow && targetMenuBar)
            targetWindow = targetMenuBar->window();

        // If the pointer is over this popup window or over no popup window, normal delivery
        // handles the event, for example by sending it to an exclusive grabber such as a
        // Slider. Forwarding it to the same delivery agent with the grabber cleared would
        // break drag operations.
        if (!targetWindow || targetWindow == q)
            return false;

        // Forward move events to the target window
        const auto scenePos = pe->point(0).scenePosition();
        const auto translatedScenePos = targetWindow->mapFromGlobal(globalPos);
        QMutableEventPoint::setScenePosition(pe->point(0), translatedScenePos);
        auto *grabber = pe->exclusiveGrabber(pe->point(0));

        if (grabber) {
            // Temporarily disable the grabber, to stop the delivery agent inside
            // targetWindow from forwarding the event to an item outside the menu
            // or menubar. This is especially important to support a press on e.g
            // a MenuBarItem, followed by a drag-and-release on top of a MenuItem.
            pe->setExclusiveGrabber(pe->point(0), nullptr);
        }

        qCDebug(lcPopupWindow) << "forwarding" << pe << "to popup window:" << targetWindow;
        QQuickWindowPrivate::get(targetWindow)->deliveryAgent->event(pe);

        // Restore the event before we return
        QMutableEventPoint::setScenePosition(pe->point(0), scenePos);
        if (grabber)
            pe->setExclusiveGrabber(pe->point(0), grabber);
    } else if (pe->isEndEvent()) {
        if (!targetPopup && !targetMenuBar) {
            // Released outside either a popup window, or a menu or menubar that owns a menu using popup windows.
            // This should normally close the current popup window, unless it's inside the non-client area, which can happen in WASM dialogs.
            if (event->type() != QEvent::NonClientAreaMouseButtonRelease)
                closePopups(QQuickPopup::CloseOnReleaseOutside | QQuickPopup::CloseOnReleaseOutsideParent);
            return false;
        }

       // To support opening a Menu on press (e.g on a MenuBarItem), followed by
       // a drag and release on a MenuItem inside the Menu, we ask the Menu to
       // perform a click on the active MenuItem, if any.
        if (QQuickMenu *targetMenu = qobject_cast<QQuickMenu *>(targetPopup)) {
            qCDebug(lcPopupWindow) << "forwarding" << pe << "to popup menu:" << targetMenu;
            QQuickMenuPrivate::get(targetMenu)->handleReleaseWithoutGrab(pe->point(0));
        }
    }
#endif

    return false;
}

bool QQuickPopupWindow::event(QEvent *e)
{
    Q_D(QQuickPopupWindow);
    if (e->type() == QEvent::PlatformSurface && static_cast<QPlatformSurfaceEvent *>(e)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated) {
#if QT_CONFIG(wayland)
        if (auto *waylandWindow = dynamic_cast<QNativeInterface::Private::QWaylandWindow *>(handle())) {
            auto *popupPrivate = QQuickPopupPrivate::get(d->m_popup);
            waylandWindow->setExtendedWindowType(popupPrivate->extendedWindowType);
            waylandWindow->setParentControlGeometry(parentControlGeometry());
            waylandWindow->setCustomMargins(popupPrivate->windowInsets().toMargins());
        }
#endif
#if QT_CONFIG(xcb)
        if (auto *xcbWindow = dynamic_cast<QNativeInterface::Private::QXcbWindow *>(handle())) {
            const auto xcbWindowType = QQuickPopupPrivate::get(d->m_popup)->wmWindowType;
            if (xcbWindowType != QNativeInterface::Private::QXcbWindow::None)
                xcbWindow->setWindowType(xcbWindowType);
        }
#endif
    }

    if (d->filterPopupSpecialCases(e))
        return true;

    if (QQuickPopup *popup = d->m_popup) {
        // Popups without focus should not consume keyboard events.
        if (!popup->hasFocus() && (e->type() == QEvent::KeyPress || e->type() == QEvent::KeyRelease)
#if QT_CONFIG(shortcut)
            && (!static_cast<QKeyEvent *>(e)->matches(QKeySequence::Cancel)
#if defined(Q_OS_ANDROID)
                || static_cast<QKeyEvent *>(e)->key() != Qt::Key_Back
#endif
            )
#endif
        ) return false;
    }

    return QQuickWindowQmlImpl::event(e);
}

void QQuickPopupWindow::windowChanged(QWindow *window)
{
    Q_D(QQuickPopupWindow);
    if (!d->m_popupParentItemWindow.isNull()) {
        disconnect(d->m_popupParentItemWindow, &QWindow::xChanged, this, &QQuickPopupWindow::parentWindowXChanged);
        disconnect(d->m_popupParentItemWindow, &QWindow::yChanged, this, &QQuickPopupWindow::parentWindowYChanged);
    }
    if (window) {
        d->m_popupParentItemWindow = window;
        connect(window, &QWindow::xChanged, this, &QQuickPopupWindow::parentWindowXChanged);
        connect(window, &QWindow::yChanged, this, &QQuickPopupWindow::parentWindowYChanged);
    } else {
        d->m_popupParentItemWindow.clear();
    }
    setTransientParent(window);
}

std::optional<QPoint> QQuickPopupWindow::global2Local(const QPoint &pos) const
{
    Q_D(const QQuickPopupWindow);
    QQuickPopup *popup = d->m_popup;
    Q_ASSERT(popup);
    QWindow *mainWindow = d->m_popupParentItemWindow;
    if (!mainWindow)
        mainWindow = transientParent();
    if (Q_UNLIKELY((!mainWindow || mainWindow != popup->window())))
        return std::nullopt;

    const QPoint scenePos = mainWindow->mapFromGlobal(pos);
    // Popup's coordinates are relative to the nearest parent item.
    return popup->parentItem() ? popup->parentItem()->mapFromScene(scenePos).toPoint() : scenePos;
}

void QQuickPopupWindow::parentWindowXChanged(int newX)
{
    const auto popupLocalPos = global2Local({x(), y()});
    if (Q_UNLIKELY(!popupLocalPos))
        return;
    handlePopupPositionChangeFromWindowSystem({ newX + popupLocalPos->x(), y() });
}

void QQuickPopupWindow::parentWindowYChanged(int newY)
{
    const auto popupLocalPos = global2Local({x(), y()});
    if (Q_UNLIKELY(!popupLocalPos))
        return;
    handlePopupPositionChangeFromWindowSystem({ x(), newY + popupLocalPos->y() });
}

void QQuickPopupWindow::handlePopupPositionChangeFromWindowSystem(const QPoint &pos)
{
    Q_D(QQuickPopupWindow);
    QQuickPopup *popup = d->m_popup;
    if (!popup)
        return;

    const auto windowPos = global2Local(pos);
    if (Q_LIKELY(windowPos)) {
        qCDebug(lcPopupWindow).nospace() << "A window system event changed the popup's"
            << " (" << d->m_popup << ") position to " << *windowPos;
        QQuickPopupPrivate::get(popup)->setEffectivePosFromWindowPos(*windowPos);
    }
}

void QQuickPopupWindow::implicitWidthChanged()
{
    Q_D(QQuickPopupWindow);
    if (auto popup = d->m_popup) {
        auto *popupPrivate = QQuickPopupPrivate::get(popup);
        // Include window insets so that it works for styles like FluentWinUI3
        // that have insets.
        // Use qCeil to avoid sub-pixel truncation that causes text wrapping
        // (see QTBUG-130683). This matches the initial sizing logic in
        // QQuickPopupPrivate::adjustPopupItemParentAndWindow().
        const QMarginsF insets = popupPrivate->windowInsets();
        if (!popupPrivate->hasWidth) {
            setWidth(qCeil(popup->implicitWidth() + insets.left() + insets.right()));
            d->m_popupItem->setWidth(popup->implicitWidth());
        }
        popupPrivate->reposition();
    }
}

void QQuickPopupWindow::implicitHeightChanged()
{
    Q_D(QQuickPopupWindow);
    if (auto popup = d->m_popup) {
        auto *popupPrivate = QQuickPopupPrivate::get(popup);
        const QMarginsF insets = popupPrivate->windowInsets();
        if (!popupPrivate->hasHeight) {
            setHeight(qCeil(popup->implicitHeight() + insets.top() + insets.bottom()));
            d->m_popupItem->setHeight(popup->implicitHeight());
        }
        popupPrivate->reposition();
    }
}

#if QT_CONFIG(wayland)
QRect QQuickPopupWindow::parentControlGeometry() const
{
    const QQuickItem *parent = popup()->parentItem();
    // Menus have an overlap property that we want to honor,
    // as long as it's not wider than half the width of the parent item.
    qreal overlap = 0;
    if (QQuickMenu *menu = qobject_cast<QQuickMenu *>(popup())) {
        if (menu->cascade() && QQuickMenuPrivate::get(menu)->parentMenu)
            overlap = menu->overlap();
    }
    QRectF parentItemBoundingRect = parent->boundingRect();
    QPointF parentItemMappedPosition = parent->mapToScene(parentItemBoundingRect.topLeft());
    QPoint offset;
    if (QQuickRenderControl::renderWindowFor(parent->window(), &offset))
        parentItemMappedPosition += offset.toPointF();

    return { qFloor(parentItemMappedPosition.x() + overlap), qFloor(parentItemMappedPosition.y()),
             qCeil(qMax<qreal>(qAbs(parentItemBoundingRect.width() - overlap * 2), parentItemBoundingRect.width() / 4)), qCeil(parentItemBoundingRect.height()) };
}
#endif

QT_END_NAMESPACE

