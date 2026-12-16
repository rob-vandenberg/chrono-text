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

#include <QKeySequence>
#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// keybinding_keys.h 0.2.104

// --- Version history ----------------------------------------------------
// v0.2.104: Initial release

namespace chrono_text {

// Keys as keybindings.json writes them: "ctrl+k ctrl+t", "shift+numpad_add", "oem_comma".
namespace keybinding_keys {

enum class Problem { None, Unknown, TooMany };

struct Keys {
    QKeySequence keys;  // one, or two in a row; empty when there is a problem
    Problem problem = Problem::None;
};

Keys read(const QString &text);

} // namespace keybinding_keys

} // namespace chrono_text
