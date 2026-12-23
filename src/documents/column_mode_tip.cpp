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

#include "documents/column_mode_tip.h"

#include "chrono/dialog/c_dialog_box.h"

#include <QCoreApplication>

// --- Version ------------------------------------------------------------
// column_mode_tip.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: The shared CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.0.25: Initial release

namespace chrono_text {

QString columnModeTipTitle()
{
    return QCoreApplication::translate("ColumnModeTip", "Column Mode Tip");
}

QString columnModeTipText()
{
    return QCoreApplication::translate("ColumnModeTip",
                                       "There are 3 ways to switch to column-select mode:\n"
                                       "\n"
                                       "1. (Keyboard and Mouse)  Hold Alt while left-click dragging\n"
                                       "\n"
                                       "2. (Keyboard only)  Hold Alt+Shift while using arrow keys\n"
                                       "\n"
                                       "3. (Keyboard or Mouse)\n"
                                       "      Put caret at desired start of column block position, then\n"
                                       "       execute \"Begin/End Select in Column Mode\" command;\n"
                                       "      Move caret to desired end of column block position, then\n"
                                       "       execute \"Begin/End Select in Column Mode\" command again");
}

void showColumnModeTip(QWidget *parent)
{
    CDialogBox::ask(columnModeTipTitle(), columnModeTipText(), CDialogBox::Type::Information, CDialogBox::Ok, parent);
}

} // namespace chrono_text
