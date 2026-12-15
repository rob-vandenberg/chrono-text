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

#include <QObject>
#include <QStringList>

class QSettings;

// --- Version ------------------------------------------------------------
// recent_files.h 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: How many files; a check whether they exist
// v0.0.12: Initial release

namespace chrono_text {

// The files closed most recently, newest first, at most 10; an open file is never in it. The settings keep it.
class RecentFiles : public QObject
{
    Q_OBJECT

public:
    explicit RecentFiles(QSettings *settings, QObject *parent = nullptr);

    QStringList paths() const;
    // How many are shown. More are remembered until keepMost(), so that a lower number can be taken back.
    void setMost(int most);
    void keepMost(int most);
    // Forgets the files that don't exist.
    void removeMissing();
    // A closed file goes to the top; once in the list.
    void add(const QString &path);
    // An opened file leaves the list.
    void remove(const QString &path);
    void clear();

signals:
    void changed();

private:
    void store();

    QSettings *m_settings;
    QStringList m_paths;
    int m_most = 10;
    int m_keptMost = 10;
};

} // namespace chrono_text
