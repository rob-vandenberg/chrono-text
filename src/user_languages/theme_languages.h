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

#include "editor_themes/layered_theme.h"

#include <QStringList>

#include <functional>
#include <map>
#include <optional>

// --- Version ------------------------------------------------------------
// theme_languages.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

class TextStyler;
class ThemeChanges;

// The look of the user's languages in the themes: Styler changes that of the theme that shows, and a language that gets another name, is copied or goes does so
// in all themes of the user. The look of the language without a name is in no theme: it lives until the program ends.
class ThemeLanguages
{
public:
    explicit ThemeLanguages(TextStyler &styler);

    // The changes of the open Theme Editor, which shows the same; null when it is closed.
    void setOpenChanges(std::function<ThemeChanges *()> changes) { m_openChanges = std::move(changes); }

    // What the theme that shows gives to a part itself, and the theme itself.
    PartValues own(const QString &key, int part) const;
    const LayeredTheme &theme() const;
    // Its file.
    QString shownTheme() const;
    // Shows a look for a part until it is kept or forgotten.
    void show(const QString &key, int part, const PartValues &values);
    void forget(const QString &key);
    // Writes it in the theme. False when that can't be done.
    bool keep(const QString &key, int part, const PartValues &values);
    // The whole look of an imported language, in the theme that shows; what the theme has for the text area with it stays.
    bool keep(const QString &key, const LanguageValues &values);

    // In every theme of the user that has the language. Gives the files that could not be written.
    QStringList rename(const QString &from, const QString &to);
    QStringList copy(const QString &from, const QString &to);
    QStringList remove(const QString &key);

private:
    LanguageValues valuesOf(const QString &key) const;
    bool changeTheme(const QString &name, const std::function<void(LayeredTheme &)> &change);
    QStringList changeAll(const std::function<void(LayeredTheme &)> &change);
    ThemeChanges *openChanges() const { return m_openChanges ? m_openChanges() : nullptr; }

    TextStyler &m_styler;
    std::function<ThemeChanges *()> m_openChanges;
    LanguageValues m_scratch;
    mutable LayeredTheme m_theme;
};

} // namespace chrono_text
