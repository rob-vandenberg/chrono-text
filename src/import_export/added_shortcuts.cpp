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

#include "import_export/added_shortcuts.h"

#include "import_export/command_numbers.h"
#include "import_export/imported_shortcuts.h"
#include "import_export/merged_keys.h"
#include "import_export/merged_macros.h"
#include "keyboard_commands.h"

#include <QCoreApplication>
#include <QHash>
#include <QStringList>
#include <QXmlStreamReader>

#include <algorithm>
#include <map>
#include <utility>

// --- Version ------------------------------------------------------------
// added_shortcuts.cpp 2.0.195

// --- Version history ----------------------------------------------------
// v2.0.195: Cut, Copy and Paste have their two keys the other way round there
// v2.0.187: One import and one export for every Chrono program
// v0.2.107: The macros of the file
// v0.2.105: Its keys win, or come in only when they are free
// v0.2.104: What every import of shortcuts does stands in imported_shortcuts
// v0.2.103: A key that starts two keys in a row of another command is used already
// v0.2.97: Initial release

namespace chrono_text {

namespace {

// Names of the format.
const QString rootElement = QStringLiteral("NotepadPlus");

// The key with this code of another system; none for a code that Chrono Text doesn't know.
std::optional<int> keyOf(int code)
{
    if ((code >= '0' && code <= '9') || (code >= 'A' && code <= 'Z'))
        return code;
    if (code >= 96 && code <= 105)
        return (Qt::Key_0 + code - 96) | static_cast<int>(Qt::KeypadModifier);
    if (code >= 112 && code <= 135)
        return Qt::Key_F1 + code - 112;
    static const QHash<int, int> others{
        {8, Qt::Key_Backspace}, {9, Qt::Key_Tab}, {13, Qt::Key_Return}, {27, Qt::Key_Escape}, {32, Qt::Key_Space},
        {33, Qt::Key_PageUp}, {34, Qt::Key_PageDown}, {35, Qt::Key_End}, {36, Qt::Key_Home}, {37, Qt::Key_Left},
        {38, Qt::Key_Up}, {39, Qt::Key_Right}, {40, Qt::Key_Down}, {45, Qt::Key_Insert}, {46, Qt::Key_Delete},
        {106, Qt::Key_Asterisk | static_cast<int>(Qt::KeypadModifier)}, {107, Qt::Key_Plus | static_cast<int>(Qt::KeypadModifier)},
        {109, Qt::Key_Minus | static_cast<int>(Qt::KeypadModifier)}, {110, Qt::Key_Period | static_cast<int>(Qt::KeypadModifier)},
        {111, Qt::Key_Slash | static_cast<int>(Qt::KeypadModifier)}, {186, Qt::Key_Semicolon}, {187, Qt::Key_Equal},
        {188, Qt::Key_Comma}, {189, Qt::Key_Minus}, {190, Qt::Key_Period}, {191, Qt::Key_Slash},
        {192, Qt::Key_QuoteLeft}, {219, Qt::Key_BracketLeft}, {220, Qt::Key_Backslash}, {221, Qt::Key_BracketRight},
        {222, Qt::Key_Apostrophe},
    };
    const auto found = others.constFind(code);
    return found == others.cend() ? std::nullopt : std::optional(*found);
}

AddedShortcuts::Key readKey(const QXmlStreamAttributes &attributes)
{
    bool isNumber = false;
    const int code = attributes.value(QLatin1String("Key")).toInt(&isNumber);
    if (isNumber && code == 0)
        return {};
    const std::optional<int> key = isNumber ? keyOf(code) : std::nullopt;
    if (!key)
        return {std::nullopt, false};
    const auto has = [&attributes](const char *name) { return attributes.value(QLatin1String(name)) == QLatin1String("yes"); };
    Qt::KeyboardModifiers modifiers;
    modifiers.setFlag(Qt::ControlModifier, has("Ctrl"));
    modifiers.setFlag(Qt::AltModifier, has("Alt"));
    modifiers.setFlag(Qt::ShiftModifier, has("Shift"));
    return {QKeySequence(*key | static_cast<int>(modifiers.toInt())), true};
}

void readMenuKeys(QXmlStreamReader &xml, AddedShortcuts &added)
{
    while (xml.readNextStartElement()) {
        if (xml.name() == QLatin1String("Shortcut")) {
            const QXmlStreamAttributes attributes = xml.attributes();
            added.menuKeys.push_back({attributes.value(QLatin1String("id")).toInt(), std::max(0, attributes.value(QLatin1String("nth")).toInt()), readKey(attributes)});
        }
        xml.skipCurrentElement();
    }
}

void readTextAreaKeys(QXmlStreamReader &xml, AddedShortcuts &added)
{
    while (xml.readNextStartElement()) {
        if (xml.name() != QLatin1String("ScintKey")) {
            xml.skipCurrentElement();
            continue;
        }
        const QXmlStreamAttributes attributes = xml.attributes();
        AddedShortcuts::TextAreaKeys command{attributes.value(QLatin1String("ScintID")).toInt(), attributes.value(QLatin1String("menuCmdID")).toInt(), {readKey(attributes)}};
        while (xml.readNextStartElement()) {
            if (xml.name() == QLatin1String("NextKey"))
                command.keys.append(readKey(xml.attributes()));
            xml.skipCurrentElement();
        }
        added.textAreaKeys.push_back(command);
    }
}

void readMacros(QXmlStreamReader &xml, AddedShortcuts &added)
{
    while (xml.readNextStartElement()) {
        if (xml.name() != QLatin1String("Macro")) {
            xml.skipCurrentElement();
            continue;
        }
        const QXmlStreamAttributes attributes = xml.attributes();
        AddedShortcuts::NamedMacro macro{attributes.value(QLatin1String("name")).trimmed().toString(), attributes.value(QLatin1String("FolderName")).trimmed().toString(), readKey(attributes), {}};
        while (xml.readNextStartElement()) {
            if (xml.name() == QLatin1String("Action")) {
                const QXmlStreamAttributes action = xml.attributes();
                bool hasType = false;
                const int type = action.value(QLatin1String("type")).toInt(&hasType);
                macro.actions.append({hasType ? type : -1, action.value(QLatin1String("message")).toInt(), action.value(QLatin1String("wParam")).toLongLong(),
                                      action.value(QLatin1String("lParam")).toLongLong(), action.value(QLatin1String("sParam")).toString()});
            }
            xml.skipCurrentElement();
        }
        added.macros.push_back(macro);
    }
}

int countElements(QXmlStreamReader &xml)
{
    int count = 0;
    while (xml.readNextStartElement()) {
        ++count;
        xml.skipCurrentElement();
    }
    return count;
}

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

// The commands of the file. `missing` becomes the number of those that Chrono Text doesn't have.
std::vector<merged_keys::Change> changesOf(const AddedShortcuts &added, const KeyboardCommands &keyboard, const QHash<QString, QString> &names, int &missing)
{
    std::vector<merged_keys::Change> changes;
    const auto change = [&changes](const QString &id) -> merged_keys::Change & {
        const auto found = std::find_if(changes.begin(), changes.end(), [&id](const merged_keys::Change &each) { return each.id == id; });
        if (found != changes.end())
            return *found;
        changes.push_back({id, {}, {}, {}, {}});
        return changes.back();
    };
    const auto tellUnknown = [&names](merged_keys::Change &changed, const AddedShortcuts::Key &key) {
        if (!key.isKnown && changed.reasons.isEmpty())
            changed.reasons.append(QStringLiteral("%1: %2").arg(names.value(changed.id), text(QT_TRANSLATE_NOOP("Import", "its key isn't known to Chrono Text"))));
    };
    using Change = merged_keys::Change;
    // The keys of a menu item by their place: one the file doesn't name is the default one.
    std::vector<std::pair<QString, std::map<int, AddedShortcuts::Key>>> items;
    QList<int> commands;
    for (const AddedShortcuts::MenuKey &each : added.menuKeys) {
        const QString id = command_numbers::ofMenuItem(each.command);
        if (!names.contains(id)) {
            if (!commands.contains(each.command))
                commands.append(each.command);
            continue;
        }
        auto item = std::find_if(items.begin(), items.end(), [&id](const auto &one) { return one.first == id; });
        if (item == items.end())
            item = items.insert(items.end(), {id, {}});
        item->second[command_numbers::placeOf(each.command, each.place)] = each.key;
    }
    missing = static_cast<int>(commands.size());
    for (const auto &[id, keys] : items) {
        Change &changed = change(id);
        const QList<QKeySequence> defaults = keyboard.defaultKeys(id);
        std::map<int, QKeySequence> order;
        for (int place = 0; place < defaults.size(); ++place) {
            if (keys.contains(place))
                continue;
            changed.rest.append(defaults[place]);
            order[place] = defaults[place];
        }
        for (const auto &[place, key] : keys) {
            if (key.key) {
                changed.fresh.append(*key.key);
                order[place] = *key.key;
            }
            tellUnknown(changed, key);
        }
        for (const auto &[place, key] : order)
            changed.order.append(key);
    }
    for (const AddedShortcuts::TextAreaKeys &each : added.textAreaKeys) {
        const QString id = each.menuItem != 0 ? command_numbers::ofMenuItem(each.menuItem) : command_numbers::ofTextArea(each.command);
        if (!names.contains(id)) {
            ++missing;
            continue;
        }
        Change &changed = change(id);
        changed.rest.clear();  // the file gives all of them
        for (const AddedShortcuts::Key &key : each.keys) {
            if (key.key) {
                changed.fresh.append(*key.key);
                changed.order.append(*key.key);
            }
            tellUnknown(changed, key);
        }
    }
    return changes;
}

} // namespace

std::optional<AddedShortcuts> readAddedShortcuts(const QByteArray &bytes)
{
    QXmlStreamReader xml(bytes);
    if (!xml.readNextStartElement() || xml.name() != rootElement)
        return std::nullopt;
    AddedShortcuts added;
    bool hasPart = false;
    while (xml.readNextStartElement()) {
        const QString part = xml.name().toString();
        bool isPart = true;
        if (part == QLatin1String("InternalCommands"))
            readMenuKeys(xml, added);
        else if (part == QLatin1String("ScintillaKeys"))
            readTextAreaKeys(xml, added);
        else if (part == QLatin1String("Macros"))
            readMacros(xml, added);
        else if (part == QLatin1String("UserDefinedCommands"))
            added.ownCommands += countElements(xml);
        else if (part == QLatin1String("PluginCommands"))
            added.plugins += countElements(xml);
        else {
            xml.skipCurrentElement();
            isPart = false;
        }
        hasPart |= isPart;
    }
    while (!xml.atEnd() && !xml.hasError())
        xml.readNext();
    return hasPart && !xml.hasError() ? std::optional(added) : std::nullopt;
}

CImportedSettings withAdded(const AddedShortcuts &added, const KeyboardCommands &commands)
{
    QHash<QString, QString> names = imported_shortcuts::names(commands);
    int missing = 0;
    std::vector<merged_keys::Change> changes = changesOf(added, commands, names, missing);
    const CShortcutProgram::Keys base = merged_keys::inUse(commands);
    const auto isCommand = [own = names](const QString &id) { return own.contains(id); };
    QList<Macro> macros = commands.macros()->all();
    QStringList leftSteps;
    QStringList leftMacros;
    for (const AddedShortcuts::NamedMacro &each : added.macros) {
        const added_macros::Steps found = added_macros::stepsOf(each.actions, isCommand);
        const QString name = each.name.isEmpty() ? text(QT_TRANSLATE_NOOP("Import", "Macro")) : each.name;
        if (found.steps.isEmpty()) {
            leftMacros.append(QStringLiteral("%1: %2").arg(merged_macros::commandName({{}, name, {}, {}}), text(QT_TRANSLATE_NOOP("Import", "it has no step that Chrono Text can do"))));
            continue;
        }
        if (!found.left.isEmpty())
            leftSteps.append(QStringLiteral("%1: %2").arg(name, found.left.join(QStringLiteral(", "))));
        const merged_macros::Added one = merged_macros::add({{}, name, each.submenu, found.steps}, macros);
        const QString id = KeyboardCommands::macroCommand(one.macro.id);
        names.insert(id, merged_macros::commandName(one.macro));
        merged_keys::Change changed{id, {}, {}, {}, {}};
        if (each.key.key)
            changed.fresh.append(*each.key.key);
        if (!each.key.isKnown)
            changed.reasons.append(QStringLiteral("%1: %2").arg(names.value(id), text(QT_TRANSLATE_NOOP("Import", "its key isn't known to Chrono Text"))));
        if (each.key.key || !each.key.isKnown)
            changes.push_back(changed);
    }
    const merged_keys::Result merged = merged_keys::overwriting(commands, base, changes, names);
    QStringList others;
    for (const auto &[count, sentence] : {std::pair(missing, QT_TRANSLATE_NOOP("Import", "Commands that Chrono Text doesn't have: %1.")),
                                          std::pair(added.plugins, QT_TRANSLATE_NOOP("Import", "Commands of plugins: %1.")),
                                          std::pair(added.ownCommands, QT_TRANSLATE_NOOP("Import", "Own commands: %1."))}) {
        if (count > 0)
            others.append(text(sentence).arg(count));
    }
    CImportedSettings imported = imported_shortcuts::withKeys(commands, merged.keys);
    imported.notes.append(imported_shortcuts::note({merged.taken, merged.left + leftMacros, others, merged_keys::lost(commands, base, merged.keys, names), leftSteps}));
    merged_macros::write(macros, imported);
    return imported;
}

} // namespace chrono_text
