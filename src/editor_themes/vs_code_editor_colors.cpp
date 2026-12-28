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

#include "editor_themes/vs_code_editor_colors.h"

#include "chrono/look/contrast.h"
#include "chrono/vs_code_themes/vs_code_colours.h"
#include "chrono/vs_code_themes/vs_code_theme.h"
#include "chrono_library.h"
#include "editor_themes/layered_theme.h"
#include "editor_themes/own_parts.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_parts.h"
#include "editor_themes/vs_code_editor_table.h"

#include <algorithm>
#include <array>
#include <map>
#include <utility>

// --- Version ------------------------------------------------------------
// vs_code_editor_colors.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Initial release

namespace chrono_text {

namespace {

const QString normalText = QStringLiteral("Default Style");
const QString textColor = QStringLiteral("editor.foreground");
const QString backgroundColor = QStringLiteral("editor.background");
const QString currentLine = QStringLiteral("Current line background colour");
const QString currentLineBackground = QStringLiteral("editor.lineHighlightBackground");
const QString scopeWord = QStringLiteral("scope ");
constexpr double leastContrast = 3;

constexpr int markStrength = 100;  // of 255: the marks lie over the text with this opacity
constexpr double opaque = 255;

bool isSelectedText(const vs_code_editor_table::EditorColor &color)
{
    return color.isText && color.part == QLatin1String("Selected text colour");
}

// Marks that lie over the text.
bool isMark(const QString &part)
{
    static const QStringList marks{QStringLiteral("Smart Highlighting"), QStringLiteral("Tags match highlighting"), QStringLiteral("Tags attribute"),
                                   QStringLiteral("Find Mark Style"), QStringLiteral("Find matches highlight all")};
    return marks.contains(part);
}

// The scopes that have a standard color. An import takes the first one that the theme has a color for; an export writes them all. The scope closest to the
// text stands first, because VS Code lets it win; a row for "keyword" counts for "keyword.control" too, when that has none of its own.
const std::vector<std::pair<StandardColor, QStringList>> &standardScopes()
{
    using enum StandardColor;
    static const std::vector<std::pair<StandardColor, QStringList>> table{
        {Comments, {QStringLiteral("comment.line"), QStringLiteral("comment"), QStringLiteral("punctuation.definition.comment")}},
        {DocumentationComments, {QStringLiteral("comment.block.documentation")}},
        {Keywords, {QStringLiteral("keyword.control"), QStringLiteral("keyword"), QStringLiteral("storage.modifier"), QStringLiteral("storage"), QStringLiteral("constant.language")}},
        {Types, {QStringLiteral("storage.type"), QStringLiteral("support.type")}},
        {Numbers, {QStringLiteral("constant.numeric")}},
        {Strings, {QStringLiteral("string.quoted.double"), QStringLiteral("string")}},
        {Characters, {QStringLiteral("string.quoted.single")}},
        {EscapeSequences, {QStringLiteral("constant.character.escape")}},
        {RegularExpressions, {QStringLiteral("string.regexp"), QStringLiteral("constant.regexp")}},
        {Operators, {QStringLiteral("keyword.operator")}},
        {Functions, {QStringLiteral("entity.name.function"), QStringLiteral("support.function")}},
        {Classes, {QStringLiteral("entity.name.type.class"), QStringLiteral("entity.name.type"), QStringLiteral("entity.name.class"), QStringLiteral("support.class")}},
        {Variables, {QStringLiteral("variable")}},
        {Labels, {QStringLiteral("entity.name.label")}},
        {Preprocessor, {QStringLiteral("keyword.control.directive"), QStringLiteral("meta.preprocessor")}},
        {Tags, {QStringLiteral("entity.name.tag")}},
        {Attributes, {QStringLiteral("entity.other.attribute-name")}},
        {Headings, {QStringLiteral("entity.name.section"), QStringLiteral("markup.heading")}},
        {Errors, {QStringLiteral("invalid")}},
    };
    return table;
}

// The scopes to ask in an import: also the one around it, which an export leaves alone because it belongs to another standard color.
QStringList askedScopes(StandardColor standard, QStringList scopes)
{
    if (standard == StandardColor::EscapeSequences)
        scopes += {QStringLiteral("string.quoted.double"), QStringLiteral("string")};
    return scopes;
}

// What a scope has at its end for each language. One without a name of its own there has that of this program, so that an export can be imported again.
const std::vector<std::pair<QString, QString>> &languageEndings()
{
    static const std::vector<std::pair<QString, QString>> table = [] {
        std::vector<std::pair<QString, QString>> found{{QStringLiteral("bash"), QStringLiteral("shell")},       {QStringLiteral("batch"), QStringLiteral("batchfile")},
                                                       {QStringLiteral("coffeescript"), QStringLiteral("coffee")}, {QStringLiteral("javascript.js"), QStringLiteral("js")},
                                                       {QStringLiteral("javascript"), QStringLiteral("js")},     {QStringLiteral("typescript"), QStringLiteral("ts")}};
        for (const theme_parts::Language &language : theme_parts::languages()) {
            if (std::none_of(found.begin(), found.end(), [&language](const auto &each) { return each.first == language.name; }))
                found.emplace_back(language.name, language.name);
        }
        return found;
    }();
    return table;
}

// Whether `scope` is this scope or one inside it: "string" has "string.regexp".
bool holds(QStringView selector, QStringView scope)
{
    return scope == selector || (scope.startsWith(selector) && scope.at(selector.size()) == QLatin1Char('.'));
}

struct Look {
    std::optional<QColor> text;
    std::optional<int> style;
    bool isOfLanguage = false;  // a row for this language alone gave some of it
};

// What the rows give to a text with this scope: for each value the row that names the scope the most precisely, and of those the last. `ending`: of the
// language that it is in; empty for no language, and then rows for one language don't count.
Look lookOf(const VsCodeTheme &theme, const QString &scope, const QString &ending = {})
{
    Look look;
    std::pair<qsizetype, qsizetype> textRank{-1, -1};
    std::pair<qsizetype, qsizetype> styleRank{-1, -1};
    const auto isOutside = [&ending](const QString &outer) {
        return !ending.isEmpty()
               && (holds(QStringLiteral("source.") + ending, outer) || holds(QStringLiteral("text.") + ending, outer) || holds(QStringLiteral("text.html.") + ending, outer));
    };
    for (const VsCodeTokenRow &row : theme.rows) {
        for (const QString &selector : row.scopes) {
            if (!holds(QStringView(selector).sliced(selector.lastIndexOf(QLatin1Char(' ')) + 1), scope))
                continue;
            const QStringList levels = selector.split(QLatin1Char(' '));
            // One that leaves something out, or needs what is next to it, is not for every text with the scope.
            if (levels.contains(QStringLiteral("-")) || levels.contains(QStringLiteral(">"))
                || !std::all_of(levels.begin(), levels.end() - 1, isOutside))
                continue;
            const std::pair<qsizetype, qsizetype> rank{levels.constLast().count(QLatin1Char('.')) + 1, levels.size()};
            const bool isOfLanguage = !ending.isEmpty() && (levels.size() > 1 || levels.constLast() == scope);
            const auto take = [&](auto &value, const auto &given, std::pair<qsizetype, qsizetype> &before) {
                if (!given || rank < before)
                    return;
                value = given;
                before = rank;
                look.isOfLanguage = look.isOfLanguage || isOfLanguage;
            };
            take(look.text, row.text, textRank);
            take(look.style, row.style, styleRank);
        }
    }
    return look;
}

Look standardLook(const VsCodeTheme &theme, const QStringList &scopes)
{
    // A row with only bold or italic leaves the color to the scopes after it.
    Look found;
    for (const QString &scope : scopes) {
        const Look look = lookOf(theme, scope);
        if (!found.style)
            found.style = look.style;
        found.text = look.text;
        if (found.text)
            break;
    }
    return found;
}

std::optional<QColor> plain(const std::optional<QColor> &color, const QColor &behind)
{
    return color ? std::optional(vs_code_theme::over(*color, behind)) : std::nullopt;
}

// VS Code draws no frame of its own around the current line when the theme gives that line a background.
bool isOnlyByDefaultBesideABackground(const VsCodeTheme &theme, const vs_code_editor_table::EditorColor &border)
{
    return border.part == currentLine && theme.colors.contains(currentLineBackground) && !theme.colors.contains(border.names.constFirst());
}

// The backgrounds of added and removed lines. VS Code can have a color for the whole line and one for its text; one that can't be seen marks nothing.
std::optional<QColor> comparedColor(const VsCodeColours &colors, const vs_code_editor_table::EditorColor &each)
{
    for (const QString &name : each.names) {
        if (const std::optional<QColor> color = colors.color(name); color && color->alpha() > 0)
            return color;
    }
    return std::nullopt;
}

// The color of a mark that looks like this one when it lies over the background with the strength of a mark.
QColor asMark(const QColor &color, const QColor &behind)
{
    const auto part = [&color](int above, int below) { return std::clamp(below + qRound((above - below) * color.alphaF() * opaque / markStrength), 0, 255); };
    return {part(color.red(), behind.red()), part(color.green(), behind.green()), part(color.blue(), behind.blue())};
}

// A see-through color that looks like this one over the background: what VS Code draws below it, such as selected text, stays visible.
QColor seeThrough(const QColor &color, const QColor &behind)
{
    for (int alpha = markStrength; alpha < static_cast<int>(opaque); ++alpha) {
        const auto part = [alpha](int shown, int below) { return qRound(below + (shown - below) * opaque / alpha); };
        const std::array<int, 3> parts{part(color.red(), behind.red()), part(color.green(), behind.green()), part(color.blue(), behind.blue())};
        const auto [least, most] = std::minmax_element(parts.begin(), parts.end());
        if (*least >= 0 && *most <= static_cast<int>(opaque))
            return {parts[0], parts[1], parts[2], alpha};
    }
    return color;
}

bool isComparedLine(const QString &part)
{
    return part == own_parts::compareAdded || part == own_parts::compareRemoved;
}

// Gives the parts of the language that have this standard color a look of their own.
void give(LanguageValues &values, const theme_parts::Language &language, StandardColor standard, const PartValues &own)
{
    for (const theme_parts::Part &part : language.parts) {
        if (part.standard != standard)
            continue;
        PartValues &one = values.parts[part.number];
        if (own.text)
            one.text = own.text;
        if (own.style)
            one.style = own.style;
    }
}

// The parts of languages without a standard color: the colors of a terminal, of what was added and deleted, and of the search results. Every one that the
// program's root theme has a color for gets one here.
void addWithoutStandard(LayeredTheme &result, const VsCodeTheme &theme, const QColor &behind, const QColor &letters)
{
    const VsCodeColours colors(theme);
    for (const auto &[language, values] : layered_theme::root(theme.isDark()).languages) {
        for (const auto &[number, part] : values.parts) {
            if (!part.text && !part.background)
                continue;
            PartValues &own = result.languages[language].parts[number];
            own.text = letters;
            own.background = behind;
        }
    }
    for (const vs_code_editor_table::LanguageColor &row : vs_code_editor_table::languageColors()) {
        const auto colorOf = [&](const QString &name) {
            if (name.isEmpty())
                return std::optional<QColor>();
            return plain(name.startsWith(scopeWord) ? lookOf(theme, name.mid(scopeWord.size())).text : colors.color(name), behind);
        };
        PartValues &own = result.languages[row.language].parts[row.part];
        own.background = colorOf(row.background).value_or(behind);
        own.text = colorOf(row.text).value_or(letters);
        // As the terminal of VS Code, that keeps its colors apart from its own background.
        if (row.background.isEmpty() && row.text.startsWith(QLatin1String("terminal.")))
            own.text = chrono::readable(*own.text, {behind}, leastContrast);
    }
}

// Some languages take bold and italic from another one (derived_styles.h). What the file doesn't name is off, as in VS Code.
void switchOffTakenStyles(LayeredTheme &result)
{
    const TextTheme shown = layered_theme::complete(result);
    for (const theme_parts::Language &language : theme_parts::languages()) {
        const LexerTheme *lexer = shown.lexer(language.name);
        for (const ThemeStyle &style : lexer == nullptr ? std::vector<ThemeStyle>() : lexer->styles) {
            const theme_parts::Part *part = language.part(style.id);
            if (part == nullptr || part->standard == StandardColor::None || style.fontStyle.value_or(0) == 0)
                continue;
            if (std::optional<int> &own = result.languages[language.name].parts[style.id].style; !own)
                own = 0;
        }
    }
}

// What `addWithoutStandard` reads: the colors of a terminal and of what was added and deleted. More parts have one name, and the first of them is written.
void writeWithoutStandard(VsCodeTheme &result, const TextTheme &complete)
{
    const auto styleOf = [&complete](const vs_code_editor_table::LanguageColor &row) -> const ThemeStyle * {
        const LexerTheme *lexer = complete.lexer(row.language);
        if (lexer == nullptr)
            return nullptr;
        const auto style = std::find_if(lexer->styles.begin(), lexer->styles.end(), [&row](const ThemeStyle &each) { return each.id == row.part; });
        return style == lexer->styles.end() ? nullptr : &*style;
    };
    QStringList written;
    // A terminal has one color for a text and for a background. The one that is like the background of the theme is that of the background: as a text it
    // had to become another one to be read, and an import does that again.
    const QString likeBackground = complete.isDark ? QStringLiteral("terminal.ansiBlack") : QStringLiteral("terminal.ansiWhite");
    for (const vs_code_editor_table::LanguageColor &row : vs_code_editor_table::languageColors()) {
        if (!row.text.isEmpty() || row.background != likeBackground || written.contains(likeBackground))
            continue;
        if (const ThemeStyle *style = styleOf(row); style != nullptr && style->background) {
            written += likeBackground;
            result.colors[likeBackground] = *style->background;
        }
    }
    for (const vs_code_editor_table::LanguageColor &row : vs_code_editor_table::languageColors()) {
        const bool isScope = row.text.startsWith(scopeWord);
        const QString name = isScope ? row.text.mid(scopeWord.size()) : row.text;
        // Beside a background the text has another color; and the other names belong to a standard color or a part of the text area.
        if (!row.background.isEmpty() || written.contains(name) || !name.startsWith(isScope ? QLatin1String("markup.") : QLatin1String("terminal.")))
            continue;
        const ThemeStyle *style = styleOf(row);
        if (style == nullptr)
            continue;
        written += name;
        const QColor color = style->foreground.value_or(complete.normalText());
        if (isScope)
            result.rows.push_back({{name}, color, {}});
        else
            result.colors[name] = color;
    }
}

// What most of these have.
template <typename Value>
Value mostOf(const std::vector<Value> &values)
{
    Value found{};
    std::ptrdiff_t most = 0;
    for (const Value &each : values) {
        if (const std::ptrdiff_t count = std::count(values.begin(), values.end(), each); count > most) {
            most = count;
            found = each;
        }
    }
    return found;
}

struct PartLook {
    std::optional<QColor> text;
    int style = 0;

