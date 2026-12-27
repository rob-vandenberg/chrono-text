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


#include "user_languages/user_language_lexer.h"

#include "user_languages/language_scanner.h"

#include <ILexer.h>
#include <Scintilla.h>

#include <algorithm>
#include <string>

// --- Version ------------------------------------------------------------
// user_language_lexer.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text::user_language_lexer {

namespace {

using Scintilla::IDocument;
using Scintilla::ILexer5;

constexpr int commentBit = 1;  // of the state of a line: it is nothing but comment; the state of the scanner is in the others
constexpr int nextLevelShift = 16;
constexpr Sci_Position firstMargin = 1 << 12;

class UserLanguageLexer final : public ILexer5
{
public:
    explicit UserLanguageLexer(std::shared_ptr<const LanguageRules> rules) : m_rules(std::move(rules)) {}

    void SCI_METHOD Lex(Sci_PositionU start, Sci_Position length, int style, IDocument *text) override;
    void SCI_METHOD Fold(Sci_PositionU, Sci_Position, int, IDocument *) override {}  // Lex does it
    void SCI_METHOD Release() override { delete this; }

    const char *SCI_METHOD TagsOfStyle(int style) override
    {
        return style == user_style::comment || style == user_style::lineComment ? "comment" : style >= user_style::firstDelimiter && style < user_style::count ? "literal string" : "";
    }
    int SCI_METHOD NamedStyles() override { return user_style::whiteSpace + 1; }
    const char *SCI_METHOD GetName() override { return "user-language"; }

    // It has no properties, lists of words or sub-styles: everything is in the rules.
    int SCI_METHOD Version() const override { return Scintilla::lvRelease5; }
    const char *SCI_METHOD PropertyNames() override { return ""; }
    int SCI_METHOD PropertyType(const char *) override { return SC_TYPE_BOOLEAN; }
    const char *SCI_METHOD DescribeProperty(const char *) override { return ""; }
    Sci_Position SCI_METHOD PropertySet(const char *, const char *) override { return -1; }
    const char *SCI_METHOD PropertyGet(const char *) override { return ""; }
    const char *SCI_METHOD DescribeWordListSets() override { return ""; }
    Sci_Position SCI_METHOD WordListSet(int, const char *) override { return -1; }
    void *SCI_METHOD PrivateCall(int, void *) override { return nullptr; }
    int SCI_METHOD LineEndTypesSupported() override { return SC_LINE_END_TYPE_DEFAULT; }
    int SCI_METHOD AllocateSubStyles(int, int) override { return -1; }
    int SCI_METHOD SubStylesStart(int) override { return -1; }
    int SCI_METHOD SubStylesLength(int) override { return 0; }
    int SCI_METHOD StyleFromSubStyle(int style) override { return style; }
    int SCI_METHOD PrimaryStyleFromStyle(int style) override { return style; }
    void SCI_METHOD FreeSubStyles() override {}
    void SCI_METHOD SetIdentifiers(int, const char *) override {}
    int SCI_METHOD DistanceToSecondaryStyles() override { return 0; }
    const char *SCI_METHOD GetSubStyleBases() override { return ""; }
    const char *SCI_METHOD NameOfStyle(int) override { return ""; }
    const char *SCI_METHOD DescriptionOfStyle(int) override { return ""; }
    int SCI_METHOD GetIdentifier() override { return 0; }

private:
    ScannedText scan(IDocument *text, Sci_Position from, Sci_Position to, int state, int level);

