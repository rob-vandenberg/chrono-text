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

#include "import_export/keybindings_file.h"

#include "chrono/message_box/c_message_box.h"
#include "import_export/imported_shortcuts.h"
#include "import_export/keybinding_keys.h"
#include "import_export/merged_keys.h"
#include "import_export/ready_made_shortcuts.h"
#include "keyboard_commands.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// keybindings_file.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.105: Its keys win, or come in only when they are free; no text on the screen names the other editor
// v0.2.104: Initial release

namespace chrono_text {

namespace keybindings_file {

namespace {

constexpr qsizetype longestKey = 40;  // of a key that isn't known, in the message

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

// Plain JSON: without comments, and without a comma that has nothing behind it.
QByteArray plainJson(const QByteArray &bytes)
{
    QByteArray plain;
    plain.reserve(bytes.size());
    qsizetype comma = -1;  // where the last one stands in `plain`, when only white space came since
    bool isInText = false;
    for (qsizetype at = bytes.startsWith("\xEF\xBB\xBF") ? 3 : 0; at < bytes.size(); ++at) {
        const char sign = bytes[at];
        const char next = at + 1 < bytes.size() ? bytes[at + 1] : '\0';
        if (isInText) {
            plain.append(sign);
            if (sign == '\\' && next != '\0') {
                plain.append(next);
                ++at;
            }
            isInText = sign != '"';
        } else if (sign == '/' && next == '/') {
            const qsizetype end = bytes.indexOf('\n', at);
            at = end < 0 ? bytes.size() : end - 1;
        } else if (sign == '/' && next == '*') {
            const qsizetype end = bytes.indexOf("*/", at + 2);
            if (end < 0)
                return {};
            at = end + 1;
        } else {
            const bool isEmpty = sign == ' ' || sign == '\t' || sign == '\r' || sign == '\n';
            if ((sign == ']' || sign == '}') && comma >= 0)
                plain[comma] = ' ';
            if (!isEmpty)
                comma = sign == ',' ? plain.size() : -1;
            isInText = sign == '"';
            plain.append(sign);
        }
    }
    return plain;
}

// Whether the line counts while the keyboard is in a text that can be changed, and needs nothing else.
bool isForTheText(const QString &when)
{
    static const QSet<QString> known{QString(), QStringLiteral("editorTextFocus"), QStringLiteral("editorFocus"), QStringLiteral("textInputFocus"),
                                     QStringLiteral("inputFocus"), QStringLiteral("!editorReadonly")};
    static const QRegularExpression between(QStringLiteral("&&|\\|\\|"));
    const QStringList conditions = when.split(between);
    return std::all_of(conditions.cbegin(), conditions.cend(), [](const QString &each) { return known.contains(each.trimmed()); })
           && (conditions.size() == 1 || !conditions.contains(QString()));
}

// What the lines do with the keys.
class Lines
{
public:
    Lines(const Content &content, const KeyboardCommands &commands, const CShortcutProgram::Keys &base);

    const std::vector<merged_keys::Change> &changes() const { return m_changes; }
    const QHash<QString, QString> &names() const { return m_names; }
    QString note(const merged_keys::Result &merged, const QStringList &lost) const;

private:
    void read(const Line &line);
    merged_keys::Change &change(const QString &id);

