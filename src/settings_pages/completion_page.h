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

#include "settings_pages/settings_page.h"


// --- Version ------------------------------------------------------------
// completion_page.h 0.1.44

// --- Version history ----------------------------------------------------
// v0.1.44: The name Auto-Completion
// v0.1.43: Initial release

namespace chrono_text {

// Editing › Auto-Completion. None of its functions exists yet, so every setting is grey.
class CompletionPage : public SettingsPage
{
    Q_OBJECT

public:
    CompletionPage();
};

} // namespace chrono_text
