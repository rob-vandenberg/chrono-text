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

#include "user_languages/user_language.h"

#include <array>
#include <bitset>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// --- Version ------------------------------------------------------------
// language_rules.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

// The rules of a language, ready to color a text with. All texts are UTF-8, and in small letters when the language ignores case.
class LanguageRules
{
public:
    explicit LanguageRules(const UserLanguage &language);

    // A text that counts anywhere, also glued to other text.
    struct Piece {
        std::string text;
        bool isLineEnd = false;  // "EOL"
    };
    using Pieces = std::vector<Piece>;

    // A comment, a line comment or a delimiter. Its entries belong together: the first open with the first close, and so on.
    struct Pair {
        struct Entry {
            Pieces open;
            Pieces escape;  // of a line comment: what lets it go on in the next line
            Pieces close;
        };
        std::vector<Entry> entries;
        std::bitset<256> starts;  // the first bytes of the opens
    };

    // Words that count only as a whole.
    struct Words {
        struct Next {
            std::string text;
            bool canCrossLines = false;
        };
        struct Phrase {
            std::vector<Next> next;  // the words after the first one
            std::size_t size = 0;
        };
        std::unordered_set<std::string> single;
        std::size_t longest = 0;  // of these
        std::unordered_map<std::string, std::vector<Phrase>> phrases;  // by their first word, the longest first
        bool hasPrefixMode = false;

        bool isEmpty() const { return single.empty() && phrases.empty(); }
    };

    enum Folding { None, Open, Middle, Close };
    struct FoldingPieces {
        Pieces open;
        Pieces middle;
        Pieces close;
        std::bitset<256> starts;
    };
    struct FoldingWords {
        Words open;
        Words middle;
        Words close;
    };

    struct Numbers {
        Pieces prefixes1;
        Pieces prefixes2;
        Pieces extras1;
        Pieces extras2;
        Pieces suffixes1;
        Pieces suffixes2;
        Pieces range;
        bool hasDot = true;
        bool hasComma = false;
    };

    bool ignoresCase = false;
    bool foldsComments = false;
    bool foldsEmptyLines = false;
    UserLanguage::LinePlace linePlace = UserLanguage::Anywhere;
    Pair comment;
    Pair lineComment;
    std::array<Pair, UserLanguage::delimiters> delimiters;
    Pieces operators1;
    std::bitset<256> operatorStarts;
    FoldingPieces code1;
    Words operators2;
    FoldingWords code2;
    FoldingWords inComment;
    std::array<Words, UserLanguage::groups> keywords;
    Numbers numbers;
    std::array<int, user_style::count> nesting{};
    // The first bytes of what ends a keyword of several words, and of what ends a number in plain text.
    std::bitset<256> phraseEnds;
    std::bitset<256> numberEnds;

    // A text as the rules have it.
    std::string folded(std::string_view text) const;
};

} // namespace chrono_text
