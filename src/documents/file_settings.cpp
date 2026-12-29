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

#include "documents/file_settings.h"

#include "documents/encodings.h"
#include "documents/languages.h"

#include <QSettings>
#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// file_settings.cpp 2.0.202

// --- Version history ----------------------------------------------------
// v2.0.202: The recent files are always in a submenu
// v1.2.174: The line ending of the system for a new file
// v0.3.126: More than one instance
// v0.2.92: Backup, large files and dropped folders
// v0.2.90: The extension of session files
// v0.2.85: Links to folders in Folder as Workspace
// v0.1.57: Append extension
// v0.1.55: Initial release

namespace chrono_text {

namespace {

QString keyOf(const char *name)
{
    return QStringLiteral("files/") + QLatin1String(name);
}

// Calls `one` for every value with its name; the numbers with their least and most.
template <typename Settings, typename One>
void forEach(Settings &files, One one)
{
    using Files = FileSettings;
    one("reopen", files.reopensFiles);
    one("restore-unsaved", files.restoresUnsaved);
    one("backup-seconds", files.backupSeconds, Files::leastSeconds, Files::mostSeconds);
    one("show-unreachable", files.showsUnreachable);
    one("open-new", files.opensNewFile);
    one("instances", files.instances, 2);
    one("start-place", files.startFolder, 2);
    one("start-in", files.folder);
    one("watch", files.watch, 2);
    one("reload-without-asking", files.reloadsWithoutAsking);
    one("go-to-last-line", files.goesToLastLine);
    one("detect-character-set", files.detectsCharacterSet);
    one("ask-before-save-all", files.asksBeforeSaveAll);
    one("append-extension", files.appendsExtension);
    one("session-extension", files.sessionExtension);
    one("follow-links", files.followsWorkspaceLinks);
    one("dropped-folder-opens-files", files.opensDroppedFolders);
    one("old-version", files.oldVersion, 2);
    one("old-version-in-folder", files.hasOldVersionFolder);
    one("old-version-folder", files.oldVersionFolder);
    one("limit-large", files.limitsLargeFiles);
    one("large-from", files.largeFrom, 1, Files::mostLargeFrom);
    one("large-without-wrap", files.largeHasNoWrap);
    one("large-matching", files.largeHasMatching);
    one("large-completion", files.largeHasCompletion);
    one("large-same-word", files.largeHasSameWord);
    one("large-links", files.largeHasLinks);
    one("huge-without-asking", files.opensHugeWithoutAsking);
    one("new-line-ending", files.lineEnding, 2);
    one("new-encoding", files.encoding);
    one("ascii-as-utf8", files.opensAsciiAsUtf8);
    one("new-language", files.language);
    one("first-line-names-tab", files.firstLineNamesTab);
    one("recent-files", files.recentFiles, 0, Files::mostRecentFiles);
    one("recent-shown", files.recentShown, 2);
    one("recent-length", files.recentLength, Files::leastPathLength, Files::mostPathLength);
    one("check-recent", files.checksRecentFiles);
}

struct Reader {
    const QSettings &settings;

    void operator()(const char *name, bool &value) const { value = settings.value(keyOf(name), value).toBool(); }
    void operator()(const char *name, QString &value) const { value = settings.value(keyOf(name), value).toString(); }
    void operator()(const char *name, int &value, int least, int most) const
    {
        bool isNumber = false;
        const int kept = settings.value(keyOf(name), value).toInt(&isNumber);
        if (isNumber)
            value = std::clamp(kept, least, most);
    }
    template <typename Choice>
    void operator()(const char *name, Choice &value, int last) const
    {
        bool isNumber = false;
        const int kept = settings.value(keyOf(name), static_cast<int>(value)).toInt(&isNumber);
        if (isNumber && kept >= 0 && kept <= last)
            value = static_cast<Choice>(kept);
    }
};

struct Writer {
    QSettings &settings;

    void operator()(const char *name, bool value) const { settings.setValue(keyOf(name), value); }
    void operator()(const char *name, const QString &value) const { settings.setValue(keyOf(name), value); }
    void operator()(const char *name, int value, int, int) const { settings.setValue(keyOf(name), value); }
    template <typename Choice>
    void operator()(const char *name, Choice value, int) const
    {
        settings.setValue(keyOf(name), static_cast<int>(value));
    }
};

} // namespace

FileSettings::LineEnding &FileSettings::usualLineEnding()
{
#ifdef Q_OS_WIN
    static LineEnding usual = LineEnding::Windows;
#else
    static LineEnding usual = LineEnding::Unix;
#endif
    return usual;
}

FileSettings keptFileSettings(const QSettings *settings)
{
    FileSettings files;
    if (settings == nullptr)
        return files;
    forEach(files, Reader{*settings});
    if (!newFileEncodings().contains(files.encoding))
        files.encoding = FileSettings().encoding;
    if (languages::find(files.language) == nullptr)
        files.language = FileSettings().language;
    return files;
}

void keepFileSettings(QSettings &settings, const FileSettings &files)
{
    forEach(files, Writer{settings});
}

QStringList newFileEncodings()
{
    return QStringList{encodings::ansi, encodings::utf8, encodings::utf8Bom, encodings::utf16BeBom, encodings::utf16LeBom} + encodings::characterSets();
}

} // namespace chrono_text
