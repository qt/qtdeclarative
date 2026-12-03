// Copyright (C) 2025 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include "qqstylekitcontrols_p.h"
#include "qqstylekitcontrol_p.h"
#include "qqstylekitcustomcontrol_p.h"

QT_BEGIN_NAMESPACE

/*!
    \qmltype StylableControls
    \nativetype QQStyleKitControls
    \inqmlmodule Qt.labs.StyleKit
    \brief Abstract base type containing the control types that can be styled.

    StylableControls is an abstract base type. It contains a \l ControlStyle for
    each control type that can be styled by a \l Style, \l Theme, or \l StyleVariation.

    The control types form a hierarchy where properties set on a base type
    propagate down to the more specific ones. For example, assigning a radius
    of four to \c abstractButton.background.radius will cause all button
    types, such as \l button, \l checkBox, and \l radioButton, to get a radius
    of four.

    The snippets on this page illustrate a few of the key properties that can be
    used to style each control type, but they are by no means exhaustive. Many other properties
    are available, as documented in the \l ControlStyle and \l DelegateStyle documentation.
    In practice, some of them can also be omitted because the
    \l {Style::fallbackStyle}{fallback style} already supplies sensible defaults.
    This means that if you simply remove a property from one of the snippets, it
    might not actually affect its appearance, since it will just be read from the
    fallback style instead.

    \sa {StyleKit Property Resolution}

    \labs
*/

/*!
    \qmlproperty ControlStyle StylableControls::control

    Grouped property for styling all controls.

    \c control is the base type in the control hierarchy, and properties set here
    serve as defaults for all other control types. For example, setting
    \c{control.width: 200} makes \e all controls 200 pixels wide,
    including buttons, scroll indicators and every other control.
    It also overrides any values inherited from a higher level in the style
    hierarchy (the \l Style for a \l Theme, or the
    \l {Style::fallbackStyle}{fallbackStyle} for a \l Style), \e including hover
    effects and other state-based behavior. Use \c{control} sparingly, and
    prefer more specific base types like \l abstractButton or \l pane when
    possible.

    \snippet ControlsSnippets.qml control
*/

/*!
    \qmlproperty ControlStyle StylableControls::abstractButton

    Grouped property for styling all button-like controls, including
    \l [QtQuickControls]{Button}, \l [QtQuickControls]{CheckBox},
    \l [QtQuickControls]{RadioButton}, \l [QtQuickControls]{Switch}
    and \l [QtQuickControls]{RoundButton}.
    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml abstractButton

    \sa {Qt Labs StyleKit}{Control Types}
*/

/*!
    \qmlproperty ControlStyle StylableControls::applicationWindow

    Grouped property for styling \l [QtQuickControls] ApplicationWindow.

    Unset properties fall back to \l control.

    Use \c applicationWindow to set the background color of the window:

    \snippet ControlsSnippets.qml applicationWindow

    \note The application needs to use ApplicationWindow, not Window, for this to take effect.
*/

/*!
    \qmlproperty ControlStyle StylableControls::busyIndicator

    Grouped property for styling \l [QtQuickControls]{BusyIndicator}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml busyIndicator

    StyleKit doesn't provide dedicated properties to style the animation of the
    spinning indicator. To change the shape or animation of the spinning indicator,
    you need to implement a custom indicator foreground \l {DelegateStyle::}{delegate}
    instead:

    \snippet ControlsSnippets.qml busyIndicator delegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::button

    Grouped property for styling \l [QtQuickControls]{Button}.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml button
*/

/*!
    \qmlproperty ControlStyle StylableControls::checkBox

    Grouped property for styling \l [QtQuickControls]{CheckBox}.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml checkBox
*/

/*!
    \qmlproperty ControlStyle StylableControls::checkDelegate

    Grouped property for styling \l [QtQuickControls]{CheckDelegate}.

    Unset properties fall back to \l itemDelegate.

    \snippet ControlsSnippets.qml checkDelegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::comboBox

    Grouped property for styling \l [QtQuickControls]{ComboBox}.

    Unset properties fall back to \l control.

    \note Style the popup through \l popup, and its items through \l itemDelegate.

    \snippet ControlsSnippets.qml comboBox
*/

