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

#include "macros/macros.h"

#include "chrono/sections_window/c_settings_file.h"
#include <QList>
#include <QString>
// --- Version ------------------------------------------------------------
// merged_macros.h 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.107: Initial release

namespace chrono_text {

// The macros in use with those of a file: they come behind those that are here.
namespace merged_macros {

struct Added {
    Macro macro;  // with its id, and with the name that it got
    bool isHere = false;  // it was there already, with the same name and the same steps
};
// Adds the macro, with another name when a macro with other steps has its name.
Added add(Macro macro, QList<Macro> &macros);
// Puts them in what an import gives back.
void write(const QList<Macro> &macros, CImportedSettings &imported);
// Its name as a command.
QString commandName(const Macro &macro);

} // namespace merged_macros

} // namespace chrono_text
