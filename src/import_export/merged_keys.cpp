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

#include "import_export/merged_keys.h"

#include "keyboard_commands.h"
#include "chrono/sections_window/c_key_pairs.h"
#include "chrono/sections_window/pages/c_key_question.h"

#include <QCoreApplication>
#include <QHash>

#include <algorithm>

// --- Version ------------------------------------------------------------
// merged_keys.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.110: A macro that has a key keeps it when a file only adds
// v0.2.105: Initial release

namespace chrono_text {

namespace merged_keys {

namespace {

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

// The questions about two commands. One that isn't there yet is a custom text, for which the rules of the main window count, as for this command.
class Rules
{
public:
    explicit Rules(const KeyboardCommands &commands)
        : m_commands(commands)
    {
        for (const CShortcutProgram::Action &action : commands.actions())
            m_known.insert(action.id);
    }

    bool isReserved(const QString &id, const QKeySequence &key) const
    {
        return m_commands.isReserved(asKnown(id), key) || key[0].key() == Qt::Key_Escape || key[1].key() == Qt::Key_Escape;
    }
    bool isInTheWay(const QString &id, const QKeySequence &key, const QString &otherId, const QKeySequence &other) const
    {
        return m_commands.isInTheWay(key, other) && (id == otherId || !m_commands.mayShareKey(asKnown(id), asKnown(otherId)));
    }
    bool isSameKey(const QKeySequence &a, const QKeySequence &b) const { return m_commands.isSameKey(a, b); }
    // The command that has the key, or another shortcut that it can't stand beside; empty when it is free.
    // The command itself can have it too, unless only others are asked for.
    QString ownerOf(const CShortcutProgram::Keys &keys, const QString &id, const QKeySequence &key, bool isOther = false) const
    {
        for (auto each = keys.cbegin(); each != keys.cend(); ++each) {
            if (!(isOther && each.key() == id) && std::any_of(each->cbegin(), each->cend(), [&](const QKeySequence &own) { return isInTheWay(each.key(), own, id, key); }))
                return each.key();
        }
        return {};
    }

private:
    QString asKnown(const QString &id) const { return m_known.contains(id) ? id : QStringLiteral("File/New"); }