/*!
    \qmlproperty ControlStyle StylableControls::container

    Grouped property for styling \l [QtQuickControls]{Container}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml container
*/

/*!
    \qmlproperty ControlStyle StylableControls::dayOfWeekRow

    Grouped property for styling \l [QtQuickControls]{DayOfWeekRow}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml dayOfWeekRow
*/

/*!
    \qmlproperty ControlStyle StylableControls::delayButton

    Grouped property for styling \l [QtQuickControls]{DelayButton}.

    For a delay button, the progress is styled through the indicator. By
    default, the indicator is drawn as a thin bar along the bottom edge of
    the button, and its foreground fills up as the progress increases.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml delayButton
*/

/*!
    \qmlproperty ControlStyle StylableControls::dial

    Grouped property for styling \l [QtQuickControls]{Dial}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml dial
*/

/*!
    \qmlproperty ControlStyle StylableControls::dialog

    Grouped property for styling \l [QtQuickControls]{Dialog}.

    Unset properties fall back to \l popup.

    \snippet ControlsSnippets.qml dialog
*/

/*!
    \qmlproperty ControlStyle StylableControls::dialogButtonBox

    Grouped property for styling \l [QtQuickControls]{DialogButtonBox}.

    Unset properties fall back to \l container.

    \snippet ControlsSnippets.qml dialogButtonBox
*/

/*!
    \qmlproperty ControlStyle StylableControls::drawer

    Grouped property for styling \l [QtQuickControls]{Drawer}.

    Unset properties fall back to \l popup.

    \snippet ControlsSnippets.qml drawer
*/

/*!
    \qmlproperty ControlStyle StylableControls::flatButton

    Grouped property for styling flat buttons (buttons with no visible
    background in their normal state). The styling will take effect for
    a \l [QtQuickControls]{Button} if \l [QtQuickControls]{Button::flat}{Button.flat} is set to \c true.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml flatButton
*/

/*!
    \qmlproperty ControlStyle StylableControls::frame

    Grouped property for styling \l [QtQuickControls]{Frame}.

    Unset properties fall back to \l pane.

    \snippet ControlsSnippets.qml frame
*/

/*!
    \qmlproperty ControlStyle StylableControls::groupBox

    Grouped property for styling \l [QtQuickControls]{GroupBox}.

    Unset properties fall back to \l frame.

    \snippet ControlsSnippets.qml groupBox
*/

/*!
    \qmlproperty ControlStyle StylableControls::headerViewDelegate

    Grouped property for styling both
    \l [QtQuickControls]{HorizontalHeaderViewDelegate} and
    \l [QtQuickControls]{VerticalHeaderViewDelegate}.

    The delegates of a horizontal header view use the style as is. The delegates
    of a vertical header view additionally apply the
    \l {ControlStateStyle::vertical}{vertical} state.

    For a horizontal header view delegate, the sort indicator is styled through
    the indicator. \l {IndicatorStyle::first}{indicator.first} is shown when the
    column is sorted in ascending order, and \l {IndicatorStyle::second}{indicator.second}
    when it is sorted in descending order. Only one of them is visible at a
    time, and only on the header of the column the view is currently sorted by.
    A vertical header view does not show a sort indicator, so indicator
    settings in the \c vertical state have no effect.

    Unset properties fall back to \l tableViewDelegate.

    \snippet ControlsSnippets.qml headerViewDelegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::itemDelegate

    Grouped property for styling \l [QtQuickControls]{ItemDelegate}.

    Unset properties fall back to \l control.

    \note In Qt Quick Controls, \l [QtQuickControls]{ItemDelegate} inherits from
    \l [QtQuickControls]{AbstractButton}. In StyleKit, however, \c itemDelegate
    falls back to \l control rather than \l abstractButton, since delegates are
    typically \e styled very differently from buttons (flat, no borders or drop shadows, etc.).

    \snippet ControlsSnippets.qml itemDelegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::label

    Grouped property for styling \l [QtQuickControls]{Label}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml label
*/

/*!
    \qmlproperty ControlStyle StylableControls::menu

    Grouped property for styling \l [QtQuickControls]{Menu}.

    Unset properties fall back to \l popup.

    \snippet ControlsSnippets.qml menu
*/

