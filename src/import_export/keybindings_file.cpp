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

#include "c_message_box.h"
#include "import_export/imported_shortcuts.h"
#include "import_export/keybinding_keys.h"
#include "import_export/ready_made_shortcuts.h"
#include "keyboard_commands.h"
#include "shared/sections_window/pages/c_key_question.h"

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
// keybindings_file.cpp 0.2.104

// --- Version history ----------------------------------------------------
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
class Adding
{
public:
    Adding(const Content &content, const KeyboardCommands &commands, Base base);

    CImportedSettings result() const;

private:
    // A command in the file.
    struct Change {
        QString id;
        QList<QKeySequence> before;    // in the shortcuts that it is added to
        QList<QKeySequence> kept;      // of those, what the file leaves
        QList<QKeySequence> fresh;     // from the file
        QList<QKeySequence> accepted;  // of those, what the command gets
    };
    void read(const Line &line);
    Change &change(const QString &id);
    bool isInTheWay(const QString &id, const QKeySequence &key, const QString &otherId, const QKeySequence &other) const;
    // Gives the keys of the file; false when a command gets none of its new ones, and stays as it is.
    bool give();
    // The command that keeps the key for itself; empty when none does.
    QString ownerOf(const Change &change, const QKeySequence &key) const;
    QString line(const QString &id, const QString &reason) const { return QStringLiteral("%1: %2").arg(m_names.value(id), reason); }

    const KeyboardCommands &m_commands;
    QHash<QString, QString> m_names;
    bool m_wins;
    CShortcutProgram::Keys m_base;
    CShortcutProgram::Keys m_keys;  // of every command, with the file
    std::vector<Change> m_changes;
    QStringList m_left;       // lines that aren't taken over
    QStringList m_unchanged;  // commands that stay as they are
    QStringList m_refused;    // keys that a command doesn't get
    QSet<QString> m_missing;  // commands that Chrono Text doesn't have
    int m_unreadable;
};

Adding::Adding(const Content &content, const KeyboardCommands &commands, Base base)
    : m_commands(commands)
    , m_names(imported_shortcuts::names(commands))
    , m_wins(base == Base::ReadyMade)
    , m_unreadable(content.unreadable)
{
    if (m_wins) {
        m_base = ready_made_shortcuts::keys(commands);
    } else {
        for (const CShortcutProgram::Action &action : commands.actions())
            m_base.insert(action.id, commands.keys(action.id));
    }
    for (const Line &each : content.lines)
        read(each);
    // A command that stays as it is keeps its keys, and those can be in the way of another: so once more, until every command has its own.
    while (!give()) { }
}

Adding::Change &Adding::change(const QString &id)
{
    const auto found = std::find_if(m_changes.begin(), m_changes.end(), [&id](const Change &each) { return each.id == id; });
    if (found != m_changes.end())
        return *found;
    m_changes.push_back({id, m_base.value(id), m_base.value(id), {}, {}});
    return m_changes.back();
}

bool Adding::isInTheWay(const QString &id, const QKeySequence &key, const QString &otherId, const QKeySequence &other) const
{
    return m_commands.isInTheWay(key, other) && (id == otherId || !m_commands.mayShareKey(id, otherId));
}

void Adding::read(const Line &each)
{
    const QString id = ready_made_shortcuts::commandOf(each.command);
    if (!m_names.contains(id)) {
        if (!each.isRemoval)
            m_missing.insert(each.command);
        return;
    }
    const auto refuse = [&](const QString &reason) {
        if (const QString left = line(id, reason); !m_left.contains(left))
            m_left.append(left);
    };
    const QString shown = each.key.size() > longestKey ? each.key.left(longestKey) + QStringLiteral("…") : each.key;
    if (!isForTheText(each.when))
        return refuse(text(QT_TRANSLATE_NOOP("Import", "%1 works only under a condition in VS Code")).arg(shown));
    if (each.hasArguments)
        return refuse(text(QT_TRANSLATE_NOOP("Import", "%1 gives the command arguments")).arg(shown));
    if (each.isRemoval && each.key.isEmpty()) {
        Change &changed = change(id);
        changed.kept.clear();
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
        Change &changed = change(id);
        changed.kept.removeIf(isSame);
        changed.fresh.removeIf(isSame);
        return;
    }
    // A later line wins.
    for (Change &other : m_changes)
        other.fresh.removeIf([&](const QKeySequence &own) { return isInTheWay(other.id, own, id, keys.keys); });
    change(id).fresh.append(keys.keys);
}

