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


#include "shared/sections_window/c_settings_file.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_settings_file.cpp 0.2.97

// --- Version history ----------------------------------------------------
// v0.2.97: The file tells the program, its version and the time under Application and Backup; files of older versions still count
// v0.1.66: Initial release

namespace {

constexpr qint64 largestFile = 100 * 1024 * 1024;  // bytes; a file with many themes is a few percent of this
const QString applicationField = QStringLiteral("Application");
const QString nameField = QStringLiteral("Name");
const QString versionField = QStringLiteral("Version");
const QString backupField = QStringLiteral("Backup");
const QString createdField = QStringLiteral("Created");

// At the top of a file of an older version.
const QString oldProgramField = QStringLiteral("program");
const QString oldSettingsField = QStringLiteral("settings");

// The same for a number, for yes and no, and for their text.
QStringList comparable(const QVariant &value)
{
    return value.typeId() == QMetaType::QStringList || value.typeId() == QMetaType::QVariantList ? value.toStringList() : QStringList(value.toString());
}

} // namespace

CPassingSettings::CPassingSettings()
    : m_settings(m_folder.filePath(QStringLiteral("passing.ini")), QSettings::IniFormat)
{
}

const QString CSettingsFile::settingsPart = QStringLiteral("Settings");

CSettingsFile::Content CSettingsFile::read(const QString &path, const QString &programName)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {Problem::Unreadable, {}, {}, false, {}};
    if (file.size() > largestFile)
        return {Problem::NoSettings, {}, {}, false, {}};
    const QByteArray text = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return {Problem::Unreadable, {}, {}, false, {}};
    return parse(text, programName);
}

CSettingsFile::Content CSettingsFile::parse(const QByteArray &text, const QString &programName)
{
    // An editor can have saved the file with a byte order mark, which the reader of JSON doesn't know.
    const QByteArray mark("\xEF\xBB\xBF");
    QJsonObject all = QJsonDocument::fromJson(text.startsWith(mark) ? text.mid(mark.size()) : text).object();
    const bool isOld = !all.contains(applicationField);
    const QString program = isOld ? all.value(oldProgramField).toString() : all.value(applicationField).toObject().value(nameField).toString();
    Content content;
    content.isOld = isOld;
    content.program = program;
    content.created = QDateTime::fromString(all.value(backupField).toObject().value(createdField).toString(), Qt::ISODate);
    if (isOld && all.value(oldSettingsField).isObject())
        content.parts = {{settingsPart, all.value(oldSettingsField)}};
    if (!isOld) {
        all.remove(applicationField);
        all.remove(backupField);
        content.parts = all;
    }
    // The name is shown to the user: something else than a name is none.
    static const QRegularExpression name(QStringLiteral("^[\\w .+-]{1,60}$"), QRegularExpression::UseUnicodePropertiesOption);
    if (!name.match(program).hasMatch() || content.parts.isEmpty())
        return {Problem::NoSettings, {}, {}, false, {}};
    if (program != programName)
        content.problem = Problem::OtherProgram;
    return content;
}

QVariantMap CSettingsFile::values(const QJsonObject &part, int &skipped)
{
    QVariantMap values;
    for (auto each = part.begin(); each != part.end(); ++each) {
        const QJsonValue value = each.value();
        const auto isText = [](const QJsonValue &one) { return one.isString(); };
        const QJsonArray list = value.toArray();
        if (each.key().isEmpty() || value.isNull() || value.isObject() || (value.isArray() && !std::all_of(list.begin(), list.end(), isText)))
            ++skipped;
        else if (value.isArray())
            values.insert(each.key(), value.toVariant().toStringList());
        else
            values.insert(each.key(), value.toVariant());
    }
    return values;
}

QJsonObject CSettingsFile::part(const QSettings &settings)
{
    QJsonObject values;
    for (const QString &key : settings.allKeys())
        values.insert(key, QJsonValue::fromVariant(settings.value(key)));
    return values;
}

QByteArray CSettingsFile::text(const QString &programName, const QJsonObject &parts)
{
    QJsonObject all = parts;
    all.insert(applicationField, QJsonObject{{nameField, programName}, {versionField, QCoreApplication::applicationVersion()}});
    const QDateTime now = QDateTime::currentDateTime();
    all.insert(backupField, QJsonObject{{createdField, now.toOffsetFromUtc(now.offsetFromUtc()).toString(Qt::ISODate)}});
    return QJsonDocument(all).toJson();
}

QString CSettingsFile::write(const QString &path, const QByteArray &text)
{
    QSaveFile file(path);
    const bool isWritten = file.open(QIODevice::WriteOnly) && file.write(text) == text.size() && file.commit();
    return isWritten ? QString() : file.errorString();
}

int CSettingsFile::countMissing(const QSettings &given, const QSettings &taken)
{
    const QStringList keys = given.allKeys();
    return static_cast<int>(std::count_if(keys.begin(), keys.end(), [&](const QString &key) {
        return !taken.contains(key) || comparable(given.value(key)) != comparable(taken.value(key));
    }));
}
