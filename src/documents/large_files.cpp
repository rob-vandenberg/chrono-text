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

#include "documents/large_files.h"

#include "documents/document.h"
#include "documents/file_settings.h"

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <QFile>
#endif

// --- Version ------------------------------------------------------------
// large_files.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: The free memory of Windows
// v0.2.92: Initial release

namespace chrono_text {

namespace large_files {

std::optional<LargeFileLimits> limitsFor(qint64 size, const FileSettings &settings)
{
    constexpr qint64 megabyte = 1024 * 1024;
    if (!settings.limitsLargeFiles || size < settings.largeFrom * megabyte)
        return std::nullopt;
    return LargeFileLimits{.hasMatching = settings.largeHasMatching, .hasCompletion = settings.largeHasCompletion,
                           .hasSameWord = settings.largeHasSameWord, .hasLinks = settings.largeHasLinks};
}

void limit(Document *document, qint64 size, const FileSettings &settings)
{
    document->setLimits(limitsFor(size, settings));
    if (document->limits().has_value() && settings.largeHasNoWrap)
        document->setWrapsLines(false);
}

qint64 memoryNeeded(qint64 size)
{
    constexpr qint64 halves = 7;  // three and a half times its size, as measured with 2.1 GB
    return size / 2 * halves;
}

bool fitsInMemory(qint64 size)
{
    constexpr qint64 never = 50'000'000;  // such a small file is no question
    if (size < never)
        return true;
#ifdef Q_OS_WIN
    MEMORYSTATUSEX state{};
    state.dwLength = sizeof(state);
    return GlobalMemoryStatusEx(&state) == 0 || memoryNeeded(size) <= static_cast<qint64>(state.ullAvailPageFile);
#else
    QFile file(QStringLiteral("/proc/meminfo"));
    if (!file.open(QIODevice::ReadOnly))
        return true;
    qint64 free = 0;
    bool isTold = false;
    const QList<QByteArray> lines = file.readAll().split('\n');
    for (const QByteArray &line : lines) {
        const bool isAvailable = line.startsWith("MemAvailable:");
        if (!isAvailable && !line.startsWith("SwapFree:"))
            continue;
        constexpr qint64 kilobyte = 1024;
        const QList<QByteArray> words = line.simplified().split(' ');
        free += words.value(1).toLongLong() * kilobyte;
        isTold = isTold || isAvailable;
    }
    return !isTold || memoryNeeded(size) <= free;
#endif
}

} // namespace large_files

} // namespace chrono_text
