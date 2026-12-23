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

#include "settings_pages/themes_part.h"

#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_folder.h"
#include "editor_themes/theme_json.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QSettings>
#include <QUrl>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// themes_part.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: The themes become JSON files
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.97: The themes are in the files of older versions only, and an import adds them
// v0.1.67: Names the damaged themes that an export leaves out
// v0.1.66: Initial release

namespace chrono_text {

namespace {

const QString group = QStringLiteral("themes/");
const QString inOtherBytes = QStringLiteral("base64:");  // before a text that is no UTF-8

bool isShipped(const QString &name)
{
    return QFileInfo::exists(text_themes::shippedFile(name));
}

QByteArray fromText(const QString &text)
{
    return text.startsWith(inOtherBytes) ? QByteArray::fromBase64(text.mid(inOtherBytes.size()).toLatin1()) : text.toUtf8();
}

// The name of a theme file and nothing more: no folder.
bool isThemeFile(const QString &name)
{
    const QString typed = name.chopped(std::min<qsizetype>(name.size(), theme_folder::fileOf(QString()).size()));
    const theme_folder::NameProblem problem = theme_folder::problemOf(typed);
    return theme_folder::fileOf(typed) == name && (problem == theme_folder::NameProblem::None || problem == theme_folder::NameProblem::Taken);
}

} // namespace

ThemesPart::ThemesPart(TextStyler &styler, std::function<void(const QStringList &files)> tellFailed)
    : m_styler(styler)
    , m_tellFailed(std::move(tellFailed))
{
}

std::optional<LayeredTheme> ThemesPart::ownTheme(const QString &name)
{
    return theme_files::read(text_themes::ownFile(name));
}

bool ThemesPart::isTheme(const QString &key)
{
    return key.startsWith(group);
}

QString ThemesPart::settingsKey(const QString &themeFile)
{
    return group + QString::fromLatin1(QUrl::toPercentEncoding(themeFile, " "));
}

QString ThemesPart::settingsText(const QByteArray &file)
{
    const QString text = QString::fromUtf8(file);
    return text.toUtf8() == file ? text : inOtherBytes + QString::fromLatin1(file.toBase64());
}

std::optional<std::pair<QString, QByteArray>> ThemesPart::themeFile(const QString &key, const QString &value)
{
    const QString name = text_themes::renamedFile(QUrl::fromPercentEncoding(key.mid(group.size()).toLatin1()));
    const QByteArray text = fromText(value);
    return isTheme(key) && isThemeFile(name) && theme_folder::isTheme(text) ? std::optional(std::pair(name, text)) : std::nullopt;
}

void ThemesPart::write(QSettings &settings) const
{
    for (const QString &name : m_styler.themeNames()) {
        const auto imported = m_imported.find(name);
        const std::optional<LayeredTheme> theme = imported != m_imported.end() ? std::optional(imported->second) : ownTheme(name);
        if (theme)
            settings.setValue(settingsKey(name), settingsText(theme_json::write(*theme)));
    }
}

void ThemesPart::load(const QSettings &settings)
{
    std::map<QString, LayeredTheme> imported;
    for (const QString &key : settings.allKeys()) {
        const auto file = themeFile(key, settings.value(key).toString());
        const std::optional<LayeredTheme> theme = file ? theme_files::from(file->second, file->first) : std::nullopt;
        if (theme && theme != ownTheme(file->first))
            imported.emplace(file->first, *theme);
    }
    if (imported.empty() && m_imported.empty())
        return;
    const auto before = std::exchange(m_imported, std::move(imported));
    for (const auto &[name, theme] : before) {
        if (!m_imported.contains(name))
            m_styler.forgetChanges(name);
    }
    for (const auto &[name, theme] : m_imported)
        m_styler.showChanged(name, layered_theme::complete(theme));
    m_styler.readThemesAgain();
}

void ThemesPart::save()
{
    if (m_imported.empty())
        return;
    QStringList failed;
    for (auto each = m_imported.begin(); each != m_imported.end();) {
        const auto &[name, theme] = *each;
        const QString file = text_themes::ownFile(name);
        if (theme_files::save(name, theme)) {
            m_styler.forgetChanges(name);
            each = m_imported.erase(each);
        } else {
            failed += file;
            ++each;
        }
    }
    m_styler.readThemesAgain();
    if (!failed.isEmpty())
        m_tellFailed(failed);
}

void ThemesPart::revert()
{
    if (m_imported.empty())
        return;
    for (const auto &[name, theme] : std::exchange(m_imported, {}))
        m_styler.forgetChanges(name);
    m_styler.readThemesAgain();
}

QString ThemesPart::importNote() const
{
    QStringList replaced;
    for (const auto &[name, theme] : m_imported) {
        if (!isShipped(name) && QFileInfo::exists(text_themes::ownFile(name)))
            replaced += text_themes::shownName(name);
    }
    return replaced.isEmpty() ? QString()
                              : QCoreApplication::translate("Settings", "Your own themes that OK or Apply replaces by those in the file: %1.").arg(replaced.join(QStringLiteral(", ")));
}

} // namespace chrono_text
