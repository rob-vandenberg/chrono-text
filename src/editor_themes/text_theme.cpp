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


#include "editor_themes/text_theme.h"

#include "user_languages/language_key.h"
#include "settings/settings_folder.h"

#include "editor_themes/derived_styles.h"
#include "editor_themes/layered_theme.h"
#include "documents/line_spacing.h"
#include "editor_themes/theme_files.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QXmlStreamReader>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_theme.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v1.3.186: Every part of the text area can differ per language; borders
// v1.2.174: Theme files are read in one place
// v1.2.164: No color of the text stands in the code: it comes from the root editor themes
// v1.2.160: Files with clear names and places
// v1.2.155: Themes are JSON files with layers; a theme says whether it is dark
// v1.0.148: lineSpacing in place of lineHeight; a lineHeight of before is not read
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.115: A line height of 100 that a theme names counts as its own
// v0.2.114: The height of the lines
// v0.2.98: What a theme gives no color has that of normal text
// v0.2.93: The folder of the settings can be another one
// v0.1.65: Languages whose styles are derived
// v0.1.58: The values as the file has them, for the page Styles; the own copies
// v0.0.32: The list of themes
// v0.0.19: Initial release

namespace chrono_text {

namespace {

const QString shippedFolder = QStringLiteral(":/data/editor-themes/");

std::optional<QColor> colour(const QXmlStreamAttributes &attributes, const QString &name)
{
    const QString value = attributes.value(name).toString();
    if (value.size() != 6)
        return std::nullopt;
    bool ok = false;
    const uint rgb = value.toUInt(&ok, 16);
    return ok ? std::optional<QColor>(QColor((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF)) : std::nullopt;
}

std::optional<int> number(const QXmlStreamAttributes &attributes, const QString &name)
{
    bool ok = false;
    const int value = attributes.value(name).toInt(&ok);
    return ok ? std::optional<int>(value) : std::nullopt;
}

ThemeStyle style(QXmlStreamReader &reader)
{
    const QXmlStreamAttributes attributes = reader.attributes();
    ThemeStyle style;
    style.name = attributes.value(QStringLiteral("name")).toString();
    style.id = attributes.value(QStringLiteral("styleID")).toInt();
    // colorStyle: 1 the foreground counts, 2 the background, 3 both; without it both.
    style.countedColours = number(attributes, QStringLiteral("colorStyle")).value_or(style.countedColours);
    style.writtenForeground = colour(attributes, QStringLiteral("fgColor"));
    style.writtenBackground = colour(attributes, QStringLiteral("bgColor"));
    style.countColours();
    style.hasFont = attributes.hasAttribute(QStringLiteral("fontName"));
    style.fontName = attributes.value(QStringLiteral("fontName")).toString();
    style.fontStyle = number(attributes, QStringLiteral("fontStyle"));
    style.fontSize = number(attributes, QStringLiteral("fontSize"));
    // A lineHeight of before is not read.
    if (const std::optional<int> spacing = number(attributes, QStringLiteral("lineSpacing")); spacing && *spacing >= line_spacing::least && *spacing <= line_spacing::most)
        style.lineSpacing = spacing;
    style.keywordClass = attributes.value(QStringLiteral("keywordClass")).toString();
    style.extraWords = reader.readElementText(QXmlStreamReader::SkipChildElements).simplified();
    return style;
}

const QString extension = QStringLiteral(".json");
const QString olderExtension = QStringLiteral(".xml");

// The same theme as a file of now.
QString asJson(const QString &name)
{
    return name.endsWith(olderExtension) ? name.chopped(olderExtension.size()) + extension : name;
}

void sort(QStringList &names, const QString &first)
{
    std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) < 0; });
    if (names.removeAll(first) != 0)
        names.prepend(first);
}

