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

#include "documents/theme_changes.h"

#include "documents/text_styler.h"
#include "documents/theme_file.h"
#include "documents/theme_folder.h"

#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// theme_changes.cpp 0.1.62

// --- Version history ----------------------------------------------------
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
    const std::optional<TextTheme> read = text_themes::read(text_themes::find(name));
    made.isDamaged = !read.has_value();
    made.saved = read.value_or(text_themes::read(text_themes::shippedFile(name)).value_or(TextTheme()));
    made.now = made.saved;
    made.start = made.saved;
    made.shipped = text_themes::read(text_themes::shippedFile(name));
    return made;
}

const TextTheme &ThemeChanges::theme(const QString &name)
{
    return entry(name).now;
}

bool ThemeChanges::isDamaged(const QString &name)
{
    return entry(name).isDamaged;
}

const TextTheme &ThemeChanges::start(const QString &name)
{
    return entry(name).start;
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

void ThemeChanges::change(const QString &name, const TextTheme &theme)
{
    Entry &changed = entry(name);
    changed.now = theme;
    if (hasChanged(changed))
        m_styler.showChanged(name, theme);
    else
        m_styler.forgetChanges(name);  // set back by hand
}

void ThemeChanges::restore(const QString &name)
{
    if (!hasDefault(name))
        return;
    Entry &changed = entry(name);
    changed.isRestored = QFileInfo::exists(text_themes::ownFile(name));
    changed.isDamaged = false;
    changed.start = changed.shipped.value_or(changed.saved);
    change(name, TextTheme(changed.start));
}

bool ThemeChanges::hasChanged(const Entry &entry)
{
    return entry.isRestored || entry.now != entry.saved;
}

bool ThemeChanges::hasChanges() const
{
    return std::any_of(m_entries.begin(), m_entries.end(), [](const auto &each) { return hasChanged(each.second); });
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

std::optional<QByteArray> ThemeChanges::text(const QString &name, const Entry &entry)
{
    const QString own = text_themes::ownFile(name);
    const QString shipped = text_themes::shippedFile(name);
    const TextTheme from = entry.isRestored ? entry.shipped.value_or(TextTheme()) : entry.saved;
    // Read again, so that what another program changed in it meanwhile stays.
    QFile input(entry.isRestored || !QFileInfo::exists(own) ? shipped : own);
    if (!input.open(QIODevice::ReadOnly))
        return std::nullopt;
    return theme_file::changed(input.readAll(), from, entry.now);
}

std::optional<QByteArray> ThemeChanges::text(const QString &name)
{
    const Entry &one = entry(name);
    return one.isDamaged ? std::nullopt : text(name, one);
}

bool ThemeChanges::write(const QString &name, const Entry &entry)
{
    const QString own = text_themes::ownFile(name);
    if (entry.isRestored && entry.shipped && entry.now == *entry.shipped)
        return !QFileInfo::exists(own) || QFile::remove(own);
    const std::optional<QByteArray> changed = text(name, entry);
    return changed && theme_folder::write(own, *changed);
}

QStringList ThemeChanges::save()
{
    QStringList failed;
    for (auto &[name, entry] : m_entries) {
        if (!hasChanged(entry))
            continue;
        const std::optional<TextTheme> written = write(name, entry) ? text_themes::read(text_themes::find(name)) : std::nullopt;
        if (!written) {
            failed += text_themes::ownFile(name);
            continue;
        }
        entry = {*written, *written, *written, std::move(entry.shipped)};
        m_styler.forgetChanges(name);
    }
    return failed;
}

} // namespace chrono_text
