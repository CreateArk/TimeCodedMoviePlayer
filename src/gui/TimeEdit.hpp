// SPDX-FileCopyrightText: 2026 CreateArk
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include <QLineEdit>

// Time display in the status bar which can be edited to seek.
// - looks like a label when not edited,
// - click to edit, "Enter" to confirm, "Esc" or focus out to cancel.
class TimeEdit final : public QLineEdit
{
    Q_OBJECT

public:
    TimeEdit(QWidget *parent = nullptr);

    // Text shown when not editing
    void setDisplayText(const QString &text);

    inline bool isEditing() const
    {
        return m_editing;
    }

    // Starts editing with given text (all selected)
    void beginEdit(const QString &text);
    void cancelEdit();

signals:
    void editRequested();
    void submitted(const QString &text);

private:
    void updateAppearance();
    void updateWidth();

    bool event(QEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override;

private:
    QString m_displayText;
    bool m_editing = false;
};
