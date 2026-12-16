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

#include "menu_table.h"

#include <QObject>

#include <functional>

class QAction;
class QWidget;

// --- Version ------------------------------------------------------------
// text_command_keys.h 0.2.89

// --- Version history ----------------------------------------------------
// v0.2.89: Only from the text, whatever field has the keyboard
// v0.2.87: Initial release

namespace chrono_text {

// Whether a command changes the text.
bool changesText(Command command);

// The key of a command that changes the text works only while the text has the keyboard, and not in a panel or in the field of a bar: there
// the user doesn't see the text change.
// A click on the command, in a menu or on the toolbar, always works.
class TextCommandKeys : public QObject
{
    Q_OBJECT

public:
    // `isText`: whether this widget, that has the keyboard, stands for the text.
    TextCommandKeys(std::function<bool(const QWidget *)> isText, QObject *parent);

    void guard(QAction *item);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    std::function<bool(const QWidget *)> m_isText;
};

} // namespace chrono_text