    const KeyboardCommands &m_commands;
    const CShortcutProgram::Keys &m_base;
    QHash<QString, QString> m_names;
    std::vector<merged_keys::Change> m_changes;
    QStringList m_left;       // lines that aren't taken over
    QSet<QString> m_missing;  // commands that Chrono Text doesn't have
    int m_unreadable;
};

Lines::Lines(const Content &content, const KeyboardCommands &commands, const CShortcutProgram::Keys &base)
    : m_commands(commands)
    , m_base(base)
    , m_names(imported_shortcuts::names(commands))
    , m_unreadable(content.unreadable)
{
    for (const Line &each : content.lines)
        read(each);
}

merged_keys::Change &Lines::change(const QString &id)
{
    const auto found = std::find_if(m_changes.begin(), m_changes.end(), [&id](const merged_keys::Change &each) { return each.id == id; });
    if (found != m_changes.end())
        return *found;
    m_changes.push_back({id, {}, m_base.value(id), {}, {}});
    return m_changes.back();
}

void Lines::read(const Line &each)
{
    const QString id = ready_made_shortcuts::commandOf(each.command);
    if (!m_names.contains(id)) {
        if (!each.isRemoval)
            m_missing.insert(each.command);
        return;
    }
    const auto refuse = [&](const QString &reason) {
        if (const QString left = QStringLiteral("%1: %2").arg(m_names.value(id), reason); !m_left.contains(left))
            m_left.append(left);
    };
    const QString shown = each.key.size() > longestKey ? each.key.left(longestKey) + QStringLiteral("…") : each.key;
    if (!isForTheText(each.when))
        return refuse(text(QT_TRANSLATE_NOOP("Import", "%1 works only under a condition in that program")).arg(shown));
    if (each.hasArguments)
        return refuse(text(QT_TRANSLATE_NOOP("Import", "%1 gives the command arguments")).arg(shown));
    if (each.isRemoval && each.key.isEmpty()) {
        merged_keys::Change &changed = change(id);
        changed.rest.clear();
        changed.fresh.clear();
        return;
    }
    const keybinding_keys::Keys keys = keybinding_keys::read(each.key);
    if (keys.problem == keybinding_keys::Problem::TooMany)
        return refuse(text(QT_TRANSLATE_NOOP("Import", "%1 has more than two keys")).arg(shown));
    if (keys.problem == keybinding_keys::Problem::Unknown)
        return refuse(text(QT_TRANSLATE_NOOP("Import", "the key %1 isn't known to Chrono Text")).arg(shown));
    const auto isSame = [&](const QKeySequence &own) { return m_commands.isSameKey(own, keys.keys); };
    if (each.isRemoval) {
        merged_keys::Change &changed = change(id);
        changed.rest.removeIf(isSame);
        changed.fresh.removeIf(isSame);
        return;
    }
    // A later line wins.
    for (merged_keys::Change &other : m_changes) {
        if (id == other.id || !m_commands.mayShareKey(id, other.id))
            other.fresh.removeIf([&](const QKeySequence &own) { return m_commands.isInTheWay(own, keys.keys); });
    }
    change(id).fresh.append(keys.keys);
}

QString Lines::note(const merged_keys::Result &merged, const QStringList &lost) const
{
    QStringList counted;
    if (!m_missing.isEmpty())
        counted.append(text(QT_TRANSLATE_NOOP("Import", "Commands that Chrono Text doesn't have: %1.")).arg(m_missing.size()));
    if (m_unreadable > 0)
        counted.append(text(QT_TRANSLATE_NOOP("Import", "Lines that aren't a shortcut: %1.")).arg(m_unreadable));
    return imported_shortcuts::note({merged.taken, m_left + merged.left, counted, lost});
}

} // namespace

std::optional<Content> read(const QByteArray &bytes)
{
    const QJsonDocument document = QJsonDocument::fromJson(plainJson(bytes));
    if (!document.isArray())
        return std::nullopt;
    Content content;
    for (const QJsonValue &each : document.array()) {
        const QJsonObject object = each.toObject();
        Line line;
        line.command = object.value(QLatin1String("command")).toString().trimmed();
        line.isRemoval = line.command.startsWith(QLatin1Char('-'));
        if (line.isRemoval)
            line.command = line.command.sliced(1).trimmed();
        const QString own = object.value(QLatin1String("linux")).toString();
        line.key = (own.isEmpty() ? object.value(QLatin1String("key")).toString() : own).simplified();
        line.when = object.value(QLatin1String("when")).toString().trimmed();
        line.hasArguments = object.contains(QLatin1String("args"));
        if (line.command.isEmpty() || (line.key.isEmpty() && !line.isRemoval))
            ++content.unreadable;
        else
            content.lines.push_back(line);
    }
    return content.lines.empty() ? std::nullopt : std::optional(content);
}

CImportedSettings values(const Content &content, const KeyboardCommands &commands, Base base, ImportChoices choices)
{
    const CShortcutProgram::Keys inUse = merged_keys::inUse(commands);
    const CShortcutProgram::Keys first = base == Base::ReadyMade ? ready_made_shortcuts::keys(commands) : inUse;
    const Lines lines(content, commands, first);
    merged_keys::Result merged;
    if (choices.overwrites) {
        merged = merged_keys::overwriting(commands, first, lines.changes(), lines.names());
    } else {
        merged = merged_keys::adding(commands, inUse, lines.changes(), lines.names());
        if (base == Base::ReadyMade) {
            // Then what is still free of the set, without the keys that the file takes away. Nobody is told about the others: they aren't in the file.
            std::vector<merged_keys::Change> ofTheSet;
            for (auto each = first.cbegin(); each != first.cend(); ++each) {
                const auto changed = std::find_if(lines.changes().cbegin(), lines.changes().cend(), [&each](const merged_keys::Change &one) { return one.id == each.key(); });
                ofTheSet.push_back({each.key(), changed == lines.changes().cend() ? each.value() : changed->rest, {}, {}, {}});
            }
            merged.keys = merged_keys::adding(commands, merged.keys, ofTheSet, lines.names()).keys;
        }
    }
    CImportedSettings imported = imported_shortcuts::withKeys(commands, merged.keys);
    // A key of the set that does nothing here is gone as well.
    const auto isUnusable = [&](const QString &id, const QKeySequence &key) {
        return base == Base::ReadyMade && !first.value(id).contains(key) && ready_made_shortcuts::isUsed(commands, key);
    };
    imported.notes.append(lines.note(merged, merged_keys::lost(commands, inUse, merged.keys, lines.names(), isUnusable)));
    return imported;
}

std::optional<Base> askBase(const KeyboardCommands &commands, ImportChoices choices, QWidget *parent)
{
    if (!choices.clears && ready_made_shortcuts::isInUse(commands))
        return Base::ReadyMade;
    CMessageBox ask(CMessageBox::Question, text(QT_TRANSLATE_NOOP("Import", "Import Keyboard Shortcuts")),
                    text(QT_TRANSLATE_NOOP("Import", "This file holds only the shortcuts that were changed. Load the default shortcuts of that program first?")),
                    CMessageBox::Yes | CMessageBox::No | CMessageBox::Cancel, parent);
    ask.setDefaultButton(CMessageBox::Yes);
    ask.setEscapeButton(CMessageBox::Cancel);
    switch (ask.exec()) {
    case CMessageBox::Yes:
        return Base::ReadyMade;
    case CMessageBox::No:
        return Base::InUse;
    default:
        return std::nullopt;
    }
}

} // namespace keybindings_file

} // namespace chrono_text
