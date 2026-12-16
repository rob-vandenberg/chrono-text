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

#include "import_export/shortcuts_file.h"

#include "custom_texts/custom_texts.h"
#include "keyboard_commands.h"

#include <QJsonArray>
#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// shortcuts_file.cpp 0.2.103

// --- Version history ----------------------------------------------------
// v0.2.103: Shortcuts of two keys in a row
// v0.2.97: Initial release

namespace chrono_text {

namespace {

const QString keysField = QStringLiteral("Keys");
const QString textField = QStringLiteral("Text");
const QString keysGroup = QStringLiteral("keyboard-shortcuts/");
const QString textsGroup = QStringLiteral("custom-texts/");

QJsonArray keysOf(const KeyboardCommands &commands, const QString &id)
{
    QJsonArray keys;
    for (const QKeySequence &key : commands.keys(id))
        keys.append(key.toString(QKeySequence::PortableText));
    return keys;
}

// As the settings keep them; nothing when the value is no list of keys.
std::optional<QString> keysIn(const QJsonValue &value)
{
    if (!value.isArray())
        return std::nullopt;
    QStringList keys;
    for (const QJsonValue &each : value.toArray()) {
        if (!each.isString())
            return std::nullopt;
        keys.append(each.toString().replace(QStringLiteral(", "), QStringLiteral(",")));  // two keys in a row
    }
    return keys.join(QLatin1Char(' '));
}

} // namespace

namespace shortcuts_file {

const QString shortcutsPart = QStringLiteral("Shortcuts");
const QString customTextsPart = QStringLiteral("Custom texts");

QJsonObject parts(const KeyboardCommands &commands)
{
    QJsonObject shortcuts;
    for (const CShortcutProgram::Action &action : commands.actions()) {
        if (!KeyboardCommands::isCustomText(action.id) && commands.keys(action.id) != commands.defaultKeys(action.id))
            shortcuts.insert(action.id, keysOf(commands, action.id));
    }
    QJsonArray texts;
    for (const QVariant &each : commands.ownActions().toList()) {
        const QStringList text = each.toStringList();
        texts.append(QJsonObject{{keysField, keysOf(commands, KeyboardCommands::customTextCommand(text.value(0)))}, {textField, text.value(1)}});
    }
    return {{customTextsPart, texts}, {shortcutsPart, shortcuts}};
}

CImportedSettings read(const QJsonObject &parts, const KeyboardCommands &commands)
{
    CImportedSettings imported;
    const QJsonObject shortcuts = parts.value(shortcutsPart).toObject();
    for (auto each = shortcuts.begin(); each != shortcuts.end(); ++each) {
        if (const std::optional<QString> keys = keysIn(each.value()); keys && !KeyboardCommands::isCustomText(each.key()))
            imported.values.insert(KeyboardCommands::settingsKey(each.key()), *keys);
        else
            ++imported.skipped;
    }
    if (!parts.value(customTextsPart).isArray())
        return imported;
    // The file has no names for the texts: one that is here already, or is one of the first three, stays that one.
    QList<QStringList> known;
    for (const QVariant &each : commands.defaultOwnActions().toList() + commands.ownActions().toList())
        known.append(each.toStringList());
    int count = 0;
    for (const QJsonValue &each : parts.value(customTextsPart).toArray()) {
        const QString text = each.toObject().value(textField).toString();
        const std::optional<QString> keys = keysIn(each.toObject().value(keysField));
        if (text.isEmpty() || !keys) {
            ++imported.skipped;
            continue;
        }
        const auto same = std::find_if(known.cbegin(), known.cend(), [&text](const QStringList &one) { return one.value(1) == text; });
        const QString id = same == known.cend() ? CustomTexts::newId() : same->value(0);
        known.removeIf([&id](const QStringList &one) { return one.value(0) == id; });
        const QString place = textsGroup + QString::number(++count);
        imported.values.insert(place + QStringLiteral("/id"), id);
        imported.values.insert(place + QStringLiteral("/text"), text);
        imported.values.insert(KeyboardCommands::settingsKey(KeyboardCommands::customTextCommand(id)), *keys);
    }
    imported.values.insert(textsGroup + QStringLiteral("size"), count);
    return imported;
}

bool isOne(const QString &key)
{
    return key.startsWith(keysGroup) || key.startsWith(textsGroup);
}

} // namespace shortcuts_file

} // namespace chrono_text
