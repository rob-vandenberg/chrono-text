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


#include "documents/derived_styles.h"

#include <algorithm>


// --- Version ------------------------------------------------------------
// derived_styles.cpp 1.2.154

// --- Version history ----------------------------------------------------
// v1.2.154: The fonts of these languages, for a theme with layers
// v0.1.65: Initial release

namespace chrono_text {

namespace {

constexpr int boldBit = 1;
constexpr int italicBit = 2;

// A style of a derived language, and the one whose look it gets.
struct Derived {
    int id;
    const char *name;
    const char *fromLanguage;
    int fromStyle;
    int moreFontStyle;
    const char *keywordClass;
};

struct DerivedLanguage {
    QString name;
    QString description;
    std::vector<Derived> styles;
};

const std::vector<DerivedLanguage> &languagesToDerive()
{
    static const std::vector<DerivedLanguage> table{
        {QStringLiteral("dart"), QStringLiteral("Dart"), {
            {0, "DEFAULT", "cpp", 11, 0, ""},
            {1, "COMMENT LINE", "cpp", 2, 0, ""},
            {2, "COMMENT LINE DOC", "cpp", 15, 0, ""},
            {3, "COMMENT", "cpp", 1, 0, ""},
            {4, "COMMENT DOC", "cpp", 3, 0, ""},
            {5, "CHARACTER", "cpp", 6, 0, ""},
            {6, "STRING", "cpp", 6, 0, ""},
            {7, "TRIPLE", "cpp", 6, 0, ""},
            {8, "TRIPLE DOUBLE", "cpp", 6, 0, ""},
            {9, "RAW CHARACTER", "cpp", 20, 0, ""},
            {10, "RAW STRING", "cpp", 20, 0, ""},
            {11, "RAW TRIPLE", "cpp", 20, 0, ""},
            {12, "RAW TRIPLE DOUBLE", "cpp", 20, 0, ""},
            {13, "ESCAPE SEQUENCE", "json", 5, 0, ""},
            {14, "IDENTIFIER", "cpp", 11, 0, ""},
            {15, "IDENTIFIER IN STRING", "cpp", 11, 0, ""},
            {16, "OPERATOR", "cpp", 10, 0, ""},
            {17, "OPERATOR IN STRING", "cpp", 10, 0, ""},
            {18, "SYMBOL", "ruby", 14, 0, ""},
            {19, "SYMBOL OPERATOR", "ruby", 14, 0, ""},
            {20, "NUMBER", "cpp", 4, 0, ""},
            {21, "KEY", "json", 4, 0, ""},
            {22, "METADATA", "python", 15, 0, ""},
            {23, "INSTRUCTION WORD", "cpp", 5, 0, "instre1"},
            {24, "KEYWORD 2", "cpp", 5, 0, "instre2"},
            {25, "KEYWORD 3", "python", 14, 0, "type1"},
            {26, "TYPE WORD", "cpp", 16, 0, "type2"},
            {27, "STRING EOL", "json", 3, 0, ""},
        }},
        {QStringLiteral("fsharp"), QStringLiteral("F#"), {
            {0, "DEFAULT", "cpp", 11, 0, ""},
            {1, "INSTRUCTION WORD", "cpp", 5, 0, "instre1"},
            {2, "FUNCTIONS", "python", 14, 0, "instre2"},
            {3, "TYPE WORD", "cpp", 16, 0, "type1"},
            {4, "KEYWORD 4", "cpp", 16, 0, "type2"},
            {5, "KEYWORD 5", "cpp", 16, 0, "type3"},
            {6, "IDENTIFIER", "cpp", 11, 0, ""},
            {7, "QUOTED IDENTIFIER", "cpp", 11, 0, ""},
            {8, "COMMENT", "cpp", 1, 0, ""},
            {9, "COMMENT LINE", "cpp", 2, 0, ""},
            {10, "PREPROCESSOR", "cpp", 9, 0, ""},
            {11, "LINE NUMBER", "cpp", 9, 0, ""},
            {12, "OPERATOR", "cpp", 10, 0, ""},
            {13, "NUMBER", "cpp", 4, 0, ""},
            {14, "CHARACTER", "cpp", 7, 0, ""},
            {15, "STRING", "cpp", 6, 0, ""},
            {16, "VERBATIM", "cpp", 20, 0, ""},
            {17, "QUOTATION", "cpp", 13, 0, ""},
            {18, "ATTRIBUTE", "python", 20, 0, ""},
            {19, "FORMAT", "json", 5, 0, ""},
        }},
        {QStringLiteral("markdown"), QStringLiteral("Markdown"), {
            {0, "DEFAULT", "cpp", 11, 0, ""},
            {1, "LINE BEGIN", "cpp", 11, 0, ""},
            {2, "STRONG", "cpp", 11, boldBit, ""},
            {3, "STRONG 2", "cpp", 11, boldBit, ""},
            {4, "EMPHASIS", "cpp", 11, italicBit, ""},
            {5, "EMPHASIS 2", "cpp", 11, italicBit, ""},
            {6, "HEADER 1", "cpp", 5, boldBit, ""},
            {7, "HEADER 2", "cpp", 5, boldBit, ""},
            {8, "HEADER 3", "cpp", 5, boldBit, ""},
            {9, "HEADER 4", "cpp", 5, boldBit, ""},
            {10, "HEADER 5", "cpp", 5, boldBit, ""},
            {11, "HEADER 6", "cpp", 5, boldBit, ""},
            {12, "PRECHAR", "cpp", 11, 0, ""},
            {13, "UNORDERED LIST", "cpp", 10, 0, ""},
            {14, "ORDERED LIST", "cpp", 10, 0, ""},
            {15, "BLOCK QUOTE", "cpp", 1, 0, ""},
            {16, "STRIKEOUT", "cpp", 1, 0, ""},
            {17, "HORIZONTAL RULE", "cpp", 10, 0, ""},
            {18, "LINK", "html", 6, 0, ""},
            {19, "CODE", "cpp", 6, 0, ""},
            {20, "CODE 2", "cpp", 6, 0, ""},
            {21, "CODE BLOCK", "cpp", 6, 0, ""},
            {22, "FRONT MATTER MARK", "cpp", 10, 0, ""},
            {23, "FRONT MATTER", "cpp", 11, 0, ""},
            {24, "FRONT MATTER KEY", "yaml", 2, 0, ""},
        }},
        {QStringLiteral("zig"), QStringLiteral("Zig"), {
            {0, "DEFAULT", "cpp", 11, 0, ""},
            {1, "COMMENT LINE", "cpp", 2, 0, ""},
            {2, "COMMENT LINE DOC", "cpp", 15, 0, ""},
            {3, "COMMENT TOP DOC", "cpp", 15, 0, ""},
            {4, "NUMBER", "cpp", 4, 0, ""},
            {5, "OPERATOR", "cpp", 10, 0, ""},
            {6, "CHARACTER", "cpp", 7, 0, ""},
            {7, "STRING", "cpp", 6, 0, ""},
            {8, "MULTILINE STRING", "cpp", 20, 0, ""},
            {9, "ESCAPE SEQUENCE", "json", 5, 0, ""},
            {10, "IDENTIFIER", "cpp", 11, 0, ""},
            {11, "FUNCTION", "python", 9, 0, ""},
            {12, "BUILTINS", "python", 14, 0, ""},
            {13, "INSTRUCTION WORD", "cpp", 5, 0, "instre1"},
            {14, "KEYWORD 2", "cpp", 5, 0, "instre2"},
            {15, "KEYWORD 3", "cpp", 16, 0, "type1"},
            {16, "TYPE WORD", "cpp", 16, 0, "type2"},
            {17, "QUOTED IDENTIFIER", "cpp", 11, 0, ""},
            {18, "STRING EOL", "json", 3, 0, ""},
        }},
    };
    return table;
}

LexerTheme derived(const TextTheme &theme, const DerivedLanguage &language)
{
    LexerTheme result;
    result.name = language.name;
    result.description = language.description;
    result.isDerived = true;
    // For a theme without the other language either: the look of normal text.
    ThemeStyle normal;
    if (const ThemeStyle *base = theme.global(QStringLiteral("Default Style"))) {
        normal.writtenForeground = base->writtenForeground;
        normal.writtenBackground = base->writtenBackground;
        normal.countColours();
    }
    for (const Derived &each : language.styles) {
        ThemeStyle style = normal;
        if (const LexerTheme *from = theme.lexer(QString::fromLatin1(each.fromLanguage))) {
            const auto found = std::find_if(from->styles.begin(), from->styles.end(), [&each](const ThemeStyle &one) { return one.id == each.fromStyle; });
            if (found != from->styles.end())
                style = *found;
        }
        style.id = each.id;
        style.name = QString::fromLatin1(each.name);
        style.hasFont = true;
        style.keywordClass = QString::fromLatin1(each.keywordClass);
        style.extraWords.clear();
        if (each.moreFontStyle != 0)
            style.fontStyle = style.fontStyle.value_or(0) | each.moreFontStyle;
        result.styles.push_back(std::move(style));
    }
    return result;
}

} // namespace

namespace derived_styles {

void add(TextTheme &theme)
{
    for (const DerivedLanguage &language : languagesToDerive()) {
        if (theme.lexer(language.name) == nullptr)
            theme.lexers.push_back(derived(theme, language));
    }
}

void follow(TextTheme &theme, const TextTheme &start, const QString &changedLanguage)
{
    for (const DerivedLanguage &language : languagesToDerive()) {
        const LexerTheme *first = start.lexer(language.name);
        const auto found = std::find_if(theme.lexers.begin(), theme.lexers.end(), [&language](const LexerTheme &each) { return each.name == language.name; });
        if (first == nullptr || !first->isDerived || found == theme.lexers.end())
            continue;  // the file of the theme has it
        LexerTheme fresh = derived(theme, language);
        if (found->isDerived && found->name != changedLanguage)
            *found = std::move(fresh);
        else
            found->isDerived = found->styles == fresh.styles;
    }
}

bool has(const QString &language)
{
    return std::any_of(languagesToDerive().begin(), languagesToDerive().end(), [&language](const DerivedLanguage &each) { return each.name == language; });
}

void giveFonts(TextTheme &theme)
{
    for (const DerivedLanguage &language : languagesToDerive()) {
        const auto lexer = std::find_if(theme.lexers.begin(), theme.lexers.end(), [&language](const LexerTheme &each) { return each.name == language.name; });
        if (lexer == theme.lexers.end())
            continue;
        const LexerTheme matching = derived(theme, language);
        for (ThemeStyle &style : lexer->styles) {
            const auto from = std::find_if(matching.styles.begin(), matching.styles.end(), [&style](const ThemeStyle &each) { return each.id == style.id; });
            if (from == matching.styles.end())
                continue;
            if (style.fontName.isEmpty())
                style.fontName = from->fontName;
            if (!style.fontSize)
                style.fontSize = from->fontSize;
            if (!style.fontStyle)
                style.fontStyle = from->fontStyle;
        }
    }
}

} // namespace derived_styles

} // namespace chrono_text
