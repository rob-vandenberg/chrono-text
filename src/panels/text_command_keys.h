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

class QAction;

// --- Version ------------------------------------------------------------
// text_command_keys.h 0.2.87

// --- Version history ----------------------------------------------------
// v0.2.87: Initial release

namespace chrono_text {

// Whether a command changes the text.
bool changesText(Command command);

// The key of a command that changes the text does nothing while a panel has the keyboard: there the user doesn't see the text change.
// A click on the command, in a menu or on the toolbar, always works.
class TextCommandKeys : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    void guard(QAction *item);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};

} // namespace chrono_text
