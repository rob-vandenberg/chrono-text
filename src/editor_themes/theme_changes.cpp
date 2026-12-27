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

#include "editor_themes/theme_changes.h"

#include "documents/text_styler.h"
#include "editor_themes/theme_files.h"

#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// theme_changes.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: A change that is in the file already
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: VS Code themes can be imported and exported
// v1.2.160: Files with clear names and places
// v1.2.155: The changes are made in the layers of a theme
// v0.1.62: A theme that gets another name
// v0.1.61: The text of a theme with its changes
// v0.1.60: What the theme was when it was opened or saved
// v0.1.58: Initial release

namespace chrono_text {

ThemeChanges::ThemeChanges(TextStyler &styler)
    : m_styler(styler)
{
}

ThemeChanges::Entry &ThemeChanges::entry(const QString &name)
{
    const auto known = m_entries.find(name);
    if (known != m_entries.end())
        return known->second;
    Entry &made = m_entries[name];
    const std::optional<LayeredTheme> read = theme_files::read(text_themes::find(name));
    made.shipped = theme_files::shipped(name);
    made.isDamaged = !read.has_value();
    made.saved = read.value_or(made.shipped.value_or(LayeredTheme()));
    made.now = made.saved;
    made.shown = layered_theme::complete(made.now);
    return made;
}

const TextTheme &ThemeChanges::theme(const QString &name)
{
    return entry(name).shown;
}

const LayeredTheme &ThemeChanges::layers(const QString &name)
{
    return entry(name).now;
}

bool ThemeChanges::isDamaged(const QString &name)
{
    return entry(name).isDamaged;
}

bool ThemeChanges::canBeRestored(const QString &name)
{
    const Entry &one = entry(name);
    return one.shipped && (one.isDamaged || one.now != *one.shipped);
}

bool ThemeChanges::hasDefault(const QString &name)
{
    return QFileInfo::exists(text_themes::shippedFile(name));
}

void ThemeChanges::change(const QString &name, const LayeredTheme &theme)
{
    Entry &changed = entry(name);
    changed.now = theme;
    changed.shown = layered_theme::complete(theme);
    if (hasChanged(changed))
        m_styler.showChanged(name, changed.shown);
    else
        m_styler.forgetChanges(name);  // set back by hand
}

void ThemeChanges::changeSaved(const QString &name, const std::function<void(LayeredTheme &)> &one)
{
    if (!m_entries.contains(name))
        return;  // will be read from the file
    Entry &changed = entry(name);
    LayeredTheme now = changed.now;
    if (!isNew(name))
        one(changed.saved);
    one(now);
    change(name, now);
    if (m_tellChanged)
        m_tellChanged();
}

void ThemeChanges::add(const QString &name, const LayeredTheme &theme)
{
    Entry &added = m_entries[name];
    added = {};
    added.isNew = true;
    change(name, theme);
}

bool ThemeChanges::isNew(const QString &name) const
{
    const auto found = m_entries.find(name);
    return found != m_entries.end() && found->second.isNew;
}

bool ThemeChanges::isDark(const QString &name) const
{
    const auto found = m_entries.find(name);
    return found != m_entries.end() && found->second.now.isDark;
}

void ThemeChanges::restore(const QString &name)
{
    if (!hasDefault(name))
        return;
    Entry &changed = entry(name);
    changed.isRestored = QFileInfo::exists(text_themes::ownFile(name));
    changed.isDamaged = false;
    change(name, LayeredTheme(changed.shipped.value_or(changed.saved)));
}

bool ThemeChanges::hasChanged(const Entry &entry)
{
    return entry.isRestored || entry.isNew || entry.now != entry.saved;
}

bool ThemeChanges::hasChanges() const
{
    return std::any_of(m_entries.begin(), m_entries.end(), [](const auto &each) { return hasChanged(each.second); });
}

std::map<QString, std::optional<LayeredTheme>> ThemeChanges::unsaved() const
{
    std::map<QString, std::optional<LayeredTheme>> themes;
    for (const auto &[name, entry] : m_entries) {
        if (hasChanged(entry))
            themes.emplace(name, entry.shipped && entry.now == *entry.shipped ? std::nullopt : std::optional(entry.now));
    }
    return themes;
}

void ThemeChanges::rename(const QString &from, const QString &to)
{
    auto entry = m_entries.extract(from);
    if (entry.empty())
        return;
    entry.key() = to;
    m_entries.insert(std::move(entry));
}

void ThemeChanges::revert()
{
    for (const auto &[name, entry] : std::exchange(m_entries, {}))
        m_styler.forgetChanges(name);
}

bool ThemeChanges::write(const QString &name, const Entry &entry)
{
    if (entry.isNew)
        return theme_files::save(name, entry.now);
    const std::optional<LayeredTheme> own = entry.isRestored ? entry.shipped : theme_files::read(text_themes::find(name));
    if (entry.now.isDark != own.value_or(entry.saved).isDark)
        return theme_files::save(name, entry.now);  // an imported one of the other mode is no change of this one
    // What another program changed in the file meanwhile stays.
    const LayeredTheme changes = layered_theme::changes({}, entry.isRestored ? own.value_or(entry.saved) : entry.saved, entry.now);
    LayeredTheme theme = layered_theme::withChanges(own.value_or(entry.saved), changes);
    theme.changedTheme.clear();
    return theme_files::save(name, theme);
}

QStringList ThemeChanges::save()
{
    QStringList failed;
    for (auto &[name, entry] : m_entries) {
        if (!hasChanged(entry))
            continue;
        const std::optional<LayeredTheme> written = write(name, entry) ? theme_files::read(text_themes::find(name)) : std::nullopt;
        if (!written) {
            failed += text_themes::ownFile(name);
            continue;
        }
        entry = {*written, *written, layered_theme::complete(*written), std::move(entry.shipped)};
        m_styler.forgetChanges(name);
    }
    return failed;
}

} // namespace chrono_text