    std::shared_ptr<const LanguageRules> m_rules;
    LanguageStates m_states;
    std::string m_text;
};

// Reads some more than it colors; when the scanner wanted to look behind that, again with more.
ScannedText UserLanguageLexer::scan(IDocument *text, Sci_Position from, Sci_Position to, int state, int level)
{
    for (Sci_Position margin = firstMargin;; margin *= 8) {
        const Sci_Position end = std::min(text->Length(), to + margin);
        m_text.resize(static_cast<std::size_t>(end - from));
        text->GetCharRange(m_text.data(), from, end - from);
        LanguageScanner scanner(*m_rules, m_states, m_text);
        ScannedText scanned = scanner.scan(0, static_cast<std::size_t>(to - from), state, level);
        if (end == text->Length() || !scanner.hasLookedBehind())
            return scanned;
    }
}

void UserLanguageLexer::Lex(Sci_PositionU start, Sci_Position length, int, IDocument *text)
{
    const auto isComment = [text](Sci_Position line) { return line >= 0 && (text->GetLineState(line) & commentBit) != 0; };
    const Sci_Position end = static_cast<Sci_Position>(start) + length;
    Sci_Position line = text->LineFromPosition(static_cast<Sci_Position>(start));
    const auto stateOf = [text](Sci_Position each) { return text->GetLineState(each) >> 1; };
    while (line > 0 && stateOf(line) == LanguageStates::unknown)
        --line;
    const Sci_Position from = text->LineStart(line);
    // To the end of the last line, and the line below it: that says whether a comment there can be folded.
    const Sci_Position lines = text->LineFromPosition(text->Length()) + 1;
    // At the end of the text that is the last one, also when it is empty.
    const Sci_Position last = text->LineFromPosition(end == text->Length() ? end : std::max(end - 1, from));
    const Sci_Position to = last + 2 < lines ? text->LineStart(last + 2) : text->Length();
    const int level = line > 0 ? static_cast<short>(text->GetLevel(line - 1) >> nextLevelShift) : 0;
    const ScannedText scanned = scan(text, from, to, line > 0 ? stateOf(line) : LanguageStates::plain, level);

    text->StartStyling(from);
    text->SetStyles(std::min(end - from, static_cast<Sci_Position>(scanned.styles.size())), scanned.styles.data());

    const auto count = static_cast<Sci_Position>(scanned.lines.size());
    const auto isOnlyComment = [&](Sci_Position index) {
        if (index < 0)
            return isComment(line + index);
        if (!m_rules->foldsComments || index >= count)
            return false;
        const ScannedLine &one = scanned.lines[static_cast<std::size_t>(index)];
        return one.kind == ScannedLine::Kind::Comment && !one.hasFolding;
    };
    const auto isFirstOfComments = [&](Sci_Position index) { return isOnlyComment(index) && !isOnlyComment(index - 1) && isOnlyComment(index + 1); };
    if (line > 0 && isOnlyComment(-1) && !isOnlyComment(-2)) {
        // What is below it now decides whether it can be folded.
        const int before = text->GetLevel(line - 1);
        if (const int now = isOnlyComment(0) ? before | SC_FOLDLEVELHEADERFLAG : before & ~SC_FOLDLEVELHEADERFLAG; now != before)
            text->SetLevel(line - 1, now);
    }
    for (Sci_Position index = 0; index < count && line + index <= last + 1; ++index) {
        const ScannedLine &one = scanned.lines[static_cast<std::size_t>(index)];
        text->SetLineState(line + index, (one.state << 1) | (isOnlyComment(index) ? commentBit : 0));
        if (line + index > last)
            break;  // is the start of what comes next
        int flags = one.isFoldable || isFirstOfComments(index) ? SC_FOLDLEVELHEADERFLAG : 0;
        if (m_rules->foldsEmptyLines && one.kind == ScannedLine::Kind::Empty)
            flags |= SC_FOLDLEVELWHITEFLAG;
        const int shown = std::clamp(SC_FOLDLEVELBASE + one.level + (isOnlyComment(index) && isOnlyComment(index - 1) ? 1 : 0), 0, SC_FOLDLEVELNUMBERMASK);
        text->SetLevel(line + index, shown | flags | static_cast<int>(static_cast<unsigned>(one.nextLevel) << nextLevelShift));
    }
}

} // namespace

ILexer5 *make(std::shared_ptr<const LanguageRules> rules)
{
    return new UserLanguageLexer(std::move(rules));
}

} // namespace chrono_text::user_language_lexer
