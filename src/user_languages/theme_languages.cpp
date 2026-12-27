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


#include "user_languages/theme_languages.h"

#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_changes.h"
#include "editor_themes/theme_files.h"
#include "user_languages/language_key.h"

// --- Version ------------------------------------------------------------
// theme_languages.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

void setLanguage(LayeredTheme &theme, const QString &key, const LanguageValues &values)
{
    if (values.isEmpty())
        theme.languages.erase(key);
    else
        theme.languages[key] = values;
}

LanguageValues languageIn(const LayeredTheme &theme, const QString &key)
{
    const auto found = theme.languages.find(key);
    return found == theme.languages.end() ? LanguageValues() : found->second;
}

void setPart(LanguageValues &language, int part, const PartValues &values)
{
    if (values.isEmpty())
        language.parts.erase(part);
    else
        language.parts[part] = values;
}

} // namespace

ThemeLanguages::ThemeLanguages(TextStyler &styler)
    : m_styler(styler)
{
}

const LayeredTheme &ThemeLanguages::theme() const
{
    if (ThemeChanges *changes = openChanges())
        return changes->layers(m_styler.shownTheme());
    std::optional<LayeredTheme> read = theme_files::read(text_themes::find(m_styler.shownTheme()));
    if (!read)
        read = theme_files::shipped(defaultThemeOf(m_styler.mode()));
    m_theme = read.value_or(LayeredTheme());
    return m_theme;
}

QString ThemeLanguages::shownTheme() const
{
    return m_styler.shownTheme();
}

LanguageValues ThemeLanguages::valuesOf(const QString &key) const
{
    return key == user_language_key::scratch ? m_scratch : languageIn(theme(), key);
}

PartValues ThemeLanguages::own(const QString &key, int part) const
{
    const LanguageValues language = valuesOf(key);
    const auto found = language.parts.find(part);
    return found == language.parts.end() ? PartValues() : found->second;
}

void ThemeLanguages::show(const QString &key, int part, const PartValues &values)
{
    LanguageValues language = valuesOf(key);
    setPart(language, part, values);
    m_styler.showLanguage(key, language);
}

void ThemeLanguages::forget(const QString &key)
{
    m_styler.showLanguage(key, key == user_language_key::scratch && !m_scratch.isEmpty() ? std::optional(m_scratch) : std::nullopt);
}

bool ThemeLanguages::keep(const QString &key, int part, const PartValues &values)
{
    LanguageValues language = valuesOf(key);
    if (key == user_language_key::scratch) {
        setPart(m_scratch, part, values);
        forget(key);
        return true;
    }
    const bool isKept = changeTheme(m_styler.shownTheme(), [&](LayeredTheme &theme) {
        LanguageValues own = languageIn(theme, key);
        setPart(own, part, values);
        setLanguage(theme, key, own);
    });
    if (isKept)
        forget(key);
    return isKept;
}

bool ThemeLanguages::keep(const QString &key, const LanguageValues &values)
{
    return changeTheme(m_styler.shownTheme(), [&](LayeredTheme &theme) {
        LanguageValues own = languageIn(theme, key);
        own.parts = values.parts;  // such as its color of the current line stays
        setLanguage(theme, key, own);
    });
}

// In the file, and in what the Theme Editor has of it.
bool ThemeLanguages::changeTheme(const QString &name, const std::function<void(LayeredTheme &)> &change)
{
    ThemeChanges *changes = openChanges();
    if (changes != nullptr && changes->isNew(name)) {
        changes->changeSaved(name, change);  // has no file yet
        return true;
    }
    std::optional<LayeredTheme> theme = theme_files::read(text_themes::find(name));
    if (!theme)
        return false;  // a damaged file is left alone
    const LayeredTheme before = *theme;
    change(*theme);
    if (*theme != before && !theme_files::save(name, *theme))
        return false;
    if (changes != nullptr)
        changes->changeSaved(name, change);  // it can have changes that the file doesn't
    else if (*theme == before)
        return true;
    if (name == m_styler.shownTheme())
        m_styler.showThemeFile();
    return true;
}

QStringList ThemeLanguages::changeAll(const std::function<void(LayeredTheme &)> &change)
{
    QStringList failed;
    const ThemeChanges *changes = openChanges();
    for (const QString &name : m_styler.themeNames()) {
        const bool isReadable = (changes != nullptr && changes->isNew(name)) || theme_files::read(text_themes::find(name));
        if (isReadable && !changeTheme(name, change))
            failed.append(name);
    }
    return failed;
}

QStringList ThemeLanguages::rename(const QString &from, const QString &to)
{
    return changeAll([&](LayeredTheme &theme) {
        const LanguageValues values = languageIn(theme, from);
        theme.languages.erase(from);
        setLanguage(theme, to, values);
    });
}

QStringList ThemeLanguages::copy(const QString &from, const QString &to)
{
    if (from == user_language_key::scratch)
        return keep(to, m_scratch) ? QStringList() : QStringList(m_styler.shownTheme());
    return changeAll([&](LayeredTheme &theme) { setLanguage(theme, to, languageIn(theme, from)); });
}

QStringList ThemeLanguages::remove(const QString &key)
{
    return changeAll([&](LayeredTheme &theme) { theme.languages.erase(key); });
}

} // namespace chrono_text
