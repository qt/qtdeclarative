// Copyright (C) 2024 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// Qt-Security score:significant reason:default

#ifndef QQUICKSEARCHFIELD_P_H
#define QQUICKSEARCHFIELD_P_H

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

#include <QtQuickTemplates2/private/qquickcontrol_p.h>
#include <QtQuick/private/qquicktext_p.h>

QT_BEGIN_NAMESPACE

class QQuickSearchFieldPrivate;
class QQuickTextField;
class QQuickPopup;
class QQmlInstanceModel;
class QQuickIndicatorButton;
class QQmlComponent;

class Q_QUICKTEMPLATES2_EXPORT QQuickSearchField : public QQuickControl
{
    Q_OBJECT
    Q_PROPERTY(QVariant suggestionModel READ suggestionModel WRITE setSuggestionModel
                       NOTIFY suggestionModelChanged FINAL)
    Q_PROPERTY(QQmlInstanceModel *delegateModel READ delegateModel NOTIFY delegateModelChanged FINAL)
    Q_PROPERTY(int suggestionCount READ suggestionCount NOTIFY suggestionCountChanged FINAL)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged
                       FINAL)
    Q_PROPERTY(int highlightedIndex READ highlightedIndex NOTIFY highlightedIndexChanged FINAL)
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged FINAL)
    Q_PROPERTY(QString textRole READ textRole WRITE setTextRole NOTIFY textRoleChanged FINAL)
    Q_PROPERTY(bool live READ isLive WRITE setLive NOTIFY liveChanged)
    Q_PROPERTY(QQuickIndicatorButton *searchIndicator READ searchIndicator CONSTANT FINAL)
    Q_PROPERTY(QQuickIndicatorButton *clearIndicator READ clearIndicator CONSTANT FINAL)
    Q_PROPERTY(QQuickPopup *popup READ popup WRITE setPopup NOTIFY popupChanged FINAL)
    Q_PROPERTY(QQmlComponent *delegate READ delegate WRITE setDelegate NOTIFY delegateChanged FINAL)
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText
                       NOTIFY placeholderTextChanged REVISION(6, 12))
    Q_PROPERTY(bool selectTextByMouse READ selectTextByMouse WRITE setSelectTextByMouse
                       NOTIFY selectTextByMouseChanged REVISION(6, 12))
    Q_PROPERTY(QString selectedText READ selectedText NOTIFY selectedTextChanged REVISION(6, 12))
    Q_PROPERTY(int selectionStart READ selectionStart NOTIFY selectionStartChanged REVISION(6, 12))
    Q_PROPERTY(int selectionEnd READ selectionEnd NOTIFY selectionEndChanged REVISION(6, 12))
    Q_PROPERTY(int cursorPosition READ cursorPosition WRITE setCursorPosition
                       NOTIFY cursorPositionChanged REVISION(6, 12))
    Q_PROPERTY(QQuickText::TextFormat textFormat READ textFormat WRITE setTextFormat
                       RESET resetTextFormat NOTIFY textFormatChanged REVISION(6, 13))

    QML_NAMED_ELEMENT(SearchField)
    QML_ADDED_IN_VERSION(6, 10)

public:
    explicit QQuickSearchField(QQuickItem *parent = nullptr);
    ~QQuickSearchField();

    QVariant suggestionModel() const;
    void setSuggestionModel(const QVariant &model);

    QQmlInstanceModel *delegateModel() const;

    int suggestionCount() const;

    int currentIndex() const;
    void setCurrentIndex(int index);

    int highlightedIndex() const;

    QString text() const;
    void setText(const QString &text);

    QString textRole() const;
    void setTextRole(const QString &textRole);

    QQuickText::TextFormat textFormat() const;
    void setTextFormat(QQuickText::TextFormat textFormat);
    void resetTextFormat();

    bool isLive() const;
    void setLive(const bool live);

    QQuickIndicatorButton *searchIndicator() const;
    QQuickIndicatorButton *clearIndicator() const;

    QQuickPopup *popup() const;
    void setPopup(QQuickPopup *popup);

    QQmlComponent *delegate() const;
    void setDelegate(QQmlComponent *delegate);

    QString placeholderText() const;
    void setPlaceholderText(const QString &text);

    bool selectTextByMouse() const;
    void setSelectTextByMouse(const bool selectable);

    QString selectedText() const;

    int selectionStart() const;

    int selectionEnd() const;

    int cursorPosition() const;
    void setCursorPosition(int position);

public Q_SLOTS:
    Q_REVISION(6, 12) void select(int start, int end);
    Q_REVISION(6, 12) void selectWord();
    Q_REVISION(6, 12) void selectAll();
    Q_REVISION(6, 12) void deselect();

Q_SIGNALS:
    void activated(int index);
    void highlighted(int index);
    void accepted();
    void searchTriggered();
    void textEdited();
    void suggestionModelChanged();
    void delegateModelChanged();
    void suggestionCountChanged();
    void currentIndexChanged();
    void highlightedIndexChanged();
    void textChanged();
    void textRoleChanged();
    void liveChanged();
    void popupChanged();
    void delegateChanged();
    Q_REVISION(6, 12) void placeholderTextChanged();
    Q_REVISION(6, 12) void selectTextByMouseChanged();
    Q_REVISION(6, 12) void selectedTextChanged();
    Q_REVISION(6, 12) void selectionStartChanged();
    Q_REVISION(6, 12) void selectionEndChanged();
    Q_REVISION(6, 12) void cursorPositionChanged();
    Q_REVISION(6, 13) void textFormatChanged();

    void searchButtonPressed();
    void clearButtonPressed();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void hoverEnterEvent(QHoverEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void classBegin() override;
    void componentComplete() override;
    void contentItemChange(QQuickItem *newItem, QQuickItem *oldItem) override;
    void itemChange(QQuickItem::ItemChange change, const QQuickItem::ItemChangeData &data) override;

private:
    Q_DISABLE_COPY(QQuickSearchField)
    Q_DECLARE_PRIVATE(QQuickSearchField)
};

QT_END_NAMESPACE

#endif // QQUICKSEARCHFIELD_P_H
