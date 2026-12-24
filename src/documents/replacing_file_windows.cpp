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

#include "documents/replacing_file.h"

#include "files_on_disk/windows_path.h"

#include <QFileInfo>
#include <QRandomGenerator>

#include <windows.h>

#include <fcntl.h>
#include <io.h>

// --- Version ------------------------------------------------------------
// replacing_file_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

namespace {

constexpr DWORD everyShare = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;

// Whether this user may change the text of the file that is there now.
bool mayChange(const QString &path)
{
    const HANDLE file = CreateFileW(windowsPath(path).c_str(), GENERIC_WRITE, everyShare, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    CloseHandle(file);
    return true;
}

// Whether everything written has reached the disk. A few disks of the network don't know the question: there the writing itself has to do.
bool isOnDisk(HANDLE file)
{
    if (FlushFileBuffers(file) != 0)
        return true;
    const DWORD problem = GetLastError();
    return problem == ERROR_INVALID_FUNCTION || problem == ERROR_NOT_SUPPORTED;
}

} // namespace

ReplacingFile::ReplacingFile(const QString &path)
    : m_path(path)
{
    const QFileInfo info(path);
    if (const QString real = info.canonicalFilePath(); info.isSymbolicLink() && !real.isEmpty())
        m_path = real;
}

ReplacingFile::~ReplacingFile()
{
    close();
    removeNew();
}

bool ReplacingFile::openAt(const QString &path, bool isNew)
{
    const HANDLE file = CreateFileW(windowsPath(path).c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, nullptr, isNew ? CREATE_NEW : TRUNCATE_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    const int number = _open_osfhandle(reinterpret_cast<intptr_t>(file), _O_BINARY);
    if (number < 0) {
        CloseHandle(file);
        return false;
    }
    if (QFile::open(number, QIODevice::WriteOnly, QFileDevice::AutoCloseHandle))
        return true;
    _close(number);
    return false;
}

bool ReplacingFile::open(OpenMode mode)
{
    Q_UNUSED(mode)
    if (QFileInfo::exists(m_path) && !mayChange(m_path))
        return false;
    constexpr int tries = 100;
    for (int number = 0; number < tries; ++number) {
        const QString beside = m_path + QStringLiteral(".%1").arg(QRandomGenerator::global()->generate(), 8, 16, QLatin1Char('0'));
        if (openAt(beside, true)) {
            m_new = beside;
            return true;
        }
        if (GetLastError() != ERROR_FILE_EXISTS)
            break;
    }
    return m_mayWriteDirectly && QFileInfo::exists(m_path) && openAt(m_path, false);
}

void ReplacingFile::removeNew()
{
    if (!m_new.isEmpty())
        DeleteFileW(windowsPath(m_new).c_str());
    m_new.clear();
}

void ReplacingFile::cancelWriting()
{
    m_isCancelled = true;
    close();
    removeNew();
}

// The complete text is on the disk already, so only its bytes go over. The old file gets its new size before that: when the disk has no room for it,
// nothing of the old text is touched. When something else goes wrong halfway, as a network that is gone, the complete text stays beside it.
bool ReplacingFile::writeIntoOld()
{
    QFile from(m_new);
    if (!from.open(QIODevice::ReadOnly))
        return false;
    const HANDLE to = CreateFileW(windowsPath(m_path).c_str(), GENERIC_WRITE, everyShare, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (to == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER before{};
    LARGE_INTEGER wanted{};
    wanted.QuadPart = from.size();
    const LARGE_INTEGER start{};
    const auto takesSize = [to](const LARGE_INTEGER &size) { return SetFilePointerEx(to, size, nullptr, FILE_BEGIN) != 0 && SetEndOfFile(to) != 0; };
    if (GetFileSizeEx(to, &before) == 0 || (wanted.QuadPart > before.QuadPart && !takesSize(wanted))) {
        takesSize(before);
        CloseHandle(to);
        return false;
    }
    constexpr qint64 part = 1 << 20;
    bool isWritten = SetFilePointerEx(to, start, nullptr, FILE_BEGIN) != 0;
    while (isWritten && !from.atEnd()) {
        const QByteArray bytes = from.read(part);
        DWORD done = 0;
        isWritten = !bytes.isEmpty() && WriteFile(to, bytes.constData(), static_cast<DWORD>(bytes.size()), &done, nullptr) != 0 && done == static_cast<DWORD>(bytes.size());
    }
    isWritten = isWritten && SetEndOfFile(to) != 0 && isOnDisk(to);
    isWritten = CloseHandle(to) != 0 && isWritten;
    if (!isWritten)
        m_new.clear();  // it stays
    return isWritten;
}

bool ReplacingFile::commit()
{
    if (m_isCancelled || !isOpen())
        return false;
    bool isWritten = flush() && error() == QFileDevice::NoError;
    isWritten = isWritten && isOnDisk(reinterpret_cast<HANDLE>(_get_osfhandle(handle())));
    close();
    if (m_new.isEmpty())
        return isWritten;  // written directly
    if (isWritten) {
        const std::wstring old = windowsPath(m_path);
        const std::wstring now = windowsPath(m_new);
        const bool isThere = QFileInfo::exists(m_path);
        if (isThere && ReplaceFileW(old.c_str(), now.c_str(), nullptr, 0, nullptr, nullptr) != 0) {
            m_new.clear();  // it has the name of the old one now
        } else if (QFileInfo::exists(m_path)) {
            isWritten = writeIntoOld();
        } else {
            // Also when Windows took the old file away and then could not give the new one its name.
            isWritten = MoveFileExW(now.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
            if (!isWritten && isThere)
                m_new.clear();  // it stays: nothing else holds the text
        }
    }
    if (isWritten && !m_new.isEmpty() && !QFileInfo::exists(m_new))
        m_new.clear();
    removeNew();
    return isWritten;
}

} // namespace chrono_text
