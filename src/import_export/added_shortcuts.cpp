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
#include "keyboard_commands.h"
#include "shared/sections_window/pages/c_key_question.h"

#include <QCoreApplication>
#include <QHash>
#include <QStringList>
#include <QXmlStreamReader>

#include <algorithm>
#include <map>
#include <utility>

// --- Version ------------------------------------------------------------
// added_shortcuts.cpp 0.2.103

// --- Version history ----------------------------------------------------
// v0.2.103: A key that starts two keys in a row of another command is used already
// v0.2.97: Initial release

namespace chrono_text {

namespace {

constexpr int mostLines = 15;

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

int countElements(QXmlStreamReader &xml)
{
    int count = 0;
    while (xml.readNextStartElement()) {
        ++count;
        xml.skipCurrentElement();
    }
    return count;
}

// A command that gets other keys.
struct Change {
    QString id;
    QList<QKeySequence> fresh;  // from the file
    QList<QKeySequence> rest;   // default keys that the file leaves
    QList<QKeySequence> order;  // of all of them: the menu shows the first
    bool hasUnknown = false;
    QList<QKeySequence> accepted;
};

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

// What the commands get when the whole file is in use.
class Adding
{
public:
    Adding(const AddedShortcuts &added, const KeyboardCommands &commands);

    CImportedSettings result() const;

private:
    struct Owner {
        QString id;
        QKeySequence key;
    };
    void collect(const AddedShortcuts &added);
    Change &change(const QString &id);
    void settle();
    // Gives the changed commands their keys; false when one gets none of its new ones, and stays as it is.
    bool give();
    // The other command that has the key; empty when none has.
    QString ownerOf(const QString &id, const QKeySequence &key) const;
    QString name(const QString &id) const { return m_names.value(id); }
    QString line(const QString &id, const QString &reason) const { return QStringLiteral("%1: %2").arg(name(id), reason); }
    QString note() const;

