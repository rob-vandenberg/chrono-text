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

#include "editor_themes/theme_export.h"

#include "editor_themes/derived_styles.h"
#include "editor_themes/part_colors.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_parts.h"
#include "user_languages/language_key.h"
#include <QXmlStreamWriter>

#include <algorithm>

// --- Version ------------------------------------------------------------
// theme_export.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Leaves the languages of the user out
// v1.2.160: Files with clear names and places
// v1.2.155: Writes a whole theme for other programs; the own files of the program are JSON files (theme_json.h)
// v1.0.148: Writes lineSpacing in place of lineHeight
// v0.2.114: Writes the height of the lines
// v0.2.99: Writes global styles that the file doesn't have yet
// v0.1.65: A language that the file doesn't have is added to it
// v0.1.58: Initial release

namespace chrono_text {

namespace {

QString hex(const QColor &color)
{
    return color.name().mid(1).toUpper();
}

// A color that is off everywhere is that of normal text. `colors`: those the part can have.
void writeStyle(QXmlStreamWriter &writer, const QString &element, const ThemeStyle &style, int colors, const TextTheme &theme)
{
    const int counted = (style.foreground ? part_colors::Text : 0) | (style.background ? part_colors::Background : 0);
    const bool isGeneral = element == QLatin1String("WidgetStyle");
    if (isGeneral && counted == 0)
        colors = 0;
    writer.writeStartElement(element);
    writer.writeAttribute(QStringLiteral("name"), style.name);
    writer.writeAttribute(QStringLiteral("styleID"), QString::number(style.id));
    if ((colors & part_colors::Text) != 0)
        writer.writeAttribute(QStringLiteral("fgColor"), hex(style.foreground.value_or(theme.normalText())));
    if ((colors & part_colors::Background) != 0)
        writer.writeAttribute(QStringLiteral("bgColor"), hex(style.background.value_or(theme.normalBackground())));
    if (style.hasFont) {
        writer.writeAttribute(QStringLiteral("fontName"), style.fontName);
        writer.writeAttribute(QStringLiteral("fontStyle"), style.fontStyle ? QString::number(*style.fontStyle) : QString());
        writer.writeAttribute(QStringLiteral("fontSize"), style.fontSize ? QString::number(*style.fontSize) : QString());
    }
    if (style.lineSpacing)
        writer.writeAttribute(QStringLiteral("lineSpacing"), QString::number(*style.lineSpacing));
    if (!style.keywordClass.isEmpty())
        writer.writeAttribute(QStringLiteral("keywordClass"), style.keywordClass);
    // Which of the two count.
    if (isGeneral && (counted & colors) != colors)
        writer.writeAttribute(QStringLiteral("colorStyle"), QString::number(counted));
    if (!style.extraWords.isEmpty())
        writer.writeCharacters(style.extraWords);
    writer.writeEndElement();
}

} // namespace

namespace theme_export {

QByteArray text(const LayeredTheme &theme)
{
    const TextTheme complete = layered_theme::complete(theme);
    QByteArray bytes;
    QXmlStreamWriter writer(&bytes);
    writer.setAutoFormatting(true);
    writer.writeStartDocument();
    writer.writeStartElement(QStringLiteral("NotepadPlus"));
    writer.writeStartElement(QStringLiteral("LexerStyles"));
    for (const LexerTheme &lexer : complete.lexers) {
        // Their themes have no place for the languages of the user.
        if (lexer.name == user_language_key::anyOne || user_language_key::isOne(lexer.name))
            continue;
        // Other programs don't have these: they are in it only when the theme itself says something about them.
        if (lexer.styles.empty() || (derived_styles::has(lexer.name) && !theme.languages.contains(lexer.name)))
            continue;
        const theme_parts::Language *known = theme_parts::language(lexer.name);
        writer.writeStartElement(QStringLiteral("LexerType"));
        writer.writeAttribute(QStringLiteral("name"), lexer.name);
        writer.writeAttribute(QStringLiteral("desc"), lexer.description);
        writer.writeAttribute(QStringLiteral("ext"), lexer.extensions.join(QLatin1Char(' ')));
        for (const ThemeStyle &style : lexer.styles) {
            const theme_parts::Part *part = known == nullptr ? nullptr : known->part(style.id);
            writeStyle(writer, QStringLiteral("WordsStyle"), style, part == nullptr ? theme_parts::bothColors : part->colors, complete);
        }
        writer.writeEndElement();
    }
    writer.writeEndElement();
    writer.writeStartElement(QStringLiteral("GlobalStyles"));
    for (const ThemeStyle &style : complete.globals) {
        // The standard colors are in the languages.
        if (standard_colors::named(style.name) != StandardColor::None)
            continue;
        // A part that only this program has is there with the colors that it has.
        const theme_parts::General *part = theme_parts::general(style.name);
        const int counted = (style.foreground ? part_colors::Text : 0) | (style.background ? part_colors::Background : 0);
        writeStyle(writer, QStringLiteral("WidgetStyle"), style, part == nullptr ? counted : part->colors, complete);
    }
    writer.writeEndElement();
    writer.writeEndElement();
    writer.writeEndDocument();
    return bytes;
}

} // namespace theme_export

} // namespace chrono_text