/*!
    \qmlproperty ControlStyle StylableControls::menuItem

    Grouped property for styling \l [QtQuickControls]{MenuItem}.

    Unset properties fall back to \l control.

    \note In Qt Quick Controls, a \l [QtQuickControls]{MenuItem} inherits from
    \l [QtQuickControls]{AbstractButton}. In StyleKit, however, \c menuItem
    falls back to \l control instead of \l abstractButton, since menu items are
    typically \e styled very differently from regular buttons
    (flat, no borders or drop shadows, etc.).

    \snippet ControlsSnippets.qml menuItem
*/

/*!
    \qmlproperty ControlStyle StylableControls::menuBar

    Grouped property for styling \l [QtQuickControls]{MenuBar}.

    Unset properties fall back to \l container.

    \note Styling \l [QtQuickControls]{MenuBar}, \l [QtQuickControls]{MenuBarItem},
    and \l [QtQuickControls]{MenuSeparator} normally only affects non-native
    menu bars. When a MenuBar is implemented as a native menu bar, its delegates
    are not used for rendering, so StyleKit style properties may have no visual
    effect. See \l [QtLabsPlatform]{MenuBar} {Native Menu Bars} for details.

    \snippet ControlsSnippets.qml menuBar
*/

/*!
    \qmlproperty ControlStyle StylableControls::menuBarItem

    Grouped property for styling menu items in a \l [QtQuickControls]{MenuBar}.

    Unset properties fall back to \l control.

    \note In Qt Quick Controls, a \l [QtQuickControls]{MenuBarItem} inherits from
    \l [QtQuickControls]{AbstractButton}. In StyleKit, however, \c menuBarItem is a
    separate control type that falls back to \l control instead of \l abstractButton,
    since menu bar items are typically styled very differently from regular buttons
    (flat, no borders or drop shadows, etc.).

    \snippet ControlsSnippets.qml menuBarItem
*/

/*!
    \qmlproperty ControlStyle StylableControls::menuSeparator

    Grouped property for styling \l [QtQuickControls]{MenuSeparator}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml menuSeparator
*/

/*!
    \qmlproperty ControlStyle StylableControls::monthGrid

    Grouped property for styling \l [QtQuickControls]{MonthGrid}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml monthGrid
*/

/*!
    \qmlproperty ControlStyle StylableControls::page

    Grouped property for styling \l [QtQuickControls]{Page}.

    Unset properties fall back to \l pane.

    Note that the \l [QtQuickControls]{Page::header}{header} and
    \l [QtQuickControls]{Page::footer}{footer} of a \l [QtQuickControls]{Page} are
    typically set by the application to a \l [QtQuickControls]{ToolBar} or
    \l [QtQuickControls]{TabBar}, and those controls are styled separately.
    To give a \l [QtQuickControls]{ToolBar} alternative styling when used inside
    a \l [QtQuickControls]{Page}, use a \l StyleVariation:

    \snippet ControlsSnippets.qml page
*/

/*!
    \qmlproperty ControlStyle StylableControls::pageIndicator

    Grouped property for styling \l [QtQuickControls]{PageIndicator}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml pageIndicator
*/

/*!
    \qmlproperty ControlStyle StylableControls::pane

    Grouped property for styling \l [QtQuickControls]{Pane}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml pane
*/

/*!
    \qmlproperty ControlStyle StylableControls::popup

    Grouped property for styling \l [QtQuickControls]{Popup}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml popup
*/

/*!
    \qmlproperty ControlStyle StylableControls::progressBar

    Grouped property for styling \l [QtQuickControls]{ProgressBar}.
    For a progress bar, the groove is styled through the indicator, while the progress
    track is styled through the indicator's foreground.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml progressBar

    StyleKit doesn't provide a dedicated property to style the indeterminate animation
    of a progress bar. To change the animation, you need to implement a custom indicator
    foreground \l {DelegateStyle::}{delegate} instead:

    \snippet ControlsSnippets.qml progressBar indeterminate
*/

/*!
    \qmlproperty ControlStyle StylableControls::radioButton

    Grouped property for styling \l [QtQuickControls]{RadioButton}.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml radioButton
*/

