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

#include "settings_pages/editing_section.h"

#include "settings_pages/completion_page.h"
#include "settings_pages/indentation_page.h"
#include "settings_pages/typing_page.h"
#include "chrono/sections_window/c_settings_window.h"


// --- Version ------------------------------------------------------------
// editing_section.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.133: Uses the Chrono C++ library
// v0.2.79: Auto-Completion works
// v0.1.43: Initial release

namespace chrono_text {

void addEditingPages(CSettingsWindow &window, TextEditing &editing, AutoCompletion &completion, QSettings &settings)
{
    const int section = window.addSection(new SettingsPage(QT_TRANSLATE_NOOP("Settings", "Editing")));
    window.addSection(new TypingPage(editing, settings), section);
    window.addSection(new IndentationPage(editing, settings), section);
    window.addSection(new CompletionPage(completion, settings), section);
}

} // namespace chrono_text
