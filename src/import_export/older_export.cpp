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

#include "import_export/older_export.h"

#include "chrono/import_export/export_file.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_folder.h"
#include "import_export/shortcuts_file.h"
#include "import_export/theme_object.h"
#include "settings_pages/theme_choice_page.h"

#include <QUrl>
#include <QVariantMap>

#include <algorithm>
#include <optional>
#include <utility>

// --- Version ------------------------------------------------------------
// older_export.cpp 2.0.202

// --- Version history ----------------------------------------------------
// v2.0.202: The setting "recent-submenu" is gone
// v2.0.187: Initial release: the files of Export of older versions, from the settings pages

namespace chrono_text {

namespace {

// The recent files are always in their submenu now; the value isn't told as a skipped setting.
const QString recentSubmenu = QStringLiteral("files/recent-submenu");
const QString themesGroup = QStringLiteral("themes/");
const QString inOtherBytes = QStringLiteral("base64:");  // before a text that is no UTF-8

// The name of a theme file and nothing more: no folder.
bool isThemeFile(const QString &name)
{
    const QString typed = name.chopped(std::min<qsizetype>(name.size(), theme_folder::fileOf(QString()).size()));
    const theme_folder::NameProblem problem = theme_folder::problemOf(typed);
    return theme_folder::fileOf(typed) == name && (problem == theme_folder::NameProblem::None || problem == theme_folder::NameProblem::Taken);
}

// The name of the theme and what it is; nothing when it is no theme or no name.
std::optional<std::pair<QString, QJsonObject>> themeIn(const QString &key, const QString &value)
{
    const QString file = text_themes::renamedFile(QUrl::fromPercentEncoding(key.sliced(themesGroup.size()).toLatin1()));
    const QByteArray text = value.startsWith(inOtherBytes) ? QByteArray::fromBase64(value.sliced(inOtherBytes.size()).toLatin1()) : value.toUtf8();
    if (!isThemeFile(file) || !theme_folder::isTheme(text))
        return std::nullopt;
    const std::optional<LayeredTheme> theme = theme_files::from(text, file);
    return theme ? std::optional(std::pair(text_themes::shownName(file), theme_object::from(*theme))) : std::nullopt;
}

} // namespace

namespace older_export {

void update(chrono::ExportFile &file)
{
    const QString program = QStringLiteral("Chrono Text");
    QVariantMap settings = file.settings(program).toVariantMap();
    if (settings.isEmpty())
        return;
    settings.remove(recentSubmenu);
    nameThemeFiles(settings);
    QVariantMap shortcuts;
    QJsonObject themes = file.editorThemes();
    for (auto each = settings.begin(); each != settings.end();) {
        bool isElsewhere = shortcuts_file::isOne(each.key());
        if (isElsewhere) {
            shortcuts.insert(each.key(), each.value());
        } else if (each.key().startsWith(themesGroup)) {
            // One that can't be read stays, and is counted as a setting that nobody knows.
            if (const auto theme = themeIn(each.key(), each.value().toString())) {
                themes.insert(theme->first, theme->second);
                isElsewhere = true;
            }
        }
        each = isElsewhere ? settings.erase(each) : std::next(each);
    }
    file.setSettings(program, QJsonObject::fromVariantMap(settings));
    file.setEditorThemes(themes);
    if (!shortcuts.isEmpty())
        file.setShortcuts(program, shortcuts_file::partsOf(shortcuts));
}

} // namespace older_export

} // namespace chrono_text
