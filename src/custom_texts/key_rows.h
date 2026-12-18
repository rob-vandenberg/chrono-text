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

#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QList>
#include <QString>
#include <QWidget>

#include <functional>

class QGridLayout;
class QPushButton;

// --- Version ------------------------------------------------------------
// key_rows.h 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.119: Can start with a key that was offered
// v0.2.110: An action with one key
// v0.2.108: Can show the keys of another action
// v0.2.106: Initial release

namespace chrono_text {

// The keys of something that is being made or changed: each with a button to take it away, and one that asks for another. Nothing of it is in use
// before the window takes it.
class KeyRows : public QWidget
{
    Q_OBJECT

public:
    // `id` is that of the action in `program`, or a new one; `name` gives its name for the questions.
    KeyRows(CShortcutProgram &program, const QString &id, std::function<QString()> name, QWidget *parent = nullptr);

    // The keys of the action, and of every one that gave a key to it.
    const CShortcutProgram::Keys &keys() const { return m_keys; }
    // The button that asks for a key.
    QPushButton *addButton() const { return m_addKey; }
    // Puts the buttons behind `first` for the Tab key; gives the last.
    QWidget *orderAfter(QWidget *first) const;
    // In the language in use.
    void showKeys();
    // The action starts with this key in place of its own; the user can still change or remove it.
    void offer(const QKeySequence &key);

signals:
    // Other rows: the order for the Tab key must be made again.
    void shown();

private:
    void askKey();

    CShortcutProgram &m_program;
    QString m_id;
    std::function<QString()> m_name;
    CShortcutProgram::Keys m_keys;
    QGridLayout *m_rows;
    QPushButton *m_addKey;
    QList<QWidget *> m_shownKeys;
};

} // namespace chrono_text
