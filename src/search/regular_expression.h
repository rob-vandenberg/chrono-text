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

#include "search/text_search.h"

#include <QByteArray>
#include <QDeadlineTimer>
#include <QString>

#include <atomic>
#include <memory>
#include <optional>
#include <string>

// --- Version ------------------------------------------------------------
// regular_expression.h 0.1.50

// --- Version history ----------------------------------------------------
// v0.1.50: Initial release

namespace chrono_text {

// A regular expression, in the Perl syntax of Boost.Regex. One is never changed: several threads can search with it.
class RegularExpression
{
public:
    RegularExpression(const QString &expression, bool matchesCase, bool dotMatchesNewline);
    ~RegularExpression();
    RegularExpression(const RegularExpression &) = delete;
    RegularExpression &operator=(const RegularExpression &) = delete;

    bool isValid() const { return m_error.isEmpty(); }
    const QString &error() const { return m_error; }  // the library's own reason

    struct Match {
        text_search::Range range;
        QByteArray replacement;  // what comes in its place, when that was asked
    };
    // The first match in `range`, which lies in the part. `replacement` holds the codes of "Replace with".
    // Throws text_search::TakesTooLong.
    std::optional<Match> find(const text_search::TextPart &text, const text_search::Range &range, const text_search::Manner &manner,
                              const std::u32string *replacement = nullptr, const std::atomic_bool *isUnwanted = nullptr) const;

private:
    struct Compiled;
    std::unique_ptr<Compiled> m_compiled;
    QString m_error;
    bool m_dotMatchesNewline;
};

} // namespace chrono_text
