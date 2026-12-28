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

#include "compare/comparison.h"

#include <QByteArray>
#include <QString>

#include <optional>
#include <variant>

// --- Version ------------------------------------------------------------
// old_text.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

class Document;

// The older text of a file, from the disk, the clipboard or a repository.
namespace old_text {

struct Text {
    QByteArray bytes;  // as UTF-8, as every text area holds it
    QString encoding;  // of the file
};
struct Missing {
    QString message;  // why there is none
};
std::variant<Text, Missing> of(const Document &document, Comparison::Kind kind);
// Of the tab that shows it.
QString tabName(const Document &document, Comparison::Kind kind);

} // namespace old_text

} // namespace chrono_text