/*!
    \qmlproperty ControlStyle StylableControls::radioDelegate

    Grouped property for styling \l [QtQuickControls]{RadioDelegate}.

    Unset properties fall back to \l itemDelegate.

    \snippet ControlsSnippets.qml radioDelegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::roundButton

    Grouped property for styling \l [QtQuickControls]{RoundButton}.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml roundButton
*/

/*!
    \qmlproperty ControlStyle StylableControls::scrollBar

    Grouped property for styling \l [QtQuickControls]{ScrollBar}.
    The groove is styled through \l {ControlStyleProperties::}{background}, and the
    handle through \l {ControlStyleProperties::}{indicator}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml scrollBar
*/

/*!
    \qmlproperty ControlStyle StylableControls::scrollIndicator

    Grouped property for styling \l [QtQuickControls]{ScrollIndicator}.
    The groove is styled through \l {ControlStyleProperties::}{background}, and the
    handle through \l {ControlStyleProperties::}{indicator}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml scrollIndicator
*/

/*!
    \qmlproperty ControlStyle StylableControls::scrollView

    Grouped property for styling \l [QtQuickControls]{ScrollView}.

    ScrollView itself has no visual delegates to style. Its scroll bars can be
    styled separately through the \l scrollBar property. But you can use
    \l {ControlStateStyle::padding}{padding} to control the space between
    the scroll bars and the content area.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml scrollView
*/

/*!
    \qmlproperty ControlStyle StylableControls::searchField

    Grouped property for styling \l [QtQuickControls]{SearchField}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml searchField

*/

/*!
    \qmlproperty ControlStyle StylableControls::slider

    Grouped property for styling \l [QtQuickControls]{Slider}.
    For a slider, the groove is styled through the indicator, while the progress
    track is styled through the indicator's foreground.

    Unset properties fall back to \l control.

    For vertical sliders, swap the \l {DelegateStyle::width}{width}
    and \l {DelegateStyle::height}{height} of the relevant delegates
    so that the control is taller than it is wide, as shown in the snippet below.

    \snippet ControlsSnippets.qml slider
*/

/*!
    \qmlproperty ControlStyle StylableControls::spinBox

    Grouped property for styling \l [QtQuickControls]{SpinBox}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml spinBox

    \note It's currently only possible to position the up and down buttons to
    be on the left or right side of the control, but not on top of each other.
*/

/*!
    \qmlproperty ControlStyle StylableControls::splitView

    Grouped property for styling \l [QtQuickControls]{SplitView}.

    Unset properties fall back to \l container.

    \snippet ControlsSnippets.qml splitView
*/

/*!
    \qmlproperty ControlStyle StylableControls::stackView

    Grouped property for styling \l [QtQuickControls]{StackView}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml stackView
*/

/*!
    \qmlproperty ControlStyle StylableControls::swipeDelegate

    Grouped property for styling \l [QtQuickControls]{SwipeDelegate}.

    Unset properties fall back to \l itemDelegate.

    \snippet ControlsSnippets.qml swipeDelegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::switchControl

    Grouped property for styling \l [QtQuickControls]{Switch}.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml switchControl
*/

/*!
    \qmlproperty ControlStyle StylableControls::switchDelegate

    Grouped property for styling \l [QtQuickControls]{SwitchDelegate}.

    Unset properties fall back to \l itemDelegate.

    \snippet ControlsSnippets.qml switchDelegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::tabBar

    Grouped property for styling \l [QtQuickControls]{TabBar}.

    Unset properties fall back to \l container.

    \snippet ControlsSnippets.qml tabBar
*/

/*!
    \qmlproperty ControlStyle StylableControls::tabButton

    Grouped property for styling \l [QtQuickControls]{TabButton}.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml tabButton
*/

/*!
    \qmlproperty ControlStyle StylableControls::tableViewDelegate

    Grouped property for styling \l [QtQuickControls]{TableViewDelegate}.

    Unset properties fall back to \l itemDelegate.

    \snippet ControlsSnippets.qml tableViewDelegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::textArea

    Grouped property for styling \l [QtQuickControls]{TextArea}.

    Unset properties fall back to \l textInput.

    \snippet ControlsSnippets.qml textArea
*/

