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

#include "edit_commands/read_only_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "files_on_disk/shown_path.h"

#include <QAction>
#include <QFile>
#include <QFileInfo>
#include <QMenu>

#ifdef Q_OS_WIN
#include "files_on_disk/windows_path.h"

#include <windows.h>
#else
#include <sys/stat.h>
#endif

#include <cerrno>
#include <cstring>

// --- Version ------------------------------------------------------------
// read_only_commands.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: The old text of a comparison stays read-only
// v1.2.174: Long paths on Windows
// v1.2.172: The read-only attribute of Windows
// v0.2.76: Initial release

namespace chrono_text {

ReadOnlyCommands::ReadOnlyCommands(DocumentTabs *tabs, QAction *current, QAction *permission, std::function<void(const QString &, const QString &)> tell, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_current(current)
    , m_permission(permission)
    , m_tell(std::move(tell))
{
    m_current->setCheckable(true);
    m_permission->setCheckable(true);
    connect(m_tabs, &DocumentTabs::currentChanged, this, &ReadOnlyCommands::showState);
    connect(m_tabs, &DocumentTabs::documentChanged, this, &ReadOnlyCommands::showState);
    // Another program can have changed the file in the meantime.
    if (const auto *menu = qobject_cast<QMenu *>(m_permission->parent()))
        connect(menu, &QMenu::aboutToShow, this, &ReadOnlyCommands::showState);
    showState();
}

void ReadOnlyCommands::showState()
{
    const Document *document = m_tabs->current();
    m_current->setChecked(document != nullptr && document->isReadOnly());
    m_current->setEnabled(document == nullptr || !document->isTemporary());  // what was typed there would go with the comparison
    m_permission->setChecked(document != nullptr && document->isReadOnlyOnDisk());
    m_permission->setEnabled(document != nullptr && !document->isNew() && QFileInfo::exists(document->path()));
}

void ReadOnlyCommands::switchCurrent()
{
    if (Document *document = m_tabs->current(); document != nullptr)
        document->setReadOnly(!document->isReadOnly());
    showState();
}

void ReadOnlyCommands::setAll(bool isReadOnly)
{
    for (Document *document : m_tabs->documents())
        document->setReadOnly(isReadOnly);
}

void ReadOnlyCommands::switchPermission()
{
    Document *document = m_tabs->current();
    if (document == nullptr || document->isNew())
        return;
    const QString path = document->path();
    const bool isGivenBack = document->isReadOnlyOnDisk();
#ifdef Q_OS_WIN
    const std::wstring native = windowsPath(path);
    const wchar_t *name = native.c_str();
    const DWORD now = GetFileAttributesW(name);
    const bool isDone = now != INVALID_FILE_ATTRIBUTES
        && SetFileAttributesW(name, isGivenBack ? now & ~static_cast<DWORD>(FILE_ATTRIBUTE_READONLY) : now | FILE_ATTRIBUTE_READONLY) != 0;
    const QString reason = isDone ? QString() : qt_error_string(static_cast<int>(GetLastError()));
#else
    const QByteArray name = QFile::encodeName(path);
    constexpr mode_t everyone = S_IWUSR | S_IWGRP | S_IWOTH;
    constexpr mode_t permissions = 07777;
    struct stat now{};
    bool isDone = stat(name.constData(), &now) == 0;
    if (isDone && isGivenBack) {
        isDone = chmod(name.constData(), (now.st_mode & permissions) | S_IWUSR | m_taken.value(path)) == 0;
    } else if (isDone) {
        isDone = chmod(name.constData(), now.st_mode & permissions & ~everyone) == 0;
        if (isDone)
            m_taken.insert(path, now.st_mode & everyone);
    }
    const QString reason = isDone ? QString() : QString::fromLocal8Bit(std::strerror(errno));
#endif
    emit document->stateChanged();
    showState();
    if (!isDone)
        m_tell(tr("Read-Only Permission"), tr("The permission of \"%1\" can't be changed: %2.").arg(shownPath(path), reason));
    else if (isGivenBack && document->isReadOnlyOnDisk())
        m_tell(tr("Read-Only Permission"), tr("\"%1\" still can't be written. It may be on a drive that is read-only.").arg(shownPath(path)));
}

} // namespace chrono_text
