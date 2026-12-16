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

#include "function_list/function_list.h"
#include "panels/dock_panel.h"

// --- Version ------------------------------------------------------------
// function_list_panel.h 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

// View › Function List.
class FunctionListPanel : public DockPanel
{
    Q_OBJECT

public:
    FunctionListPanel(DocumentTabs *tabs, QSettings *settings, QMainWindow *window);

    FunctionList *list() const { return m_list; }

private:
    FunctionList *m_list;
};

} // namespace chrono_text
