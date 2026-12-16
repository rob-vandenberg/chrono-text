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

class QMimeData;
class QWidget;

// --- Version ------------------------------------------------------------
// file_drops.h 0.2.92

// --- Version history ----------------------------------------------------
// v0.2.92: Initial release

namespace chrono_text {

class DocumentTabs;
class FileCommands;

// Files and folders dropped anywhere on the window are opened. No widget in it sees them, so their paths never get into the text; dropped text is
// left to the widget under the mouse.
class FileDrops : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        QWidget *window;
    };
    explicit FileDrops(const Parts &parts);

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static QStringList pathsIn(const QMimeData *data);

    Parts m_parts;
};

} // namespace chrono_text
