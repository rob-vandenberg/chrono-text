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
// c_settings_file.cpp 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Initial release

namespace {

constexpr qint64 largestFile = 100 * 1024 * 1024;  // bytes; a file with many themes is a few percent of this
const QString programField = QStringLiteral("program");
const QString versionField = QStringLiteral("version");
const QString settingsField = QStringLiteral("settings");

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

CSettingsFile::Content CSettingsFile::read(const QString &path, const QString &programName)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {Problem::Unreadable, {}, {}, 0};
    if (file.size() > largestFile)
        return {Problem::NoSettings, {}, {}, 0};
    const QByteArray text = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return {Problem::Unreadable, {}, {}, 0};
    const QJsonObject all = QJsonDocument::fromJson(text).object();
    const QString program = all.value(programField).toString();
    // The name is shown to the user: something else than a name is none.
    static const QRegularExpression name(QStringLiteral("^[\\w .+-]{1,60}$"), QRegularExpression::UseUnicodePropertiesOption);
    if (!name.match(program).hasMatch() || !all.value(settingsField).isObject())
        return {Problem::NoSettings, {}, {}, 0};
    Content content;
    content.program = program;
    if (program != programName) {
        content.problem = Problem::OtherProgram;
        return content;
    }
    const QJsonObject settings = all.value(settingsField).toObject();
    for (auto each = settings.begin(); each != settings.end(); ++each) {
        const QJsonValue value = each.value();
        const auto isText = [](const QJsonValue &one) { return one.isString(); };
        const QJsonArray list = value.toArray();
        if (each.key().isEmpty() || value.isNull() || value.isObject() || (value.isArray() && !std::all_of(list.begin(), list.end(), isText)))
            ++content.skipped;
        else if (value.isArray())
            content.values.insert(each.key(), value.toVariant().toStringList());
        else
            content.values.insert(each.key(), value.toVariant());
    }
    return content;
}

bool CSettingsFile::write(const QString &path, const QString &programName, const QSettings &settings)
{
    QJsonObject values;
    for (const QString &key : settings.allKeys())
        values.insert(key, QJsonValue::fromVariant(settings.value(key)));
    const QJsonObject all{{programField, programName}, {versionField, QCoreApplication::applicationVersion()}, {settingsField, values}};
    const QByteArray text = QJsonDocument(all).toJson();
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size() && file.commit();
}

int CSettingsFile::countMissing(const QSettings &given, const QSettings &taken)
{
    const QStringList keys = given.allKeys();
    return static_cast<int>(std::count_if(keys.begin(), keys.end(), [&](const QString &key) {
        return !taken.contains(key) || comparable(given.value(key)) != comparable(taken.value(key));
    }));
}
