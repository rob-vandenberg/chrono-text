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

#include <QString>

class QWidget;

// --- Version ------------------------------------------------------------
// column_mode_tip.h 0.0.25

// --- Version history ----------------------------------------------------
// v0.0.25: Initial release

namespace chrono_text {

// Edit › Column Mode...: the message "Column Mode Tip" with the three ways to select a column.
QString columnModeTipTitle();
QString columnModeTipText();
void showColumnModeTip(QWidget *parent);

} // namespace chrono_text
