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

#include "documents/theme_file.h"

#include "documents/line_spacing.h"

#include <algorithm>
#include <map>
#include <tuple>
#include <vector>

// --- Version ------------------------------------------------------------
// theme_file.cpp 1.0.148

// --- Version history ----------------------------------------------------
// v1.0.148: Writes lineSpacing in place of lineHeight
// v0.2.114: Writes the height of the lines
// v0.2.99: Writes global styles that the file doesn't have yet
// v0.1.65: A language that the file doesn't have is added to it
// v0.1.58: Initial release

namespace chrono_text {

namespace {

using Values = std::vector<std::pair<QByteArray, QByteArray>>;  // attributes with their new values
using Key = std::tuple<QString, QString, int>;                  // the language (empty: global), the name and the number of a style

struct Attribute {
    QByteArray name;
    qsizetype start;  // of the value, behind the quote
    qsizetype end;
};

QByteArray written(const std::optional<QColor> &colour)
{
    return colour ? colour->name().mid(1).toUpper().toLatin1() : QByteArray();
}

// As XML in any encoding: signs outside ASCII by their number.
QByteArray written(const QString &text)
{
    QByteArray result;
    for (const char32_t sign : text.toStdU32String()) {
        if (sign < 0x20 || sign > 0x7E || sign == U'&' || sign == U'<' || sign == U'>' || sign == U'"')
            result += "&#" + QByteArray::number(static_cast<uint>(sign)) + ';';
        else
            result += static_cast<char>(sign);
    }
    return result;
}

QByteArray written(const std::optional<int> &number)
{
    return number ? QByteArray::number(*number) : QByteArray();
}

Values differences(const ThemeStyle &from, const ThemeStyle &to)
{
    Values values;
    if (from.writtenForeground != to.writtenForeground)
        values.emplace_back("fgColor", written(to.writtenForeground));
    if (from.writtenBackground != to.writtenBackground)
        values.emplace_back("bgColor", written(to.writtenBackground));
    if (from.countedColours != to.countedColours)
        values.emplace_back("colorStyle", QByteArray::number(to.countedColours));
    if (from.fontName != to.fontName)
        values.emplace_back("fontName", written(to.fontName));
    if (from.fontStyle != to.fontStyle)
        values.emplace_back("fontStyle", written(to.fontStyle));
    if (from.fontSize != to.fontSize)
        values.emplace_back("fontSize", written(to.fontSize));
    if (from.lineSpacing != to.lineSpacing)
        values.emplace_back("lineSpacing", QByteArray::number(to.lineSpacing.value_or(line_spacing::least)));
    return values;
}

void collect(std::map<Key, Values> &changes, const QString &language, const std::vector<ThemeStyle> &from, const std::vector<ThemeStyle> &to)
{
    for (std::size_t index = 0; index < from.size() && index < to.size(); ++index) {
        Values values = differences(from[index], to[index]);
        if (!values.empty())
            changes.emplace(Key(language, to[index].name, to[index].id), std::move(values));
    }
}

// Puts whole lines before the tag at `place`.
bool insertLines(QByteArray &text, qsizetype place, QByteArray lines)
{
    if (place < 0)
        return false;
    // Before the spaces of that line.
    while (place > 0 && (text[place - 1] == ' ' || text[place - 1] == '\t'))
        --place;
    if (place > 0 && text[place - 1] != '\n')
        lines.prepend(text.contains("\r\n") ? "\r\n" : "\n");
    text.insert(place, lines);
    return true;
}

// A whole language, as the theme files have it.
QByteArray written(const LexerTheme &lexer, const QByteArray &lineEnd)
{
    QByteArray result = "        <LexerType name=\"" + written(lexer.name) + "\" desc=\"" + written(lexer.description) + "\" ext=\"" + written(lexer.extensions.join(QLatin1Char(' '))) + "\">" + lineEnd;
    for (const ThemeStyle &style : lexer.styles) {
        result += "            <WordsStyle name=\"" + written(style.name) + "\" styleID=\"" + QByteArray::number(style.id) + '"';
        // A color that isn't there stays away, so that normal text shows through as before.
        if (style.writtenForeground)
            result += " fgColor=\"" + written(style.writtenForeground) + '"';
        if (style.writtenBackground)
            result += " bgColor=\"" + written(style.writtenBackground) + '"';
        if (style.countedColours != 3)
            result += " colorStyle=\"" + QByteArray::number(style.countedColours) + '"';
        result += " fontName=\"" + written(style.fontName) + "\" fontStyle=\"" + written(style.fontStyle) + "\" fontSize=\"" + written(style.fontSize) + '"';
        if (!style.keywordClass.isEmpty())
            result += " keywordClass=\"" + written(style.keywordClass) + '"';
        result += " />" + lineEnd;
    }
    return result + "        </LexerType>" + lineEnd;
}

// Puts global styles, which have colours alone, behind the last one of the file.
bool addGlobals(QByteArray &text, const std::vector<ThemeStyle> &added)
{
    const QByteArray lineEnd = text.contains("\r\n") ? "\r\n" : "\n";
    QByteArray styles;
    for (const ThemeStyle &style : added) {
        styles += "        <WidgetStyle name=\"" + written(style.name) + "\" styleID=\"" + QByteArray::number(style.id) + '"';
        if (style.writtenForeground)
            styles += " fgColor=\"" + written(style.writtenForeground) + '"';
        if (style.writtenBackground)
            styles += " bgColor=\"" + written(style.writtenBackground) + '"';
        if (style.countedColours != 3)
            styles += " colorStyle=\"" + QByteArray::number(style.countedColours) + '"';
        styles += " />" + lineEnd;
    }
    qsizetype place = text.lastIndexOf("</GlobalStyles");
    if (place < 0) {  // a theme with languages alone
        place = text.lastIndexOf("</");
        styles = "    <GlobalStyles>" + lineEnd + styles + "    </GlobalStyles>" + lineEnd;
    }
    return insertLines(text, place, styles);
}

// Puts the languages behind the last one of the file.
bool addLanguages(QByteArray &text, const std::vector<const LexerTheme *> &added)
{
    const QByteArray lineEnd = text.contains("\r\n") ? "\r\n" : "\n";
    QByteArray languages;
    for (const LexerTheme *lexer : added)
        languages += written(*lexer, lineEnd);
    qsizetype place = text.lastIndexOf("</LexerStyles");
    if (place < 0) {  // a theme with global styles alone
        place = text.indexOf("<GlobalStyles");
        languages = "    <LexerStyles>" + lineEnd + languages + "    </LexerStyles>" + lineEnd;
    }
    return insertLines(text, place, languages);
}

// The attributes of the tag whose name ends at `at`, which comes to stand on its ">" or "/>".
std::vector<Attribute> attributes(const QByteArray &text, qsizetype &at)
{
    const auto isSpace = [&text](qsizetype place) { return QByteArrayView(" \t\r\n").contains(text[place]); };
    std::vector<Attribute> found;
    while (at < text.size() && text[at] != '>' && text[at] != '/') {
        if (isSpace(at)) {
            ++at;
            continue;
        }
        const qsizetype nameStart = at;
        while (at < text.size() && text[at] != '=' && text[at] != '>')
            ++at;
        const QByteArray name = text.mid(nameStart, at - nameStart).trimmed();
        while (at < text.size() && text[at] != '"' && text[at] != '\'' && text[at] != '>')
            ++at;
        if (at >= text.size() || text[at] == '>')
            break;
        const qsizetype start = at + 1;
        const qsizetype end = text.indexOf(text[at], start);
        if (end < 0) {
            at = text.size();
            break;
        }
        found.push_back({name, start, end});
        at = end + 1;
    }
    return found;
}

QString valueOf(const QByteArray &text, const std::vector<Attribute> &attributes, QByteArrayView name)
{
    for (const Attribute &attribute : attributes) {
        if (attribute.name != name)
            continue;
        QString value = QString::fromUtf8(text.mid(attribute.start, attribute.end - attribute.start));
        static const std::vector<std::pair<QString, QString>> signs{{QStringLiteral("&lt;"), QStringLiteral("<")}, {QStringLiteral("&gt;"), QStringLiteral(">")},
            {QStringLiteral("&quot;"), QStringLiteral("\"")}, {QStringLiteral("&apos;"), QStringLiteral("'")}, {QStringLiteral("&amp;"), QStringLiteral("&")}};
        for (const auto &[code, sign] : signs)
            value.replace(code, sign);
        return value;
    }
    return {};
}

// Puts the values in the tag; `end` is the place of its ">" or "/>".
void put(QByteArray &result, const QByteArray &text, qsizetype &copied, const std::vector<Attribute> &attributes, const Values &values, qsizetype end)
{
    const auto copyTo = [&](qsizetype place) {
        result += QByteArrayView(text).sliced(copied, place - copied);
        copied = place;
    };
    const auto newValue = [&values](const QByteArray &name) {
        for (const auto &[each, value] : values) {
            if (each == name)
                return std::optional<QByteArray>(value);
        }
        return std::optional<QByteArray>();
    };
    std::vector<QByteArray> there;
    for (const Attribute &attribute : attributes) {
        there.push_back(attribute.name);
        if (const std::optional<QByteArray> value = newValue(attribute.name)) {
            copyTo(attribute.start);
            result += *value;
            copied = attribute.end;
        }
    }
    copyTo(attributes.empty() ? end : attributes.back().end + 1);
    for (const auto &[name, value] : values) {
        if (std::find(there.begin(), there.end(), name) == there.end())
            result += ' ' + name + "=\"" + value + '"';
    }
}

const std::vector<ThemeStyle> *stylesOf(const TextTheme &theme, const QString &language)
{
    if (language.isEmpty())
        return &theme.globals;
    const LexerTheme *lexer = theme.lexer(language);
    return lexer == nullptr ? nullptr : &lexer->styles;
}

const ThemeStyle *find(const TextTheme &theme, const Key &key)
{
    if (const std::vector<ThemeStyle> *styles = stylesOf(theme, std::get<0>(key))) {
        for (const ThemeStyle &style : *styles) {
            if (style.name == std::get<1>(key) && style.id == std::get<2>(key))
                return &style;
        }
    }
    return nullptr;
}

} // namespace

namespace theme_file {

std::optional<QByteArray> changed(const QByteArray &text, const TextTheme &from, const TextTheme &to)
{
    std::map<Key, Values> changes;
    std::vector<const LexerTheme *> added;
    collect(changes, QString(), from.globals, to.globals);
    for (std::size_t index = 0; index < from.lexers.size() && index < to.lexers.size(); ++index) {
        if (to.lexers[index].isDerived)
            continue;  // it follows the other languages, and the file doesn't have it
        if (from.lexers[index].isDerived)
            added.push_back(&to.lexers[index]);
        else
            collect(changes, to.lexers[index].name, from.lexers[index].styles, to.lexers[index].styles);
    }

    std::map<Key, Values> left = changes;
    QByteArray result;
    result.reserve(text.size());
    qsizetype copied = 0;
    QString language;
    for (qsizetype at = text.indexOf('<'); at >= 0; at = text.indexOf('<', at)) {
        const QByteArrayView rest = QByteArrayView(text).sliced(at);
        if (rest.startsWith("<!--")) {
            const qsizetype end = text.indexOf("-->", at);
            if (end < 0)
                break;
            at = end;
            continue;
        }
        if (rest.startsWith("</LexerType"))
            language.clear();
        const qsizetype nameStart = ++at;
        while (at < text.size() && !QByteArrayView(" \t\r\n/>").contains(text[at]))
            ++at;
        const QByteArray element = text.mid(nameStart, at - nameStart);
        if (element != "LexerType" && element != "WordsStyle" && element != "WidgetStyle")
            continue;
        const std::vector<Attribute> found = attributes(text, at);
        const QString name = valueOf(text, found, "name");
        if (element == "LexerType") {
            language = name;
            continue;
        }
        const auto change = left.find(Key(element == "WidgetStyle" ? QString() : language, name, valueOf(text, found, "styleID").toInt()));
        if (change == left.end())
            continue;
        put(result, text, copied, found, change->second, at);
        left.erase(change);
    }
    if (!left.empty())
        return std::nullopt;
    result += QByteArrayView(text).sliced(copied);
    if (!added.empty() && !addLanguages(result, added))
        return std::nullopt;
    const std::vector<ThemeStyle> addedGlobals(to.globals.begin() + static_cast<std::ptrdiff_t>(std::min(from.globals.size(), to.globals.size())), to.globals.end());
    if (!addedGlobals.empty() && !addGlobals(result, addedGlobals))
        return std::nullopt;

    const std::optional<TextTheme> read = text_themes::parse(result);
    if (!read)
        return std::nullopt;
    for (const LexerTheme *lexer : added) {
        const LexerTheme *there = read->lexer(lexer->name);
        if (there == nullptr || there->styles != lexer->styles)
            return std::nullopt;
    }
    for (const ThemeStyle &style : addedGlobals) {
        const ThemeStyle *there = read->global(style.name);
        if (there == nullptr || *there != style)
            return std::nullopt;
    }
    for (const auto &[key, values] : changes) {
        const ThemeStyle *style = find(*read, key);
        const ThemeStyle *wanted = find(to, key);
        if (style == nullptr || wanted == nullptr)
            return std::nullopt;
        for (const auto &[name, value] : values) {
            for (const auto &[left, unread] : differences(*style, *wanted)) {
                if (left == name)
                    return std::nullopt;
            }
        }
    }
    return result;
}

} // namespace theme_file

} // namespace chrono_text
