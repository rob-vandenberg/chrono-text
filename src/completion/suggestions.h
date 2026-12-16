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

#include "completion/completion_list.h"
#include "completion/completion_rules.h"
#include "completion/known_words.h"
#include "completion/word_finder.h"

#include <QPointer>

#include <ScintillaEditBase.h>

// --- Version ------------------------------------------------------------
// suggestions.h 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

// The suggestions that fit at the caret, and which of them the typed text means.
struct Suggestions {
    std::vector<Suggestion> all;
    int chosen = 0;
    bool isComplete = false;  // what was typed is one of them already
    int fitting = 0;          // that begin with what was typed; the others only show what there is
};

// Makes the suggestions at the caret. The words of the text are looked up at the first character only: typing on narrows what was found.
class SuggestionMaker
{
public:
    struct Wanted {
        CompletionRules::Kind kind = CompletionRules::Kind::Both;
        int fromCharacter = 0;
        bool isWhileTyping = false;
    };
    Suggestions make(ScintillaEditBase *area, const KnownWords &known, const CompletionRules &rules, const Wanted &wanted);
    // The text changed elsewhere than at the caret.
    void forget() { m_found.words.clear(); m_area = nullptr; }

private:
    const QStringList &wordsFor(ScintillaEditBase *area, std::ptrdiff_t start, const WordQuery &query);

    QPointer<ScintillaEditBase> m_area;
    std::ptrdiff_t m_start = 0;
    WordQuery m_query;
    FoundWords m_found;
};

} // namespace chrono_text
