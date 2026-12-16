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
#include "import_export/imported_shortcuts.h"
#include "import_export/merged_keys.h"
#include "keyboard_commands.h"

#include <QCoreApplication>
#include <QHash>
#include <QJsonArray>
#include <QStringList>
#include <QUrl>

#include <algorithm>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// shortcuts_file.cpp 0.2.105

// --- Version history ----------------------------------------------------
// v0.2.105: An import adds to the shortcuts in use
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

Content read(const QJsonObject &parts)
{
    Content content;
    const QJsonObject shortcuts = parts.value(shortcutsPart).toObject();
    for (auto each = shortcuts.begin(); each != shortcuts.end(); ++each) {
        if (const std::optional<QString> keys = keysIn(each.value()); keys && !KeyboardCommands::isCustomText(each.key()))
            content.commands.append({each.key(), *keys});
        else
            ++content.skipped;
    }
    content.hasTexts = parts.value(customTextsPart).isArray();
    for (const QJsonValue &each : parts.value(customTextsPart).toArray()) {
        const QString text = each.toObject().value(textField).toString();
        if (const std::optional<QString> keys = keysIn(each.toObject().value(keysField)); keys && !text.isEmpty())
            content.texts.append({text, *keys});
        else
            ++content.skipped;
    }
    return content;
}

Content read(const QVariantMap &settings)
{
    Content content;
    for (auto each = settings.cbegin(); each != settings.cend(); ++each) {
        if (!each.key().startsWith(keysGroup))
            continue;
        const QString id = QUrl::fromPercentEncoding(each.key().sliced(keysGroup.size()).toLatin1());
        if (!KeyboardCommands::isCustomText(id))
            content.commands.append({id, each.value().toString()});
    }
    content.hasTexts = settings.contains(textsGroup + QStringLiteral("size"));
    const int count = settings.value(textsGroup + QStringLiteral("size")).toInt();
    for (int place = 1; place <= count && settings.contains(textsGroup + QString::number(place) + QStringLiteral("/text")); ++place) {
        const QString group = textsGroup + QString::number(place);
        const QString id = settings.value(group + QStringLiteral("/id")).toString();
        const QString key = KeyboardCommands::settingsKey(KeyboardCommands::customTextCommand(id));
        content.texts.append({settings.value(group + QStringLiteral("/text")).toString(),
                              settings.contains(key) ? settings.value(key).toString() : KeyboardCommands::keysText(CustomTexts::defaultKeys(id))});
    }
    return content;
}

CImportedSettings values(const Content &content, const KeyboardCommands &commands, ImportChoices choices)
{
    QHash<QString, QString> names = imported_shortcuts::names(commands);
    CShortcutProgram::Keys base = merged_keys::inUse(commands);
    QList<std::pair<QString, QString>> given = content.commands;
    // The custom texts in use: the name and the text. With Clear those of the file are all there are.
    QList<QStringList> texts;
    for (const QVariant &each : commands.ownActions().toList())
        texts.append(each.toStringList());
    if (content.hasTexts) {
        // The file has no names for the texts: one that is here already, or is one of the first three, stays that one.
        QList<QStringList> known = texts;
        for (const QVariant &each : commands.defaultOwnActions().toList()) {
            if (!known.contains(each.toStringList()))
                known.append(each.toStringList());
        }
        if (choices.clears) {
            for (const QStringList &each : std::as_const(texts))
                base.remove(KeyboardCommands::customTextCommand(each.value(0)));
            texts.clear();
        }
        for (const auto &[text, keys] : content.texts) {
            const auto same = std::find_if(known.cbegin(), known.cend(), [&text](const QStringList &one) { return one.value(1) == text; });
            const QString id = same == known.cend() ? CustomTexts::newId() : same->value(0);
            known.removeIf([&id](const QStringList &one) { return one.value(0) == id; });
            if (std::none_of(texts.cbegin(), texts.cend(), [&id](const QStringList &one) { return one.value(0) == id; }))
                texts.append({id, text});
            const QString command = KeyboardCommands::customTextCommand(id);
            if (!names.contains(command))
                names.insert(command, QCoreApplication::translate("chrono_text::KeyboardCommands", "Custom") + QStringLiteral(" \u203a ") + CustomTexts::name(text));
            given.append({command, keys});
        }
    }
    CImportedSettings imported;
    imported.skipped = content.skipped;
    std::vector<merged_keys::Change> changes;
    for (const auto &[id, keys] : std::as_const(given)) {
        if (!names.contains(id)) {
            ++imported.skipped;
            continue;
        }
        changes.push_back({id, KeyboardCommands::keysIn(keys), {}, {}, {}});
        // A key that can't be read.
        if (changes.back().fresh.size() < keys.split(QLatin1Char(' '), Qt::SkipEmptyParts).size())
            ++imported.skipped;
    }
    const merged_keys::Result merged = choices.overwrites ? merged_keys::overwriting(commands, base, changes, names) : merged_keys::adding(commands, base, changes, names);
    for (auto each = merged.keys.cbegin(); each != merged.keys.cend(); ++each)
        imported.values.insert(KeyboardCommands::settingsKey(each.key()), KeyboardCommands::keysText(each.value()));
    imported.notes.append(imported_shortcuts::note({merged.taken, merged.left, {}, merged_keys::lost(commands, base, merged.keys, names)}));
    for (qsizetype place = 0; place < texts.size(); ++place) {
        const QString group = textsGroup + QString::number(place + 1);
        imported.values.insert(group + QStringLiteral("/id"), texts[place].value(0));
        imported.values.insert(group + QStringLiteral("/text"), texts[place].value(1));
    }
    imported.values.insert(textsGroup + QStringLiteral("size"), static_cast<int>(texts.size()));
    return imported;
}

bool isOne(const QString &key)
{
    return key.startsWith(keysGroup) || key.startsWith(textsGroup);
}

} // namespace shortcuts_file

} // namespace chrono_text
