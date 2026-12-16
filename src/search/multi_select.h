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

#include "menu_table.h"
#include "search/text_search.h"

#include <functional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// multi_select.h 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: Initial release

namespace chrono_text {

// Edit › Multi-select: the same text at more places, each with its own caret.
class MultiSelect
{
public:
    // Whether to go on with more than 10,000 places.
    using Ask = std::function<bool(qint64 count)>;
    explicit MultiSelect(Ask ask) : m_ask(std::move(ask)) {}

    // False for another command.
    bool run(ScintillaEditBase *area, Command command);

private:
    void selectAll(ScintillaEditBase *area, int way);
    // The next place, going round; `isSkipping`: in the place of the last one.
    void selectNext(ScintillaEditBase *area, bool isSkipping) const;
    static void undoLatest(ScintillaEditBase *area);

    Ask m_ask;
    int m_way = 0;  // of Next: the flags of a search
};

} // namespace chrono_text