    const AddedShortcuts &m_added;
    const KeyboardCommands &m_commands;
    QHash<QString, QString> m_names;
    std::vector<Change> m_changes;
    std::vector<Owner> m_owners;
    QStringList m_unchanged;  // why a command stays as it is
    QStringList m_refused;    // why a command gets some of its keys only
    int m_missing = 0;        // commands that Chrono Text doesn't have
};

Adding::Adding(const AddedShortcuts &added, const KeyboardCommands &commands)
    : m_added(added)
    , m_commands(commands)
{
    for (const CShortcutProgram::Action &action : commands.actions())
        m_names.insert(action.id, action.group + QStringLiteral(" \u203a ") + action.name);
    collect(added);
    settle();
}

Change &Adding::change(const QString &id)
{
    const auto found = std::find_if(m_changes.begin(), m_changes.end(), [&id](const Change &each) { return each.id == id; });
    if (found != m_changes.end())
        return *found;
    m_changes.push_back({id, {}, {}, {}, false, {}});
    return m_changes.back();
}

void Adding::collect(const AddedShortcuts &added)
{
    // The keys of a menu item by their place: one the file doesn't name is the default one.
    std::vector<std::pair<QString, std::map<int, AddedShortcuts::Key>>> items;
    QList<int> missing;
    for (const AddedShortcuts::MenuKey &each : added.menuKeys) {
        const QString id = command_numbers::ofMenuItem(each.command);
        if (!m_names.contains(id)) {
            if (!missing.contains(each.command))
                missing.append(each.command);
            continue;
        }
        auto item = std::find_if(items.begin(), items.end(), [&id](const auto &one) { return one.first == id; });
        if (item == items.end())
            item = items.insert(items.end(), {id, {}});
        item->second[each.place] = each.key;
    }
    m_missing = static_cast<int>(missing.size());
    for (const auto &[id, keys] : items) {
        Change &changed = change(id);
        const QList<QKeySequence> defaults = m_commands.defaultKeys(id);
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
            changed.hasUnknown |= !key.isKnown;
        }
        for (const auto &[place, key] : order)
            changed.order.append(key);
    }
    for (const AddedShortcuts::TextAreaKeys &each : added.textAreaKeys) {
        const QString id = each.menuItem != 0 ? command_numbers::ofMenuItem(each.menuItem) : command_numbers::ofTextArea(each.command);
        if (!m_names.contains(id)) {
            ++m_missing;
            continue;
        }
        Change &changed = change(id);
        changed.rest.clear();  // the file gives all of them
        for (const AddedShortcuts::Key &key : each.keys) {
            if (key.key) {
                changed.fresh.append(*key.key);
                changed.order.append(*key.key);
            }
            changed.hasUnknown |= !key.isKnown;
        }
    }
}

void Adding::settle()
{
    // A command that stays as it is keeps its keys, and those can be in the way of another: so once more, until every command has its own.
    while (!give()) { }
}

bool Adding::give()
{
    m_owners.clear();
    m_refused.clear();
    for (const CShortcutProgram::Action &action : m_commands.actions()) {
        if (std::any_of(m_changes.cbegin(), m_changes.cend(), [&action](const Change &each) { return each.id == action.id; }))
            continue;
        for (const QKeySequence &key : m_commands.keys(action.id))
            m_owners.push_back({action.id, key});
    }
    for (auto each = m_changes.begin(); each != m_changes.end(); ++each) {
        each->accepted.clear();
        QStringList reasons;
        if (each->hasUnknown)
            reasons.append(line(each->id, text(QT_TRANSLATE_NOOP("Import", "its key isn't known to Chrono Text"))));
        for (const QKeySequence &key : std::as_const(each->fresh)) {
            const QString shown = CKeyQuestion::text(key);
            if (m_commands.isReserved(each->id, key) || key[0].key() == Qt::Key_Escape) {
                reasons.append(line(each->id, text(QT_TRANSLATE_NOOP("Import", "%1 is reserved")).arg(shown)));
            } else if (const QString owner = ownerOf(each->id, key); !owner.isEmpty()) {
                if (owner != each->id)
                    reasons.append(line(each->id, text(QT_TRANSLATE_NOOP("Import", "%1 is already used by %2")).arg(shown, name(owner))));
            } else {
                each->accepted.append(key);
                m_owners.push_back({each->id, key});
            }
        }
        if (each->accepted.isEmpty() && !reasons.isEmpty()) {
            m_unchanged += reasons;
            m_changes.erase(each);
            return false;
        }
        m_refused += reasons;
    }
    // The default keys that are left, where nothing else has them.
    for (Change &each : m_changes) {
        for (const QKeySequence &key : std::as_const(each.rest)) {
            if (!ownerOf(each.id, key).isEmpty())
                continue;
            each.accepted.append(key);
            m_owners.push_back({each.id, key});
        }
        std::stable_sort(each.accepted.begin(), each.accepted.end(),
                         [&each](const QKeySequence &a, const QKeySequence &b) { return each.order.indexOf(a) < each.order.indexOf(b); });
    }
    return true;
}

QString Adding::ownerOf(const QString &id, const QKeySequence &key) const
{
    const auto found = std::find_if(m_owners.cbegin(), m_owners.cend(), [&](const Owner &each) {
        return m_commands.isInTheWay(each.key, key) && (each.id == id || !m_commands.mayShareKey(each.id, id));
    });
    return found == m_owners.cend() ? QString() : found->id;
}

QString Adding::note() const
{
    QStringList paragraphs{text(QT_TRANSLATE_NOOP("Import", "Shortcuts taken over: %1.")).arg(m_changes.size())};
    const QStringList left = m_unchanged + m_refused;
    if (!left.isEmpty()) {
        QStringList lines{text(QT_TRANSLATE_NOOP("Import", "Not taken over:"))};
        lines += left.mid(0, mostLines);
        if (left.size() > mostLines)
            lines.append(text(QT_TRANSLATE_NOOP("Import", "and %1 more")).arg(left.size() - mostLines));
        paragraphs.append(lines.join(QLatin1Char('\n')));
    }
    QStringList others;
    for (const auto &[count, sentence] : {std::pair(m_missing, QT_TRANSLATE_NOOP("Import", "Commands that Chrono Text doesn't have: %1.")),
                                          std::pair(m_added.plugins, QT_TRANSLATE_NOOP("Import", "Commands of plugins: %1.")),
                                          std::pair(m_added.ownCommands, QT_TRANSLATE_NOOP("Import", "Own commands: %1.")),
                                          std::pair(m_added.macros, QT_TRANSLATE_NOOP("Import", "Macros: %1."))}) {
        if (count > 0)
            others.append(text(sentence).arg(count));
    }
    if (!others.isEmpty())
        paragraphs.append(text(QT_TRANSLATE_NOOP("Import", "Also not taken over:")) + QLatin1Char('\n') + others.join(QLatin1Char('\n')));
    return paragraphs.join(QStringLiteral("\n\n"));
}

CImportedSettings Adding::result() const
{
    CImportedSettings imported;
    CPassingSettings now;
    m_commands.write(now.settings());
    for (const QString &key : now.settings().allKeys())
        imported.values.insert(key, now.settings().value(key));
    for (const Change &each : m_changes)
        imported.values.insert(KeyboardCommands::settingsKey(each.id), KeyboardCommands::keysText(each.accepted));
    imported.notes.append(note());
    return imported;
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
            added.macros += countElements(xml);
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
    return Adding(added, commands).result();
}

} // namespace chrono_text
