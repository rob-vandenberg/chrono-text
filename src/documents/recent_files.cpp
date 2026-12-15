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


#include "documents/recent_files.h"

#include <QFileInfo>
#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// recent_files.cpp 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: How many files; a check whether they exist
// v0.0.12: Initial release

namespace chrono_text {

namespace {

const QString listKey = QStringLiteral("recent-files/list");

} // namespace

RecentFiles::RecentFiles(QSettings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    if (m_settings != nullptr)
        m_paths = m_settings->value(listKey).toStringList();
}

QStringList RecentFiles::paths() const
{
    return m_paths.mid(0, m_most);
}

void RecentFiles::setMost(int most)
{
    if (most == m_most)
        return;
    m_most = most;
    emit changed();
}

void RecentFiles::keepMost(int most)
{
    m_most = most;
    m_keptMost = most;
    if (m_paths.size() > most) {
        m_paths = m_paths.mid(0, most);
        store();
    } else {
        emit changed();
    }
}

void RecentFiles::removeMissing()
{
    const qsizetype missing = m_paths.removeIf([](const QString &path) { return !QFileInfo::exists(path); });
    if (missing > 0)
        store();
}

void RecentFiles::add(const QString &path)
{
    m_paths.removeAll(path);
    m_paths.prepend(path);
    while (m_paths.size() > std::max(m_most, m_keptMost))
        m_paths.removeLast();
    store();
}

void RecentFiles::remove(const QString &path)
{
    if (m_paths.removeAll(path) > 0)
        store();
}

void RecentFiles::clear()
{
    m_paths.clear();
    store();
}

void RecentFiles::store()
{
    if (m_settings != nullptr)
        m_settings->setValue(listKey, m_paths);
    emit changed();
}

} // namespace chrono_text