/*!
    \qmlproperty ControlStyle StylableControls::textField

    Grouped property for styling \l [QtQuickControls]{TextField}.

    Unset properties fall back to \l textInput.

    \snippet ControlsSnippets.qml textField
*/

/*!
    \qmlproperty ControlStyle StylableControls::textInput

    Grouped property for styling all text input controls, including
    \l [QtQuickControls]{TextField} and \l [QtQuickControls]{TextArea}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml textInput
*/

/*!
    \qmlproperty ControlStyle StylableControls::toolBar

    Grouped property for styling \l [QtQuickControls]{ToolBar}.

    Unset properties fall back to \l pane.

    \snippet ControlsSnippets.qml toolBar
*/

/*!
    \qmlproperty ControlStyle StylableControls::toolButton

    Grouped property for styling \l [QtQuickControls]{ToolButton}.

    Unset properties fall back to \l abstractButton.

    \snippet ControlsSnippets.qml toolButton
*/

/*!
    \qmlproperty ControlStyle StylableControls::toolSeparator

    Grouped property for styling \l [QtQuickControls]{ToolSeparator}.

    Unset properties fall back to \l control.

    For vertical separators, swap the \l {DelegateStyle::width}{width}
    and \l {DelegateStyle::height}{height} of the relevant delegates
    so that the control is taller than it is wide, as shown in the snippet below.

    \snippet ControlsSnippets.qml toolSeparator
*/

/*!
    \qmlproperty ControlStyle StylableControls::toolTip

    Grouped property for styling \l [QtQuickControls]{ToolTip}.

    Unset properties fall back to \l popup.

    \snippet ControlsSnippets.qml toolTip
*/

/*!
    \qmlproperty ControlStyle StylableControls::treeViewDelegate

    Grouped property for styling \l [QtQuickControls]{TreeViewDelegate}.

    Unset properties fall back to \l itemDelegate.

    \snippet ControlsSnippets.qml treeViewDelegate
*/

/*!
    \qmlproperty ControlStyle StylableControls::tumbler

    Grouped property for styling \l [QtQuickControls]{Tumbler}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml tumbler
*/

/*!
    \qmlproperty ControlStyle StylableControls::weekNumberColumn

    Grouped property for styling \l [QtQuickControls]{WeekNumberColumn}.

    Unset properties fall back to \l control.

    \snippet ControlsSnippets.qml weekNumberColumn
*/

using namespace Qt::StringLiterals;

QQStyleKitControls::QQStyleKitControls(QObject *parent)
    : QObject(parent)
{
}

QQmlListProperty<QObject> QQStyleKitControls::data()
{
    return QQmlListProperty<QObject>(this, &m_data);
}

const QList<QObject *> QQStyleKitControls::children() const
{
    return m_data;
}

/*!
    \qmlmethod ControlStyle StylableControls::getControlStyle(controlType)

    Returns the \l ControlStyle for the given \a controlType, or \c null, if
    no \l ControlStyle for the type has been defined.

    \a controlType can be one of the built-in types documented by
    \l {StyleReader::controlType}{StyleReader.controlType}, or the
    \l {CustomControl::controlType}{controlType} of a \l CustomControl.

    This function can be used to, for example, read or write a property on
    a \l CustomControl's style at runtime:

    \snippet ControlsSnippets.qml getControlStyle

    \snippet ControlsSnippets.qml getControlStyle-function

    If \a controlType is a built-in type (such as \c {StyleReader.Button}),
    using for example \c {myStyle.button} or \c {myStyle.getControlStyle(StyleReader.Button)}
    to get the \l ControlStyle is \e almost equivalent.
    The difference is that the former will lazily create a \l ControlStyle if
    it's not yet defined, while the latter will instead return \c null.
    This means that for example \c {myStyle.button.padding = 10} is always
    safe, while \c {myStyle.getControlStyle(StyleReader.Button).padding = 10} will
    fail if \c {myStyle.button} has not been defined in the \l Style.

    \sa CustomControl, StyleReader
*/

