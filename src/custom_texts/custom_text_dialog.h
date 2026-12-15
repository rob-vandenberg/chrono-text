// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Text, a text editor for Linux.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "shared/localization/c_localization.h"
#include "shared/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QDialog>
#include <QLabel>
#include <QList>
#include <QPlainTextEdit>
#include <QString>

class QGridLayout;
class QPushButton;

// --- Version ------------------------------------------------------------
// custom_text_dialog.h 0.1.52

// --- Version history ----------------------------------------------------
// v0.1.52: Initial release

namespace chrono_text {

// A field of several lines. Enter makes a new line and Tab a tab, so that only Shift+Tab leaves it by the keyboard.
class TextField : public QPlainTextEdit
{
    Q_OBJECT

public:
    using QPlainTextEdit::QPlainTextEdit;

    // Exactly as typed, with "\n" between the lines; toPlainText() makes a blank of a no-break space.
    QString text() const;

protected:
    void keyPressEvent(QKeyEvent *event) override;
};

// Words that are links. Tab goes from word to word; the one it is at is marked.
class WordLinks : public QLabel
{
    Q_OBJECT

public:
    using QLabel::QLabel;

protected:
    void focusInEvent(QFocusEvent *event) override;
};

// The window "Custom text": a text with its words and its keys. Nothing of it is in use before the caller takes it.
class CustomTextDialog : public QDialog
{
    Q_OBJECT

public:
    // `id` is that of the text in `program`, or a new one.
    CustomTextDialog(CShortcutProgram &program, const QString &id, const QString &text, const CLocalization &localization, QWidget *parent);

    QString text() const { return m_field->text(); }
    // The keys of the text, and of every command that gave one to it.
    const CShortcutProgram::Keys &keys() const { return m_keys; }

protected:
    void showEvent(QShowEvent *event) override;

private:
    WordLinks *words(const QString &name, const QString &list);
    void insertWord(const QString &typed);
    void showHelp(const QString &typed);
    void askKey();
    void showKeys();

    CShortcutProgram &m_program;
    QString m_id;
    CLocalization m_localization;
    CShortcutProgram::Keys m_keys;
    TextField *m_field;
    WordLinks *m_variables = nullptr;
    WordLinks *m_positions = nullptr;
    QGridLayout *m_keyRows;
    QPushButton *m_addKey;
    QPushButton *m_ok = nullptr;
    QPushButton *m_cancel = nullptr;
    QList<QWidget *> m_shownKeys;
};

} // namespace chrono_text
