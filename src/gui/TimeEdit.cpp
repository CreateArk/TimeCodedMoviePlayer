// SPDX-FileCopyrightText: 2026 CreateArk
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <TimeEdit.hpp>

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>

TimeEdit::TimeEdit(QWidget *parent)
    : QLineEdit(parent)
{
    setObjectName("timeEdit");
    setAccessibleName("TimeEdit");
    setFocusPolicy(Qt::ClickFocus);
    setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    setReadOnly(true);
    setCursor(Qt::IBeamCursor);

    connect(this, &QLineEdit::returnPressed, this, [this] {
        if (m_editing)
            emit submitted(text());
    });

    updateAppearance();
}

void TimeEdit::setDisplayText(const QString &text)
{
    m_displayText = text;
    if (!m_editing)
    {
        setText(m_displayText);
        updateWidth();
    }
}

void TimeEdit::beginEdit(const QString &text)
{
    m_editing = true;
    setReadOnly(false);
    updateAppearance();
    setText(text);
    updateWidth();
    if (!hasFocus())
        setFocus(Qt::MouseFocusReason);
    selectAll();
}
void TimeEdit::cancelEdit()
{
    if (!m_editing)
        return;
    m_editing = false;
    setReadOnly(true);
    updateAppearance();
    setText(m_displayText);
    updateWidth();
    if (hasFocus())
        clearFocus();
}

void TimeEdit::updateAppearance()
{
    setFrame(m_editing);
    setStyleSheet(m_editing
        ? QString()
        : QStringLiteral("QLineEdit#timeEdit { background: transparent; border: none; }")
    );
}
void TimeEdit::updateWidth()
{
    const QFontMetrics fm(font());
    int w = fm.horizontalAdvance(text());
    if (m_editing)
        w = qMax(w, fm.horizontalAdvance(QStringLiteral("00:00:00:00")) + fm.averageCharWidth() * 4);
    setFixedWidth(w + fm.averageCharWidth() * 2 + 8);
}

void TimeEdit::mousePressEvent(QMouseEvent *e)
{
    if (!m_editing && e->button() == Qt::LeftButton)
    {
        emit editRequested(); // Receiver calls "beginEdit()" if seeking is possible
        if (!m_editing && hasFocus())
            clearFocus(); // Don't steal keyboard shortcuts
        e->accept();
        return;
    }
    QLineEdit::mousePressEvent(e);
}
bool TimeEdit::event(QEvent *e)
{
    if (m_editing && e->type() == QEvent::ShortcutOverride)
    {
        // Keys used while editing must not trigger application shortcuts
        e->accept();
        return true;
    }
    return QLineEdit::event(e);
}
void TimeEdit::keyPressEvent(QKeyEvent *e)
{
    if (m_editing && e->key() == Qt::Key_Escape)
    {
        cancelEdit();
        e->accept();
        return;
    }
    QLineEdit::keyPressEvent(e);
}
void TimeEdit::focusOutEvent(QFocusEvent *e)
{
    QLineEdit::focusOutEvent(e);
    // Don't cancel when e.g. a context menu is shown
    if (e->reason() != Qt::PopupFocusReason)
        cancelEdit();
}
