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

#include <QDateTime>
#include <QJsonObject>
#include <QSettings>
#include <QString>
#include <QTemporaryDir>
#include <QVariantMap>

// --- Version ------------------------------------------------------------
// c_settings_file.h 0.2.104

// --- Version history ----------------------------------------------------
// v0.2.104: An import can be cancelled while the file is read
// v0.2.97: The file tells the program, its version and the time under Application and Backup; files of older versions still count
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

// What Import takes out of a file for one window.
struct CImportedSettings {
    bool isCancelled = false;  // by the user; then nothing happens
    QString refusal;      // why nothing is taken, as a sentence for the user; empty when something is
    QVariantMap values;   // as CSettingsPart::load() knows them
    int skipped = 0;      // what the file has and nothing can use
    QStringList notes;    // what the user has to know, each a paragraph
};

// The files of Export and Import: a part of the settings of one program, as JSON text. They hold values only; nothing in them can make a program do
// something. At the top stand Application, Backup and the parts, such as Settings; a file of an older version has all settings under "settings".
namespace CSettingsFile {

enum class Problem { None, Unreadable, NoSettings, OtherProgram };

struct Content {
    Problem problem = Problem::None;
    QString program;     // whose settings they are
    QDateTime created;   // not valid in a file of an older version
    bool isOld = false;  // by an older version: all settings are under settingsPart
    QJsonObject parts;   // by their names
};

extern const QString settingsPart;

Content read(const QString &path, const QString &programName);
// The same from the text of a file.
Content parse(const QByteArray &text, const QString &programName);
// The values of one part: texts, lists of texts, numbers, and yes or no. Adds to `skipped` the values of another kind.
QVariantMap values(const QJsonObject &part, int &skipped);
// The other way around.
QJsonObject part(const QSettings &settings);
// The text of a file with these parts, made now.
QByteArray text(const QString &programName, const QJsonObject &parts);
// The new file replaces an old one when it is whole. Returns why it can't be written, and then the old one stays; empty when it is.
QString write(const QString &path, const QByteArray &text);
// How many of the settings `given` are not, or not with that value, in `taken`.
int countMissing(const QSettings &given, const QSettings &taken);

} // namespace CSettingsFile
