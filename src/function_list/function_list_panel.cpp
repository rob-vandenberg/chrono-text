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

#include "function_list/function_list_panel.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "language_switch.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>

// --- Version ------------------------------------------------------------
// function_list_panel.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.86: Initial release

namespace chrono_text {

namespace {

constexpr int smallestWidth = 60;
constexpr int smallestHeight = 60;
constexpr int firstWidth = 240;

} // namespace

FunctionListPanel::FunctionListPanel(DocumentTabs *tabs, QSettings *settings, QMainWindow *window)
    : DockPanel(QStringLiteral("function-list"), Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea, Qt::RightDockWidgetArea, firstWidth, settings, window)
    , m_list(new FunctionList(tabs, settings))
{
    setScaledMinimumWidth(m_list, smallestWidth);
    setScaledMinimumHeight(m_list, smallestHeight);
    setWidget(m_list);
    showTranslated(this, [this] { setWindowTitle(tr("Function List")); });
    const auto toText = [tabs] {
        ScintillaEditBase *text = tabs->current()->textArea();
        text->window()->activateWindow();  // the panel can be loose
        text->setFocus();
    };
    connect(m_list, &FunctionList::left, this, toText);
    connect(this, &DockPanel::closed, this, toText);
}

} // namespace chrono_text
