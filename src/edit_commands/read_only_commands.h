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

#include <QHash>
#include <QObject>
#include <QString>

#include <functional>

class QAction;

// --- Version ------------------------------------------------------------
// read_only_commands.h 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Edit › Read-Only in Chrono Text, and Edit › Read-Only Permission, with their ticks.
class ReadOnlyCommands : public QObject
{
    Q_OBJECT

public:
    // `current` and `permission`: the two items with a tick.
    ReadOnlyCommands(DocumentTabs *tabs, QAction *current, QAction *permission, std::function<void(const QString &title, const QString &text)> tell, QObject *parent);

    void switchCurrent();
    void setAll(bool isReadOnly);
    // Takes the permission to write the file away, or gives it back.
    void switchPermission();

private:
    void showState();

    DocumentTabs *m_tabs;
    QAction *m_current;
    QAction *m_permission;
    std::function<void(const QString &, const QString &)> m_tell;
    QHash<QString, unsigned int> m_taken;  // who could write each file, to give it back to them
};

} // namespace chrono_text
