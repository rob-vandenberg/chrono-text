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

#pragma once

#include "chrono/sections_window/c_settings_part.h"
#include "editor_themes/layered_theme.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <optional>
#include <utility>


// --- Version ------------------------------------------------------------
// themes_part.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.2.155: The themes become JSON files
// v1.0.133: Uses the Chrono C++ library
// v0.2.97: The themes are in the files of older versions only, and an import adds them
// v0.1.67: Names the damaged themes that an export leaves out
// v0.1.66: Initial release

namespace chrono_text {

class TextStyler;

// The theme files in the files of Export of older versions: the user's own themes and the changes to those that came with the program. An import
// adds them. They are shown at once, and written when the Preferences window saves.
class ThemesPart : public CSettingsPart
{
public:
    // `tellFailed` gets the files that could not be written.
    ThemesPart(TextStyler &styler, std::function<void(const QStringList &files)> tellFailed);

    bool hasChanges() const override { return !m_imported.empty(); }
    void save() override;
    void revert() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;
    bool isExported() const override { return false; }

    // How such a file names and writes a theme.
    static bool isTheme(const QString &key);
    static QString settingsKey(const QString &themeFile);
    static QString settingsText(const QByteArray &text);
    // The name of the theme's file and its text; nothing when it is no theme or no name.
    static std::optional<std::pair<QString, QByteArray>> themeFile(const QString &key, const QString &value);

private:
    // The user's own file of this theme as it is now; nothing when there is none.
    static std::optional<LayeredTheme> ownTheme(const QString &name);

    TextStyler &m_styler;
    std::function<void(const QStringList &files)> m_tellFailed;
    std::map<QString, LayeredTheme> m_imported;
};

} // namespace chrono_text