QString Adding::ownerOf(const Change &change, const QKeySequence &key) const
{
    for (auto each = m_keys.cbegin(); each != m_keys.cend(); ++each) {
        const auto isInItsWay = [&](const QKeySequence &own) { return isInTheWay(each.key(), own, change.id, key); };
        // The command itself gets the new key in place of its own.
        if (each.key() != change.id && std::any_of(each->cbegin(), each->cend(), isInItsWay))
            return each.key();
    }
    return {};
}

bool Adding::give()
{
    m_keys = m_base;
    m_refused.clear();
    for (const Change &each : m_changes)
        m_keys[each.id] = each.kept;
    for (auto each = m_changes.begin(); each != m_changes.end(); ++each) {
        each->accepted.clear();
        QStringList reasons;
        for (const QKeySequence &key : std::as_const(each->fresh)) {
            QString shown = CKeyQuestion::text(key);
            if (m_commands.isReserved(each->id, key) || key[0].key() == Qt::Key_Escape || key[1].key() == Qt::Key_Escape) {
                reasons.append(line(each->id, text(QT_TRANSLATE_NOOP("Import", "%1 is reserved")).arg(shown)));
            } else if (const QString owner = m_wins ? QString() : ownerOf(*each, key); !owner.isEmpty()) {
                const QList<QKeySequence> owners = m_keys.value(owner);
                if (std::none_of(owners.cbegin(), owners.cend(), [&](const QKeySequence &own) { return m_commands.isSameKey(own, key); }))
                    shown = CKeyQuestion::text(CKeyPairs::firstOf(key));
                reasons.append(line(each->id, text(QT_TRANSLATE_NOOP("Import", "%1 is already used by %2")).arg(shown, m_names.value(owner))));
            } else {
                each->accepted.append(key);
            }
        }
        if (each->accepted.isEmpty() && !reasons.isEmpty()) {
            m_unchanged += reasons;
            m_changes.erase(each);
            return false;
        }
        m_refused += reasons;
    }
    for (const Change &each : m_changes) {
        for (const QKeySequence &key : each.accepted) {
            for (auto other = m_keys.begin(); other != m_keys.end(); ++other)
                other->removeIf([&](const QKeySequence &own) { return isInTheWay(other.key(), own, each.id, key); });
        }
    }
    for (const Change &each : m_changes) {
        // The menu shows the first: what the user chose.
        m_keys[each.id] = each.accepted + m_keys.value(each.id);
    }
    return true;
}

CImportedSettings Adding::result() const
{
    QStringList counted;
    if (!m_missing.isEmpty())
        counted.append(text(QT_TRANSLATE_NOOP("Import", "Commands that Chrono Text doesn't have: %1.")).arg(m_missing.size()));
    if (m_unreadable > 0)
        counted.append(text(QT_TRANSLATE_NOOP("Import", "Lines that aren't a shortcut: %1.")).arg(m_unreadable));
    const auto taken = std::count_if(m_changes.begin(), m_changes.end(), [this](const Change &each) { return !each.accepted.isEmpty() || each.kept != each.before; });
    CImportedSettings imported = imported_shortcuts::withKeys(m_commands, m_keys);
    imported.notes.append(imported_shortcuts::note(taken, m_left + m_unchanged + m_refused, counted));
    return imported;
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

CImportedSettings values(const Content &content, const KeyboardCommands &commands, Base base)
{
    return Adding(content, commands, base).result();
}

std::optional<Base> askBase(const KeyboardCommands &commands, QWidget *parent)
{
    if (ready_made_shortcuts::isInUse(commands))
        return Base::ReadyMade;
    CMessageBox ask(CMessageBox::Question, text(QT_TRANSLATE_NOOP("Import", "Import Keyboard Shortcuts")),
                    text(QT_TRANSLATE_NOOP("Import", "This file holds only the shortcuts that were changed in VS Code. Load the default shortcuts of VS Code first?")),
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