    bool operator==(const PartLook &) const = default;
};

VsCodeTokenRow rowOf(const QStringList &scopes, const PartLook &look)
{
    return {scopes, look.text, look.style};
}

} // namespace

namespace vs_code_editor_colors {

bool areIn(const VsCodeTheme &theme)
{
    const auto isNamed = [&theme](const vs_code_editor_table::EditorColor &each) {
        return std::any_of(each.names.begin(), each.names.end(), [&theme](const QString &given) {
            const QString name = given.section(QLatin1Char(' '), -1);
            return vs_code_theme::isOfTextArea(name) && theme.colors.contains(name);
        });
    };
    return !theme.rows.empty() || std::any_of(vs_code_editor_table::editorColors().begin(), vs_code_editor_table::editorColors().end(), isNamed);
}

LayeredTheme from(const VsCodeTheme &theme)
{
    LayeredTheme result;
    result.isDark = theme.isDark();
    // A row without a scope counts for every text, below the color with a name.
    VsCodeTheme given = theme;
    for (const VsCodeTokenRow &row : theme.rows) {
        if (row.scopes.isEmpty() && row.text && !theme.colors.contains(textColor))
            given.colors[textColor] = *row.text;
    }
    const VsCodeColours colors(given);
    const QColor ofVsCode = VsCodeColours(VsCodeTheme{.kind = theme.kind, .colors = {}, .rows = {}}).color(backgroundColor).value_or(layered_theme::root(theme.isDark()).general.at(normalText).background.value());
    const QColor behind = vs_code_theme::over(colors.color(backgroundColor).value_or(ofVsCode), ofVsCode);
    const QColor letters = plain(colors.color(textColor), behind).value_or(layered_theme::root(theme.isDark()).general.at(normalText).text.value());
    for (const vs_code_editor_table::EditorColor &each : vs_code_editor_table::editorColors()) {
        if (isComparedLine(each.part)) {
            // Without one the line looks as in the program's own themes. The sign on it stays readable.
            if (const std::optional<QColor> color = comparedColor(colors, each)) {
                const QColor background = vs_code_theme::over(*color, behind);
                const QColor sign = layered_theme::root(theme.isDark()).general.at(each.part).text.value_or(letters);
                PartValues &own = result.general[each.part];
                own.text = chrono::readable(sign, {background}, leastContrast);
                own.background = background;
            }
            continue;
        }
        const std::optional<QColor> color = colors.first(each.names);
        PartValues &values = result.general[each.part];
        if (each.isBorder) {
            if (color && color->alpha() > 0 && !isOnlyByDefaultBesideABackground(given, each))
                values.border = plain(color, behind);
            continue;
        }
        const std::optional<QColor> shown = color && isMark(each.part) ? asMark(*color, behind) : plain(color, behind);
        if (each.isBackground)
            values.background = shown.value_or(behind);
        if (!each.isText)
            continue;
        values.text = shown;
        // Without a color of its own the text keeps that of what it is.
        if (isSelectedText(each))
            result.hasSelectionText = shown.has_value();
        else if (!shown)
            values.takenAway |= PartValues::Text;
    }
    for (const auto &[standard, ownScopes] : standardScopes()) {
        const QStringList scopes = askedScopes(standard, ownScopes);
        const Look look = standardLook(theme, scopes);
        // Without a row it is normal text.
        PartValues values;
        values.text = plain(look.text, behind).value_or(letters);
        if (const auto known = layered_theme::root(theme.isDark()).standard.find(standard); known != layered_theme::root(theme.isDark()).standard.end() && known->second.background)
            values.background = behind;
        result.standard[standard] = values;
        for (const theme_parts::Language &language : theme_parts::languages()) {
            // Bold, italic and underlined belong to the parts of the languages.
            PartValues own;
            if (look.style.value_or(0) != 0)
                own.style = look.style;
            const auto known = std::find_if(languageEndings().begin(), languageEndings().end(), [&language](const auto &each) { return each.first == language.name; });
            if (known != languageEndings().end()) {
                QString counting;  // the first scope that has a color in every language: after it only those that hold it can say more
                for (const QString &scope : scopes) {
                    if (!counting.isEmpty() && !holds(scope, counting))
                        break;
                    const Look there = lookOf(theme, scope + QLatin1Char('.') + known->second, known->second);
                    if (!there.isOfLanguage) {
                        if (counting.isEmpty() && there.text)
                            counting = scope;
                        continue;
                    }
                    if (const std::optional<QColor> text = plain(there.text, behind); text && text != values.text)
                        own.text = text;
                    if (there.style && there.style != look.style)
                        own.style = there.style;
                    break;
                }
            }
            if (!own.isEmpty()) {
                give(result.languages[language.name], language, standard, own);
                if (result.languages[language.name].isEmpty())
                    result.languages.erase(language.name);
            }
        }
    }
    addWithoutStandard(result, theme, behind, letters);
    switchOffTakenStyles(result);
    return result;
}

void addTo(VsCodeTheme &result, const LayeredTheme &theme)
{
    const TextTheme complete = layered_theme::complete(theme);
    result.kind = theme.isDark ? VsCodeKind::Dark : VsCodeKind::Light;
    QColor none = complete.normalBackground();
    none.setAlpha(0);
    for (const vs_code_editor_table::EditorColor &each : vs_code_editor_table::editorColors()) {
        const ThemeStyle *style = each.isImportOnly ? nullptr : complete.global(each.part);
        // Selected text keeps its colors unless the theme says otherwise.
        if (style == nullptr || (isSelectedText(each) && !complete.hasSelectionText))
            continue;
        const QString &name = each.names.constFirst();
        if (each.isBorder) {
            // One that can't be seen, where VS Code would draw a frame that the theme doesn't have.
            if (style->border)
                result.colors[name] = *style->border;
            else if (VsCodeColours(result).color(name) && !isOnlyByDefaultBesideABackground(result, each))
                result.colors[name] = none;
            continue;
        }
        std::optional<QColor> color = each.isBackground ? style->background : style->foreground;
        if (!color)
            continue;
        if (isMark(each.part))
            color->setAlpha(markStrength);
        if (isComparedLine(each.part))
            color = seeThrough(*color, complete.normalBackground());
        // More parts of this program can have one name: the first of them is written.
        result.colors.emplace(name, *color);
    }
    // The parts of a language with one standard color, as they look.
    const auto partsOf = [&complete](const theme_parts::Language &language, StandardColor standard) {
        std::vector<PartLook> looks;
        const LexerTheme *lexer = complete.lexer(language.name);
        for (const ThemeStyle &style : lexer == nullptr ? std::vector<ThemeStyle>() : lexer->styles) {
            if (const theme_parts::Part *part = language.part(style.id); part != nullptr && part->standard == standard)
                looks.push_back({style.foreground, style.fontStyle.value_or(0)});
        }
        return looks;
    };
    std::vector<VsCodeTokenRow> ofLanguages;
    for (const auto &[standard, scopes] : standardScopes()) {
        std::vector<int> styles;
        for (const theme_parts::Language &language : theme_parts::languages()) {
            for (const PartLook &look : partsOf(language, standard))
                styles.push_back(look.style);
        }
        PartLook general;
        general.style = mostOf(styles);
        if (const ThemeStyle *style = complete.global(standard_colors::nameOf(standard)); style != nullptr)
            general.text = style->foreground;
        // What is off looks like normal text.
        if (!general.text)
            general.text = complete.normalText();
        result.rows.push_back(rowOf(scopes, general));
        QStringList written;
        for (const auto &[name, ending] : languageEndings()) {
            const theme_parts::Language *language = theme_parts::language(name);
            if (language == nullptr || written.contains(ending))
                continue;
            written += ending;
            const std::vector<PartLook> looks = partsOf(*language, standard);
            if (looks.empty())
                continue;
            PartLook own = mostOf(looks);
            if (!own.text)
                own.text = complete.normalText();
            if (own == general)
                continue;
            QStringList ofLanguage;
            for (const QString &scope : scopes)
                ofLanguage += scope + QLatin1Char('.') + ending;
            ofLanguages.push_back(rowOf(ofLanguage, own));
        }
    }
    writeWithoutStandard(result, complete);
    result.rows.insert(result.rows.end(), ofLanguages.begin(), ofLanguages.end());
}

} // namespace vs_code_editor_colors

} // namespace chrono_text
