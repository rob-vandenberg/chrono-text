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

#include "editor_themes/theme_folder.h"

#include "chrono/dialog/file_name.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_files.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include <algorithm>

// --- Version ------------------------------------------------------------
// theme_folder.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: A name that no file can have, in one place
// v1.2.160: Files with clear names and places
// v1.2.155: A theme is a JSON file; also reads the files of other programs
// v0.1.66: The theme in a text
// v0.1.62: A theme that gets another name
// v0.1.61: Initial release

namespace chrono_text {

namespace {

const QString extension = QStringLiteral(".json");
constexpr qsizetype longestFileName = 255;         // in bytes, of a Linux file system
constexpr qint64 largestFile = 10 * 1024 * 1024;  // the themes there are have about 200 kB

bool hasStyles(const TextTheme &theme)
{
    return !theme.globals.empty() || std::any_of(theme.lexers.begin(), theme.lexers.end(), [](const LexerTheme &lexer) { return !lexer.styles.empty(); });
}

} // namespace

namespace theme_folder {

NameProblem problemOf(const QString &typed, const QString &renamed)
{
    const QString name = typed.trimmed();
    if (name.isEmpty())
        return NameProblem::Empty;
    if (name.startsWith(QLatin1Char('.')) || std::any_of(name.begin(), name.end(), [](QChar each) { return each == QLatin1Char('/') || !each.isPrint(); }) || !chrono::canBeFileName(name))
        return NameProblem::NoFileName;
    if (fileOf(name).toUtf8().size() > longestFileName)
        return NameProblem::TooLong;
    const QString other = taken(name);
    return other.isEmpty() || other == renamed ? NameProblem::None : NameProblem::Taken;
}

QString fileOf(const QString &typed)
{
    return typed.trimmed() + extension;
}

QString taken(const QString &typed)
{
    const QString name = typed.trimmed();
    for (const QString &file : text_themes::names()) {
        if (text_themes::shownName(file).compare(name, Qt::CaseInsensitive) == 0 || file.compare(name + extension, Qt::CaseInsensitive) == 0)
            return file;
    }
    return {};
}

QString freeName(const QString &name)
{
    int number = 2;
    while (!taken(QStringLiteral("%1 %2").arg(name).arg(number)).isEmpty())
        ++number;
    return QStringLiteral("%1 %2").arg(name).arg(number);
}

bool isTheme(const QByteArray &text)
{
    return text.size() <= largestFile && (theme_files::in(text) || olderThemeIn(text));
}

std::optional<TextTheme> olderThemeIn(const QByteArray &text)
{
    const std::optional<TextTheme> theme = text.size() <= largestFile ? text_themes::parse(text) : std::nullopt;
    return theme && hasStyles(*theme) ? theme : std::nullopt;
}

ThemeFile read(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly))
        return {FileProblem::Unreadable, {}};
    if (file.size() > largestFile)
        return {FileProblem::TooLarge, {}};
    const QByteArray text = file.read(largestFile);
    if (file.error() != QFileDevice::NoError)
        return {FileProblem::Unreadable, {}};
    if (!isTheme(text))
        return {FileProblem::NoTheme, {}};
    return {FileProblem::None, text};
}

bool write(const QString &path, const QByteArray &text)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return false;
    QSaveFile output(path);
    return output.open(QIODevice::WriteOnly) && output.write(text) == text.size() && output.commit();
}

} // namespace theme_folder

} // namespace chrono_text
