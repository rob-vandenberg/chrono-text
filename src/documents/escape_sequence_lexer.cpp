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

#include "documents/escape_sequence_lexer.h"

#include <ILexer.h>
#include <SciLexer.h>

#include <cstring>
#include <string>

// --- Version ------------------------------------------------------------
// escape_sequence_lexer.cpp 1.2.155

// --- Version history ----------------------------------------------------
// v1.2.155: Initial release

namespace chrono_text::escape_sequence_lexer {

namespace {

using Scintilla::IDocument;
using Scintilla::ILexer5;

class PlainLinesLexer final : public ILexer5
{
public:
    explicit PlainLinesLexer(ILexer5 *lexer) : m_lexer(lexer) {}

    void SCI_METHOD Lex(Sci_PositionU start, Sci_Position length, int style, IDocument *text) override;
    void SCI_METHOD Release() override
    {
        m_lexer->Release();
        delete this;
    }

    // All the rest is that of the lexer inside.
    int SCI_METHOD Version() const override { return m_lexer->Version(); }
    const char *SCI_METHOD PropertyNames() override { return m_lexer->PropertyNames(); }
    int SCI_METHOD PropertyType(const char *name) override { return m_lexer->PropertyType(name); }
    const char *SCI_METHOD DescribeProperty(const char *name) override { return m_lexer->DescribeProperty(name); }
    Sci_Position SCI_METHOD PropertySet(const char *key, const char *value) override { return m_lexer->PropertySet(key, value); }
    const char *SCI_METHOD DescribeWordListSets() override { return m_lexer->DescribeWordListSets(); }
    Sci_Position SCI_METHOD WordListSet(int number, const char *words) override { return m_lexer->WordListSet(number, words); }
    void SCI_METHOD Fold(Sci_PositionU start, Sci_Position length, int style, IDocument *text) override { m_lexer->Fold(start, length, style, text); }
    void *SCI_METHOD PrivateCall(int operation, void *pointer) override { return m_lexer->PrivateCall(operation, pointer); }
    int SCI_METHOD LineEndTypesSupported() override { return m_lexer->LineEndTypesSupported(); }
    int SCI_METHOD AllocateSubStyles(int base, int count) override { return m_lexer->AllocateSubStyles(base, count); }
    int SCI_METHOD SubStylesStart(int base) override { return m_lexer->SubStylesStart(base); }
    int SCI_METHOD SubStylesLength(int base) override { return m_lexer->SubStylesLength(base); }
    int SCI_METHOD StyleFromSubStyle(int style) override { return m_lexer->StyleFromSubStyle(style); }
    int SCI_METHOD PrimaryStyleFromStyle(int style) override { return m_lexer->PrimaryStyleFromStyle(style); }
    void SCI_METHOD FreeSubStyles() override { m_lexer->FreeSubStyles(); }
    void SCI_METHOD SetIdentifiers(int style, const char *words) override { m_lexer->SetIdentifiers(style, words); }
    int SCI_METHOD DistanceToSecondaryStyles() override { return m_lexer->DistanceToSecondaryStyles(); }
    const char *SCI_METHOD GetSubStyleBases() override { return m_lexer->GetSubStyleBases(); }
    int SCI_METHOD NamedStyles() override { return m_lexer->NamedStyles(); }
    const char *SCI_METHOD NameOfStyle(int style) override { return m_lexer->NameOfStyle(style); }
    const char *SCI_METHOD TagsOfStyle(int style) override { return m_lexer->TagsOfStyle(style); }
    const char *SCI_METHOD DescriptionOfStyle(int style) override { return m_lexer->DescriptionOfStyle(style); }
    const char *SCI_METHOD GetName() override { return m_lexer->GetName(); }
    int SCI_METHOD GetIdentifier() override { return m_lexer->GetIdentifier(); }
    const char *SCI_METHOD PropertyGet(const char *key) override { return m_lexer->PropertyGet(key); }

private:
    ILexer5 *m_lexer;
};

// Asked the way the lexer inside does: up to a null character.
bool hasSequence(const IDocument *text, Sci_Position from, Sci_Position to, std::string &line)
{
    line.resize(static_cast<std::size_t>(to - from));
    text->GetCharRange(line.data(), from, to - from);
    return std::strstr(line.c_str(), "\033[") != nullptr;
}

void PlainLinesLexer::Lex(Sci_PositionU start, Sci_Position length, int style, IDocument *text)
{
    const Sci_Position end = static_cast<Sci_Position>(start) + length;
    Sci_Position line = text->LineFromPosition(static_cast<Sci_Position>(start));
    Sci_Position from = text->LineStart(line);
    std::string read;
    // Lines of the same kind, one below the other, go together.
    while (from < end) {
        Sci_Position to = text->LineStart(++line);
        const bool isColored = hasSequence(text, from, to, read);
        while (to < end) {
            const Sci_Position next = text->LineStart(line + 1);
            if (hasSequence(text, to, next, read) != isColored)
                break;
            to = next;
            ++line;
        }
        if (isColored) {
            m_lexer->Lex(static_cast<Sci_PositionU>(from), to - from, style, text);
        } else {
            text->StartStyling(from);
            text->SetStyleFor(to - from, SCE_ESCSEQ_DEFAULT);
        }
        from = to;
    }
}

} // namespace

ILexer5 *around(ILexer5 *lexer)
{
    return lexer == nullptr ? nullptr : new PlainLinesLexer(lexer);
}

} // namespace chrono_text::escape_sequence_lexer