// Normal text of the program's root theme, for a theme that gives no color of its own: the dark one when what the theme does give is that of a dark
// theme, so that its letters can always be read.
const PartValues &normalOfRoot(const TextTheme &theme)
{
    constexpr double middle = 0.5;
    const ThemeStyle *normal = theme.global(QStringLiteral("Default Style"));
    bool isDark = theme.isDark;
    if (normal != nullptr && normal->background)
        isDark = normal->background->lightnessF() < middle;
    else if (normal != nullptr && normal->foreground)
        isDark = normal->foreground->lightnessF() > middle;
    return layered_theme::root(isDark).general.at(QStringLiteral("Default Style"));
}

QString settingsFolder()
{
    return settings_folder::folder();
}

} // namespace

void ThemeStyle::countColours()
{
    foreground = (countedColours & 1) != 0 ? writtenForeground : std::nullopt;
    background = (countedColours & 2) != 0 ? writtenBackground : std::nullopt;
}

const LexerTheme *TextTheme::lexer(const QString &name) const
{
    for (const LexerTheme &lexer : lexers) {
        if (lexer.name == name)
            return &lexer;
    }
    return user_language_key::isOne(name) ? lexer(user_language_key::anyOne) : nullptr;
}
const ThemeStyle *TextTheme::global(const QString &name) const
{
    for (const ThemeStyle &style : globals) {
        if (style.name == name)
            return &style;
    }
    return nullptr;
}

TextTheme TextTheme::of(const QString &language) const
{
    TextTheme theme = *this;
    const LexerTheme *own = lexer(language);
    if (own == nullptr)
        return theme;
    theme.hasSelectionText = hasSelectionText || own->hasSelectionText;
    for (const ThemeStyle &style : own->globals) {
        const auto same = std::find_if(theme.globals.begin(), theme.globals.end(), [&style](const ThemeStyle &one) { return one.name == style.name; });
        if (same == theme.globals.end())
            theme.globals.push_back(style);
        else
            *same = style;
    }
    return theme;
}

QColor TextTheme::normalText() const
{
    const ThemeStyle *normal = global(QStringLiteral("Default Style"));
    return normal != nullptr && normal->foreground ? *normal->foreground : *normalOfRoot(*this).text;
}

QColor TextTheme::normalBackground() const
{
    const ThemeStyle *normal = global(QStringLiteral("Default Style"));
    return normal != nullptr && normal->background ? *normal->background : *normalOfRoot(*this).background;
}

QColor TextTheme::textOf(const QString &name) const
{
    const ThemeStyle *style = global(name);
    return style != nullptr && style->foreground ? *style->foreground : normalText();
}

QColor TextTheme::backgroundOf(const QString &name) const
{
    const ThemeStyle *style = global(name);
    return style != nullptr && style->background ? *style->background : normalBackground();
}

std::optional<QColor> TextTheme::borderOf(const QString &name) const
{
    const ThemeStyle *style = global(name);
    return style == nullptr ? std::nullopt : style->border;
}

int TextTheme::lineSpacing() const
{
    const ThemeStyle *normal = global(QStringLiteral("Default Style"));
    return normal == nullptr ? line_spacing::least : normal->lineSpacing.value_or(line_spacing::least);
}

namespace text_themes {

std::optional<TextTheme> read(const QString &file)
{
    if (const std::optional<LayeredTheme> layered = theme_files::read(file))
        return layered_theme::complete(*layered);
    QFile input(file);
    return input.open(QIODevice::ReadOnly) ? parse(input.readAll()) : std::nullopt;
}

std::optional<TextTheme> parse(const QByteArray &text)
{
    TextTheme theme;
    QXmlStreamReader reader(text);
    LexerTheme *lexer = nullptr;
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isEndElement() && reader.name() == QStringLiteral("LexerType"))
            lexer = nullptr;
        if (!reader.isStartElement())
            continue;
        const QStringView element = reader.name();
        if (element == QStringLiteral("LexerType")) {
            LexerTheme found;
            found.name = reader.attributes().value(QStringLiteral("name")).toString();
            found.description = reader.attributes().value(QStringLiteral("desc")).toString();
            found.extensions = reader.attributes().value(QStringLiteral("ext")).toString().toLower().split(QLatin1Char(' '), Qt::SkipEmptyParts);
            theme.lexers.push_back(found);
            lexer = &theme.lexers.back();
        } else if (element == QStringLiteral("WordsStyle") && lexer != nullptr) {
            lexer->styles.push_back(style(reader));
        } else if (element == QStringLiteral("WidgetStyle")) {
            theme.globals.push_back(style(reader));
        }
    }
    if (reader.hasError() || (theme.lexers.empty() && theme.globals.empty()))
        return std::nullopt;
    derived_styles::add(theme);
    return theme;
}

