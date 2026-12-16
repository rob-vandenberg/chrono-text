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

class QFileDialog;

// --- Version ------------------------------------------------------------
// import_choices.h 0.2.105

// --- Version history ----------------------------------------------------
// v0.2.105: Initial release

namespace chrono_text {

// What happens to the shortcuts that are in use when others are imported.
struct ImportChoices {
    bool overwrites = true;  // a key of the file is taken from the command that has it; else it only comes in when it is free
    bool clears = false;     // all shortcuts and custom texts become the defaults first
};

// Puts the two tick boxes for it below the kinds of files. `choices` is as at first again, and then follows them.
void addImportChoices(QFileDialog &dialog, ImportChoices &choices);

} // namespace chrono_text