/* Lazy-create the controls that the style is actually using, when accessed
 * from the style/application (e.g from Style or Theme). We don't lazy
 * create any controls while resolving style properties, as undefined controls would
 * anyway not contain any property overrides. The properties have setters too, to
 * allow the style/application to share custom ControlStyle the classical
 * way, e.g button: ControlStyle { id: button }. */
QQStyleKitControl* QQStyleKitControls::getControlStyle(QQStyleKitExtendableControlType controlType) const
{
    return m_controls.value(controlType, nullptr);
}

#define IMPLEMENT_ACCESSORS(NAME, TYPE) \
QQStyleKitControl *QQStyleKitControls::NAME() const \
{ \
    if (!m_controls.contains(TYPE)) { \
        auto *self = const_cast<QQStyleKitControls *>(this); \
        auto *control = new QQStyleKitControl(self); \
        self->m_controls.insert(TYPE, control); \
    } \
    return m_controls[TYPE]; \
} \
void QQStyleKitControls::set_ ## NAME(QQStyleKitControl *control) \
{ \
    m_controls.insert(TYPE, control); \
}


IMPLEMENT_ACCESSORS(abstractButton, QQStyleKitReader::ControlType::AbstractButton)
IMPLEMENT_ACCESSORS(applicationWindow, QQStyleKitReader::ControlType::ApplicationWindow)
IMPLEMENT_ACCESSORS(control, QQStyleKitReader::ControlType::Control)
IMPLEMENT_ACCESSORS(busyIndicator, QQStyleKitReader::ControlType::BusyIndicator)
IMPLEMENT_ACCESSORS(button, QQStyleKitReader::ControlType::Button)
IMPLEMENT_ACCESSORS(flatButton, QQStyleKitReader::ControlType::FlatButton)
IMPLEMENT_ACCESSORS(checkBox, QQStyleKitReader::ControlType::CheckBox)
IMPLEMENT_ACCESSORS(checkDelegate, QQStyleKitReader::ControlType::CheckDelegate)
IMPLEMENT_ACCESSORS(comboBox, QQStyleKitReader::ControlType::ComboBox)
IMPLEMENT_ACCESSORS(container, QQStyleKitReader::ControlType::Container)
IMPLEMENT_ACCESSORS(dayOfWeekRow, QQStyleKitReader::ControlType::DayOfWeekRow)
IMPLEMENT_ACCESSORS(delayButton, QQStyleKitReader::ControlType::DelayButton)
IMPLEMENT_ACCESSORS(dial, QQStyleKitReader::ControlType::Dial)
IMPLEMENT_ACCESSORS(dialog, QQStyleKitReader::ControlType::Dialog)
IMPLEMENT_ACCESSORS(dialogButtonBox, QQStyleKitReader::ControlType::DialogButtonBox)
IMPLEMENT_ACCESSORS(drawer, QQStyleKitReader::ControlType::Drawer)
IMPLEMENT_ACCESSORS(headerViewDelegate, QQStyleKitReader::ControlType::HeaderViewDelegate)
IMPLEMENT_ACCESSORS(progressBar, QQStyleKitReader::ControlType::ProgressBar)
IMPLEMENT_ACCESSORS(scrollBar, QQStyleKitReader::ControlType::ScrollBar)
IMPLEMENT_ACCESSORS(scrollIndicator, QQStyleKitReader::ControlType::ScrollIndicator)
IMPLEMENT_ACCESSORS(scrollView, QQStyleKitReader::ControlType::ScrollView)
IMPLEMENT_ACCESSORS(searchField, QQStyleKitReader::SearchField)
IMPLEMENT_ACCESSORS(slider, QQStyleKitReader::ControlType::Slider)
IMPLEMENT_ACCESSORS(spinBox, QQStyleKitReader::ControlType::SpinBox)
IMPLEMENT_ACCESSORS(splitView, QQStyleKitReader::ControlType::SplitView)
IMPLEMENT_ACCESSORS(stackView, QQStyleKitReader::ControlType::StackView)
IMPLEMENT_ACCESSORS(swipeDelegate, QQStyleKitReader::ControlType::SwipeDelegate)
IMPLEMENT_ACCESSORS(switchControl, QQStyleKitReader::ControlType::SwitchControl)
IMPLEMENT_ACCESSORS(switchDelegate, QQStyleKitReader::ControlType::SwitchDelegate)
IMPLEMENT_ACCESSORS(tabBar, QQStyleKitReader::ControlType::TabBar)
IMPLEMENT_ACCESSORS(tabButton, QQStyleKitReader::ControlType::TabButton)
IMPLEMENT_ACCESSORS(tableViewDelegate, QQStyleKitReader::ControlType::TableViewDelegate)
IMPLEMENT_ACCESSORS(textField, QQStyleKitReader::ControlType::TextField)
IMPLEMENT_ACCESSORS(textInput, QQStyleKitReader::ControlType::TextInput)
IMPLEMENT_ACCESSORS(toolBar, QQStyleKitReader::ControlType::ToolBar)
IMPLEMENT_ACCESSORS(toolButton, QQStyleKitReader::ControlType::ToolButton)
IMPLEMENT_ACCESSORS(toolSeparator, QQStyleKitReader::ControlType::ToolSeparator)
IMPLEMENT_ACCESSORS(toolTip, QQStyleKitReader::ControlType::ToolTip)
IMPLEMENT_ACCESSORS(treeViewDelegate, QQStyleKitReader::ControlType::TreeViewDelegate)
IMPLEMENT_ACCESSORS(tumbler, QQStyleKitReader::ControlType::Tumbler)
IMPLEMENT_ACCESSORS(radioButton, QQStyleKitReader::ControlType::RadioButton)
IMPLEMENT_ACCESSORS(radioDelegate, QQStyleKitReader::ControlType::RadioDelegate)
IMPLEMENT_ACCESSORS(roundButton, QQStyleKitReader::ControlType::RoundButton)
IMPLEMENT_ACCESSORS(itemDelegate, QQStyleKitReader::ControlType::ItemDelegate)
IMPLEMENT_ACCESSORS(popup, QQStyleKitReader::ControlType::Popup)
IMPLEMENT_ACCESSORS(pane, QQStyleKitReader::ControlType::Pane)
IMPLEMENT_ACCESSORS(page, QQStyleKitReader::ControlType::Page)
IMPLEMENT_ACCESSORS(pageIndicator, QQStyleKitReader::ControlType::PageIndicator)
IMPLEMENT_ACCESSORS(frame, QQStyleKitReader::ControlType::Frame)
IMPLEMENT_ACCESSORS(label, QQStyleKitReader::ControlType::Label)
IMPLEMENT_ACCESSORS(groupBox, QQStyleKitReader::ControlType::GroupBox)
IMPLEMENT_ACCESSORS(textArea, QQStyleKitReader::ControlType::TextArea)
IMPLEMENT_ACCESSORS(menu, QQStyleKitReader::ControlType::Menu)
IMPLEMENT_ACCESSORS(menuBar, QQStyleKitReader::ControlType::MenuBar)
IMPLEMENT_ACCESSORS(menuBarItem, QQStyleKitReader::ControlType::MenuBarItem)
IMPLEMENT_ACCESSORS(menuItem, QQStyleKitReader::ControlType::MenuItem)
IMPLEMENT_ACCESSORS(menuSeparator, QQStyleKitReader::ControlType::MenuSeparator)
IMPLEMENT_ACCESSORS(monthGrid, QQStyleKitReader::ControlType::MonthGrid)
IMPLEMENT_ACCESSORS(weekNumberColumn, QQStyleKitReader::ControlType::WeekNumberColumn)

#undef IMPLEMENT_ACCESSORS

void QQStyleKitControls::componentComplete()
{
    for (auto *obj : children()) {
        if (auto *customControl = qobject_cast<QQStyleKitCustomControl *>(obj)) {
            const QQStyleKitExtendableControlType type = customControl->controlType();
            const QQStyleKitExtendableControlType reserved
                = QQStyleKitExtendableControlType(QQStyleKitReader::ControlType::Unspecified);
            if (type >= reserved)
                qmlWarning(this) << "CustomControls must use a controlType less than " << reserved;
            if (m_controls.contains(type))
                qmlWarning(this) << "CustomControl registered more than once: " << type;
            m_controls.insert(type, customControl);
        }
    }
}

QT_END_NAMESPACE

#include "moc_qqstylekitcontrols_p.cpp"