QString savedName(const QString &name)
{
    if (name == QStringLiteral("stylers.xml"))
        return lightDefault;
    return name == QStringLiteral("DarkModeDefault.xml") ? darkDefault : asJson(name);
}

QString renamedFile(const QString &name)
{
    if (name == QStringLiteral("stylers.xml"))
        return QStringLiteral("classic-light.json");
    return name == QStringLiteral("DarkModeDefault.xml") ? QStringLiteral("classic-dark.json") : asJson(name);
}

QString ownFile(const QString &name)
{
    return settingsFolder() + QStringLiteral("themes/") + name;
}

QString shippedFile(const QString &name)
{
    return shippedFolder + name;
}

QStringList changedShipped()
{
    QStringList changed;
    for (const QString &name : QDir(shippedFolder).entryList({QLatin1Char('*') + extension}, QDir::Files)) {
        for (const QString &each : {name, name.chopped(extension.size()) + olderExtension}) {
            if (QFileInfo::exists(ownFile(each)))
                changed += ownFile(each);
        }
    }
    return changed;
}

QString find(const QString &name)
{
    const QString own = ownFile(name);
    if (QFileInfo::exists(own))
        return own;
    const QString shipped = shippedFolder + name;
    return QFileInfo::exists(shipped) ? shipped : QString();
}

TextTheme load(const QString &name, const QString &otherwise)
{
    const QString file = find(name);
    if (std::optional<TextTheme> theme = file.isEmpty() ? std::nullopt : read(file))
        return *theme;
    // A user's broken file: the shipped theme of that name, else the default.
    if (std::optional<TextTheme> shipped = read(shippedFolder + name))
        return *shipped;
    return read(shippedFolder + otherwise).value_or(TextTheme());
}

QStringList names()
{
    const QStringList pattern{QLatin1Char('*') + extension};
    QStringList all = QDir(shippedFolder).entryList(pattern, QDir::Files);
    all += QDir(settingsFolder() + QStringLiteral("themes")).entryList(pattern, QDir::Files);
    all.removeDuplicates();
    sort(all, lightDefault);
    return all;
}

QStringList names(bool isDark)
{
    QStringList all = names();
    all.removeIf([isDark](const QString &name) { return theme_files::isDark(name) != isDark; });
    sort(all, isDark ? darkDefault : lightDefault);
    return all;
}

QString shownName(const QString &name)
{
    if (name == lightDefault)
        return QCoreApplication::translate("Themes", "Chrono Light");
    if (name == darkDefault)
        return QCoreApplication::translate("Themes", "Chrono Dark");
    if (name == highContrastLightDefault)
        return QCoreApplication::translate("Themes", "Chrono High Contrast Light");
    if (name == highContrastDarkDefault)
        return QCoreApplication::translate("Themes", "Chrono High Contrast");
    if (name == QStringLiteral("classic-light.json"))
        return QCoreApplication::translate("Themes", "Classic Light");
    if (name == QStringLiteral("classic-dark.json"))
        return QCoreApplication::translate("Themes", "Classic Dark");
    return QFileInfo(name).completeBaseName();
}

} // namespace text_themes

} // namespace chrono_text
