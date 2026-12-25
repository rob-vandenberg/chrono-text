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

#include "editor_themes/json_with_comments.h"

// --- Version ------------------------------------------------------------
// json_with_comments.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release, from keybindings_file.cpp

namespace chrono_text {

QByteArray plainJson(const QByteArray &bytes)
{
    QByteArray plain;
    plain.reserve(bytes.size());
    qsizetype comma = -1;  // where the last one stands in `plain`, when only white space came since
    bool isInText = false;
    for (qsizetype at = bytes.startsWith("\xEF\xBB\xBF") ? 3 : 0; at < bytes.size(); ++at) {
        const char sign = bytes[at];
        const char next = at + 1 < bytes.size() ? bytes[at + 1] : '\0';
        if (isInText) {
            plain.append(sign);
            if (sign == '\\' && next != '\0') {
                plain.append(next);
                ++at;
            }
            isInText = sign != '"';
        } else if (sign == '/' && next == '/') {
            const qsizetype end = bytes.indexOf('\n', at);
            at = end < 0 ? bytes.size() : end - 1;
        } else if (sign == '/' && next == '*') {
            const qsizetype end = bytes.indexOf("*/", at + 2);
            if (end < 0)
                return {};
            at = end + 1;
        } else {
            const bool isEmpty = sign == ' ' || sign == '\t' || sign == '\r' || sign == '\n';
            if ((sign == ']' || sign == '}') && comma >= 0)
                plain[comma] = ' ';
            if (!isEmpty)
                comma = sign == ',' ? plain.size() : -1;
            isInText = sign == '"';
            plain.append(sign);
        }
    }
    return plain;
}

} // namespace chrono_text
