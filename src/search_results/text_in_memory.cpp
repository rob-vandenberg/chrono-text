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

#include "search_results/text_in_memory.h"

#include "search/regular_expression.h"

// The text library itself, without a window: its document searches by the same rules as the text areas.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <forward_list>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <ScintillaTypes.h>

#include <ILoader.h>

#include <ILexer.h>

#include <Debugging.h>

#include <CharacterType.h>

#include <CharacterCategoryMap.h>

#include <Position.h>

#include <SplitVector.h>

#include <Partitioning.h>

#include <RunStyles.h>

#include <CellBuffer.h>

#include <CharClassify.h>

#include <Decoration.h>

#include <CaseFolder.h>

#include <Document.h>

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_in_memory.cpp 0.2.72

// --- Version history ----------------------------------------------------
// v0.2.72: Initial release

namespace chrono_text {

using text_search::Position;
using text_search::Range;

struct TextInMemory::Searched {
    struct Release {
        void operator()(Scintilla::Internal::Document *document) const { document->Release(); }
    };
    std::unique_ptr<Scintilla::Internal::Document, Release> document;
    std::unique_ptr<Scintilla::Internal::CaseFolder> folder;
};

TextInMemory::TextInMemory(QByteArray text, QByteArray wordCharacters)
    : m_text(std::move(text))
    , m_wordCharacters(std::move(wordCharacters))
    , m_searched(std::make_unique<Searched>())
{
    // Here and not in another thread: the first one fills the tables that all of them share.
    m_searched->folder = std::make_unique<Scintilla::Internal::CaseFolderUnicode>();
}

TextInMemory::~TextInMemory() = default;

void TextInMemory::findAll(const text_search::Query &query, const std::vector<Range> &ranges, const std::function<bool(const Range &)> &take,
                           const std::atomic_bool *isUnwanted)
{
    bool goesOn = true;
    const auto takeOne = [&](const Range &match) { return goesOn = take(match); };
    for (const Range &range : ranges) {
        if (!goesOn || (isUnwanted != nullptr && *isUnwanted))
            return;
        if (query.expression == nullptr) {
            findPlain(query, range, takeOne, isUnwanted);
            continue;
        }
        const text_search::TextPart whole{m_text.constData(), {0, m_text.size()}, m_text.size()};
        Position from = range.start;
        bool mayBeEmpty = true;
        while (const auto match = query.expression->find(whole, {from, range.end}, {.mayBeEmptyAtStart = mayBeEmpty, .until = {}}, nullptr, isUnwanted)) {
            if ((isUnwanted != nullptr && *isUnwanted) || !takeOne(match->range))
                return;
            from = match->range.end;
            mayBeEmpty = false;
        }
    }
}

void TextInMemory::findPlain(const text_search::Query &query, const Range &range, const std::function<bool(const Range &)> &take,
                             const std::atomic_bool *isUnwanted)
{
    if (m_searched->document == nullptr) {
        auto *document = new Scintilla::Internal::Document(Scintilla::DocumentOption::StylesNone);
        document->AddRef();
        m_searched->document.reset(document);
        document->SetUndoCollection(false);
        document->SetDBCSCodePage(SC_CP_UTF8);
        document->SetCaseFolder(std::move(m_searched->folder));
        document->SetDefaultCharClasses(false);
        document->SetCharClasses(reinterpret_cast<const unsigned char *>(m_wordCharacters.constData()), Scintilla::Internal::CharacterClass::word);
        document->InsertString(0, m_text.constData(), m_text.size());
    }
    constexpr Position pieceSize = 1 << 20;  // bytes searched before it looks whether it is still wanted
    Position from = range.start;
    while (from < range.end) {
        if (isUnwanted != nullptr && *isUnwanted)
            return;
        // A match belongs to the piece it starts in, and may go on behind it.
        const Position pieceEnd = std::min(from + pieceSize, range.end);
        const Position searchEnd = std::min(pieceEnd + query.longestMatch(), range.end);
        while (from < pieceEnd) {
            Position length = query.text.size();
            const Position start = m_searched->document->FindText(from, searchEnd, query.text.constData(), static_cast<Scintilla::FindOption>(query.flags), &length);
            if (start < 0 || start >= pieceEnd) {
                from = pieceEnd;
                break;
            }
            from = start + std::max<Position>(length, 1);
            if (!take({start, start + length}))
                return;
        }
    }
}

QByteArray wordCharactersOf(ScintillaEditBase *area)
{
    QByteArray characters(static_cast<qsizetype>(area->send(SCI_GETWORDCHARS)), '\0');
    area->send(SCI_GETWORDCHARS, 0, reinterpret_cast<Scintilla::sptr_t>(characters.data()));
    return characters;
}

} // namespace chrono_text
