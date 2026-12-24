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

#include "files_on_disk/desktop_programs.h"

#include "files_on_disk/terminal.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QUrl>

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// desktop_programs_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

namespace {

void showFile(const QString &path)
{
    // Windows Explorer takes no sign for a long path.
    const std::wstring name = QDir::toNativeSeparators(path).toStdWString();
    PIDLIST_ABSOLUTE item = nullptr;
    if (SUCCEEDED(SHParseDisplayName(name.c_str(), nullptr, &item, 0, nullptr))) {
        const HRESULT shown = SHOpenFolderAndSelectItems(item, 0, nullptr, 0);
        CoTaskMemFree(item);
        if (SUCCEEDED(shown))
            return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

// Windows itself asks for a program when it has none for this kind of file.
bool open(const QUrl &url)
{
    if (!url.isLocalFile())
        return QDesktopServices::openUrl(url);
    const std::wstring name = QDir::toNativeSeparators(url.toLocalFile()).toStdWString();
    const std::wstring folder = QDir::toNativeSeparators(QFileInfo(url.toLocalFile()).absolutePath()).toStdWString();
    SHELLEXECUTEINFOW wanted{};
    wanted.cbSize = sizeof(wanted);
    wanted.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;  // what goes wrong is told once, by this program
    wanted.lpFile = name.c_str();
    wanted.lpDirectory = folder.c_str();
    wanted.nShow = SW_SHOWNORMAL;
    bool isOpen = ShellExecuteExW(&wanted) != 0;
    if (!isOpen && GetLastError() == ERROR_NO_ASSOCIATION) {
        wanted.lpVerb = L"openas";
        isOpen = ShellExecuteExW(&wanted) != 0;
    }
    return isOpen || GetLastError() == ERROR_CANCELLED;
}

// Only whether it is this program: that is all anybody asks.
QString programFor(const QString &path)
{
    const std::wstring extension = (QLatin1Char('.') + QFileInfo(path).suffix()).toStdWString();
    std::array<wchar_t, 2048> program{};
    auto size = static_cast<DWORD>(program.size());
    if (FAILED(AssocQueryStringW(ASSOCF_NONE, ASSOCSTR_EXECUTABLE, extension.c_str(), nullptr, program.data(), &size)))
        return {};
    const QString found = QDir::cleanPath(QDir::fromNativeSeparators(QString::fromWCharArray(program.data())));
    const bool isOurs = found.compare(QCoreApplication::applicationFilePath(), Qt::CaseInsensitive) == 0;
    return isOurs ? QGuiApplication::desktopFileName() + QStringLiteral(".desktop") : found;
}

} // namespace

Desktop standardDesktop()
{
    return {.open = open,
            .showFile = showFile,
            .openTerminal = openTerminal,
            .moveToTrash = [](const QString &path) { return QFile::moveToTrash(path); },
            .programFor = programFor};
}

bool isProgram(const QString &path)
{
    if (QFileInfo(path).suffix().isEmpty())
        return false;
    const QString extension = QLatin1Char('.') + QFileInfo(path).suffix();
    // Those Windows itself warns for, and those it runs by their name alone.
    if (AssocIsDangerous(extension.toStdWString().c_str()) != FALSE)
        return true;
    if (qEnvironmentVariable("PATHEXT").split(QLatin1Char(';'), Qt::SkipEmptyParts).contains(extension, Qt::CaseInsensitive))
        return true;
    constexpr std::array others{".ps1", ".psm1", ".py", ".pyw", ".sh", ".pl", ".lnk", ".url", ".jar", ".appx", ".msix", ".msixbundle", ".appref-ms"};
    return std::any_of(others.begin(), others.end(), [&extension](const char *each) { return extension.compare(QLatin1String(each), Qt::CaseInsensitive) == 0; });
}

} // namespace chrono_text
