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

// --- Version ------------------------------------------------------------
// reference_program.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: The web pages about User Defined Languages
// v2.0.193: Initial release

namespace chrono_text {

// The reference program by its real name, for what the user sees of import and export. It stands in this file only: CMakeLists.txt takes the name of the
// shortcut file from here, so the line keeps this form.
namespace reference_program {

inline const QString name = QStringLiteral("Notepad++");

// Web pages of the reference program, without the "https:" before them.
inline const QString languagesHelpPage = QStringLiteral("npp-user-manual.org/docs/user-defined-language-system/");
inline const QString languagesCollectionPage = QStringLiteral("github.com/notepad-plus-plus/userDefinedLanguages");
inline QString addressOf(const QString &page) { return QStringLiteral("https://") + page; }
} // namespace reference_program
} // namespace chrono_text
