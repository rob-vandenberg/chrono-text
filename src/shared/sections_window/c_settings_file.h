// SPDX-License-Identifier: AGPL-3.0-only
//
// CSettingsFile, the file of Export and Import of the Settings window of every Chrono program.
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

#include <QSettings>
#include <QString>
#include <QTemporaryDir>
#include <QVariantMap>

// --- Version ------------------------------------------------------------
// c_settings_file.h 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Initial release

// Settings that exist for a moment only, never those of the program: what Export writes, and what Import read.
class CPassingSettings
{
public:
    CPassingSettings();
    QSettings &settings() { return m_settings; }

private:
    QTemporaryDir m_folder;
    QSettings m_settings;
};

// The file of Export and Import: the settings of one program, as JSON text. It holds values only; nothing in it can make a program do something.
namespace CSettingsFile {

enum class Problem { None, Unreadable, NoSettings, OtherProgram };

struct Content {
    Problem problem = Problem::None;
    QString program;     // whose settings they are
    QVariantMap values;  // texts, lists of texts, numbers, and yes or no, by their key
    int skipped = 0;     // values of another kind
};

Content read(const QString &path, const QString &programName);
// The new file replaces an old one when it is whole; false when it can't be written, and the old one stays.
bool write(const QString &path, const QString &programName, const QSettings &settings);
// How many of the settings `given` are not, or not with that value, in `taken`.
int countMissing(const QSettings &given, const QSettings &taken);

} // namespace CSettingsFile
