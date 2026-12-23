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

#include "files_on_disk/file_drops.h"
#include "chrono/dialog/c_window_blocker.h"

#include "documents/document_tabs.h"
#include "documents/file_commands.h"

#include <QApplication>
#include <QDropEvent>
#include <QMimeData>
#include <QTimer>
#include <QUrl>
#include <QWidget>

// --- Version ------------------------------------------------------------
// file_drops.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Our own modal in place of Qt's
// v0.2.92: Initial release

namespace chrono_text {

FileDrops::FileDrops(const Parts &parts)
    : QObject(parts.window)
    , m_parts(parts)
{
    m_parts.window->setAcceptDrops(true);
    qApp->installEventFilter(this);  // before the text areas, the fields and the lists
}

QStringList FileDrops::pathsIn(const QMimeData *data)
{
    QStringList paths;
    if (data == nullptr || !data->hasUrls())
        return paths;
    for (const QUrl &url : data->urls()) {
        if (url.isLocalFile())
            paths << url.toLocalFile();
    }
    return paths;
}

bool FileDrops::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::DragEnter && event->type() != QEvent::DragMove && event->type() != QEvent::Drop)
        return false;
    const auto *widget = qobject_cast<const QWidget *>(watched);
    if (widget == nullptr || widget->window() != m_parts.window)
        return false;
    auto *drop = static_cast<QDropEvent *>(event);
    const QStringList paths = pathsIn(drop->mimeData());
    if (paths.isEmpty())
        return false;
    // Never a move: the file manager would remove the files.
    const Qt::DropActions possible = drop->possibleActions();
    const bool isPossible = (possible & (Qt::CopyAction | Qt::LinkAction)) != 0 && CWindowBlocker::current() == nullptr;
    if (!isPossible) {
        drop->ignore();
        return true;
    }
    drop->setDropAction((possible & Qt::CopyAction) != 0 ? Qt::CopyAction : Qt::LinkAction);
    drop->accept();
    if (event->type() != QEvent::Drop)
        return true;
    // After the drop: the file manager waits for its end, and opening can ask something.
    const int area = m_parts.tabs->areaAt(widget->mapToGlobal(drop->position().toPoint()));
    QTimer::singleShot(0, this, [this, paths, area] {
        m_parts.window->activateWindow();
        if (area >= 0)
            m_parts.tabs->useArea(area);
        m_parts.files->openDropped(paths);
    });
    return true;
}

} // namespace chrono_text
