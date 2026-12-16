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

#include <atomic>
#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// text_in_memory.h 0.2.72

// --- Version history ----------------------------------------------------
// v0.2.72: Initial release

namespace chrono_text {

// A text outside a text area, searched by the same rules. Once made, it can be used beside the program, by one thread.
class TextInMemory
{
public:
    // `wordCharacters`: those of the text area, which decide what a whole word is.
    TextInMemory(QByteArray text, QByteArray wordCharacters);
    ~TextInMemory();

    const QByteArray &bytes() const { return m_text; }
    // Gives every match, from the top down, to `take`, until that returns false or `isUnwanted` becomes true.
    // Throws text_search::TakesTooLong.
    void findAll(const text_search::Query &query, const std::vector<text_search::Range> &ranges,
                 const std::function<bool(const text_search::Range &)> &take, const std::atomic_bool *isUnwanted = nullptr);

private:
    struct Searched;
    void findPlain(const text_search::Query &query, const text_search::Range &range, const std::function<bool(const text_search::Range &)> &take,
                   const std::atomic_bool *isUnwanted);

    QByteArray m_text;
    QByteArray m_wordCharacters;
    std::unique_ptr<Searched> m_searched;  // made when a search needs it
};

// The word characters of a text area.
QByteArray wordCharactersOf(ScintillaEditBase *area);

} // namespace chrono_text