    const KeyboardCommands &m_commands;
    QSet<QString> m_known;
};

QString line(const QHash<QString, QString> &names, const QString &id, const QString &reason)
{
    return QStringLiteral("%1: %2").arg(names.value(id), reason);
}

QString reservedLine(const QHash<QString, QString> &names, const QString &id, const QKeySequence &key)
{
    return line(names, id, text(QT_TRANSLATE_NOOP("Import", "%1 is reserved")).arg(CKeyQuestion::text(key)));
}

// `keys` are those of the owner: when only the first of two keys is in the way, that one is named.
QString usedLine(const QHash<QString, QString> &names, const Rules &rules, const QString &id, const QKeySequence &key, const QString &owner, const QList<QKeySequence> &keys)
{
    const bool hasIt = std::any_of(keys.cbegin(), keys.cend(), [&](const QKeySequence &own) { return rules.isSameKey(own, key); });
    return line(names, id, text(QT_TRANSLATE_NOOP("Import", "%1 is already used by %2")).arg(CKeyQuestion::text(hasIt ? key : CKeyPairs::firstOf(key)), names.value(owner)));
}

} // namespace

CShortcutProgram::Keys inUse(const KeyboardCommands &commands)
{
    CShortcutProgram::Keys keys;
    for (const CShortcutProgram::Action &action : commands.actions())
        keys.insert(action.id, commands.keys(action.id));
    return keys;
}

Result overwriting(const KeyboardCommands &commands, const CShortcutProgram::Keys &base, const std::vector<Change> &changes, const QHash<QString, QString> &names)
{
    const Rules rules(commands);
    Result result;
    QStringList refused;
    CShortcutProgram::Keys accepted;
    std::vector<const Change *> used;
    for (const Change &change : changes) {
        QList<QKeySequence> own;
        QStringList reasons = change.reasons;
        for (const QKeySequence &key : change.fresh) {
            if (rules.isReserved(change.id, key)) {
                reasons.append(reservedLine(names, change.id, key));
            } else if (const QString owner = rules.ownerOf(accepted, change.id, key); !owner.isEmpty()) {
                reasons.append(usedLine(names, rules, change.id, key, owner, accepted.value(owner)));
            } else if (std::none_of(own.cbegin(), own.cend(), [&](const QKeySequence &each) { return rules.isInTheWay(change.id, each, change.id, key); })) {
                own.append(key);
            }
        }
        if (own.isEmpty() && !reasons.isEmpty()) {
            result.left += reasons;
            continue;
        }
        refused += reasons;
        accepted.insert(change.id, own);
        used.push_back(&change);
        // Without any key is something to take over too.
        if (!own.isEmpty() || change.rest.isEmpty() || change.rest != base.value(change.id))
            ++result.taken;
    }
    result.left += refused;
    result.keys = base;
    for (auto each = result.keys.begin(); each != result.keys.end(); ++each)
        each->removeIf([&](const QKeySequence &own) { return !rules.ownerOf(accepted, each.key(), own).isEmpty(); });
    for (auto each = accepted.cbegin(); each != accepted.cend(); ++each)
        result.keys.insert(each.key(), each.value());
    for (const Change *change : used) {
        QList<QKeySequence> &own = result.keys[change->id];
        for (const QKeySequence &key : change->rest) {
            if (rules.ownerOf(result.keys, change->id, key).isEmpty())
                own.append(key);
        }
        if (!change->order.isEmpty())
            std::stable_sort(own.begin(), own.end(), [change](const QKeySequence &a, const QKeySequence &b) { return change->order.indexOf(a) < change->order.indexOf(b); });
    }
    return result;
}

Result adding(const KeyboardCommands &commands, const CShortcutProgram::Keys &base, const std::vector<Change> &changes, const QHash<QString, QString> &names)
{
    const Rules rules(commands);
    Result result;
    result.keys = base;
    for (const Change &change : changes) {
        QList<QKeySequence> &own = result.keys[change.id];
        result.left += change.reasons;
        bool hasSome = false;
        for (const QKeySequence &key : change.fresh) {
            if (std::any_of(own.cbegin(), own.cend(), [&](const QKeySequence &each) { return rules.isSameKey(each, key); })) {
                hasSome = true;
            } else if (commands.hasOneKey(change.id) && !own.isEmpty()) {
                result.left.append(line(names, change.id, text(QT_TRANSLATE_NOOP("Import", "it has the key %1 already")).arg(CKeyQuestion::text(own.constFirst()))));
            } else if (rules.isReserved(change.id, key)) {
                result.left.append(reservedLine(names, change.id, key));
            } else if (const QString owner = rules.ownerOf(result.keys, change.id, key); !owner.isEmpty()) {
                result.left.append(usedLine(names, rules, change.id, key, owner, result.keys.value(owner)));
            } else {
                own.append(key);
                hasSome = true;
            }
        }
        if (hasSome)
            ++result.taken;
    }
    return result;
}

QStringList lost(const KeyboardCommands &commands, const CShortcutProgram::Keys &before, const CShortcutProgram::Keys &after, const QHash<QString, QString> &names,
                 const std::function<bool(const QString &id, const QKeySequence &key)> &isUnusable)
{
    const Rules rules(commands);
    QStringList lines;
    for (const CShortcutProgram::Action &action : commands.actions()) {
        const QString &id = action.id;
        const auto now = after.constFind(id);
        if (now == after.cend())
            continue;  // a text that isn't there any more
        QStringList gone;
        for (const QKeySequence &key : before.value(id)) {
            const bool isThere = std::any_of(now->cbegin(), now->cend(), [&](const QKeySequence &own) { return rules.isSameKey(own, key); });
            if (!isThere && (!rules.ownerOf(after, id, key, true).isEmpty() || (isUnusable && isUnusable(id, key))))
                gone.append(CKeyQuestion::text(key));
        }
        if (!gone.isEmpty())
            lines.append(line(names, id, gone.join(QStringLiteral(", "))));
    }
    return lines;
}

} // namespace merged_keys

} // namespace chrono_text
