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

#include "settings/settings_folder.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTemporaryFile>


// --- Version ------------------------------------------------------------
// settings_folder.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.172: On Windows a file too, not the registry
// v0.3.126: settingsAtStart: what a later start reads before it hands over
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.93: Initial release

namespace chrono_text {

namespace settings_folder {

namespace {

const QString fileName = QStringLiteral("chrono-text.conf");
// Tells a folder that holds our settings from the empty place where a disk should be: the file with the settings can be gone after a factory reset.
const QString mark = QStringLiteral(".chrono-text-settings");

// The way of the system, but always a file: on Windows that way is the registry.
#ifdef Q_OS_WIN
constexpr QSettings::Format fileFormat = QSettings::IniFormat;
#else
constexpr QSettings::Format fileFormat = QSettings::NativeFormat;
#endif

struct State {
    QString folder;                       // empty: home()
    std::unique_ptr<QTemporaryDir> copy;  // of the settings of this computer, while the folder can't be reached
};

State &state()
{
    static State inUse;
    return inUse;
}

struct Choice {
    QString folder;  // empty: this computer
    bool isNew = false;
    QString before = {};  // when it is new: the one until now
    bool takesCopy = false;
};

QString withSlash(const QString &folder)
{
    return folder.endsWith(QLatin1Char('/')) ? folder : folder + QLatin1Char('/');
}

// Not in the folder of the settings itself, which stays as it is.
QString choiceFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/chrono-text/settings-folder.json");
}

Choice keptChoice()
{
    QFile file(choiceFile());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QJsonObject kept = QJsonDocument::fromJson(file.readAll()).object();
    return {.folder = kept.value(QStringLiteral("folder")).toString(), .isNew = kept.value(QStringLiteral("isNew")).toBool(),
            .before = kept.value(QStringLiteral("before")).toString(), .takesCopy = kept.value(QStringLiteral("takesCopy")).toBool()};
}

bool writeFile(const QString &path, const QByteArray &bytes)
{
    QSaveFile file(path);
    return QDir().mkpath(QFileInfo(path).absolutePath()) && file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}

bool keepChoice(const Choice &choice)
{
    const QJsonObject kept{{QStringLiteral("folder"), choice.folder}, {QStringLiteral("isNew"), choice.isNew}, {QStringLiteral("before"), choice.before},
                           {QStringLiteral("takesCopy"), choice.takesCopy}};
    return writeFile(choiceFile(), QJsonDocument(kept).toJson());
}

QString pathOf(const QString &folder)
{
    return folder.isEmpty() ? home() : withSlash(folder);
}

// The place where a disk or a shared folder isn't there now can be an empty folder.
bool isReachable(const QString &folder)
{
    return folder.isEmpty() || (QFileInfo(folder).isReadable() && QFileInfo::exists(pathOf(folder) + mark));
}

bool copyFile(const QString &from, const QString &to)
{
    QFile file(from);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QByteArray bytes = file.readAll();
    return file.error() == QFileDevice::NoError && writeFile(to, bytes);
}

// The settings come last: without them the folder counts as one that holds none. A file that is there is only replaced when all were read.
bool copySettings(const QString &from, const QString &to)
{
    for (const QString &name : {QStringLiteral("themes"), QStringLiteral("ui-themes"), QStringLiteral("autoCompletion"), QStringLiteral("functionList")}) {
        QDirIterator files(from + name, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString file = files.next();
            if (!copyFile(file, to + file.mid(from.size())))
                return false;
        }
    }
    for (const QString &name : {QStringLiteral("langs.xml"), fileName}) {
        if (QFileInfo::exists(from + name) && !copyFile(from + name, to + name))
            return false;
    }
    return true;
}

} // namespace

QString home()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/chrono-text/");
}

QString folder()
{
    return state().folder.isEmpty() ? home() : state().folder;
}

QString fileIn(const QString &folder)
{
    return withSlash(folder) + fileName;
}

bool hasSettings(const QString &folder)
{
    return QFileInfo::exists(fileIn(folder));
}

QString chosen()
{
    return keptChoice().folder;
}

bool canTake(const QString &folder)
{
    if (!QDir::isAbsolutePath(folder) || !QDir().mkpath(folder))
        return false;
    QTemporaryFile probe(withSlash(folder) + QStringLiteral(".chrono-text-XXXXXX"));
    return probe.open();
}

bool choose(const QString &folder, bool takesCopy)
{
    const Choice now = keptChoice();
    // While the folder can't be reached the settings are those of this computer.
    const QString before = isAway() ? QString() : now.isNew ? now.before : now.folder;
    const QString wanted = folder.isEmpty() ? QString() : QDir::cleanPath(folder);
    if (wanted == before)
        return keepChoice({.folder = before});
    if (!wanted.isEmpty() && !writeFile(pathOf(wanted) + mark, {}))
        return false;
    return keepChoice({.folder = wanted, .isNew = true, .before = before, .takesCopy = takesCopy});
}

Problem begin()
{
    Choice choice = keptChoice();
    Problem problem;
    if (choice.isNew) {
        const QString from = pathOf(choice.before);
        const QString to = pathOf(choice.folder);
        if (isReachable(choice.folder) && (choice.takesCopy ? isReachable(choice.before) && copySettings(from, to) : hasSettings(to))) {
            choice = {.folder = choice.folder};
        } else {
            problem = {.kind = Problem::Kind::NotMoved, .folder = QDir::cleanPath(to)};
            choice = {.folder = choice.before};
        }
        static_cast<void>(keepChoice(choice));
    }
    if (choice.folder.isEmpty())
        return problem;
    if (isReachable(choice.folder)) {
        state().folder = withSlash(choice.folder);
        return problem;
    }
    state().copy = std::make_unique<QTemporaryDir>();
    state().folder = withSlash(state().copy->path());
    static_cast<void>(copySettings(home(), state().folder));
    return {.kind = Problem::Kind::Unreachable, .folder = choice.folder};
}

std::unique_ptr<QSettings> settings()
{
    return std::make_unique<QSettings>(fileIn(folder()), fileFormat);
}

std::unique_ptr<QSettings> settingsAtStart()
{
    const Choice choice = keptChoice();
    // A new folder that takes a copy gets the settings of the one before.
    const QString wanted = choice.isNew && choice.takesCopy ? choice.before : choice.folder;
    return std::make_unique<QSettings>(fileIn(isReachable(wanted) ? pathOf(wanted) : home()), fileFormat);
}

bool isAway()
{
    return state().copy != nullptr;
}

void end()
{
    state().folder.clear();
    state().copy.reset();
}

} // namespace settings_folder

} // namespace chrono_text
