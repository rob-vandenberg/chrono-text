// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyQuestion, which asks for a new key in the Settings window of every Chrono program.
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

#include "shared/sections_window/pages/c_key_question.h"

#include "c_message_box.h"
#include "shared/sections_window/c_key_pairs.h"
#include "shared/sections_window/pages/c_key_dialog.h"

#include <QCoreApplication>

// --- Version ------------------------------------------------------------
// c_key_question.cpp 0.2.103

// --- Version history ----------------------------------------------------
// v0.2.103: The new key stands in a window with OK, and can be two keys in a row; what is in the way of it
// v0.2.97: A program names the messages as its window
// v0.0.31: Initial release

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("CKeyQuestion", text);
}

constexpr qsizetype mostNames = 3;

} // namespace

QKeySequence CKeyQuestion::newKey(QWidget *parent, const QString &action, const Judge &judge)
{
    CKeyDialog dialog(action, judge, parent);
    return dialog.exec() == QDialog::Accepted ? dialog.keys() : QKeySequence();
}

bool CKeyQuestion::reassign(QWidget *parent, const QKeySequence &key, const QKeySequence &owners, const QString &owner, const QString &action, const QString &title)
{
    CMessageBox box(CMessageBox::Question, title.isEmpty() ? tr("Keyboard shortcuts") : title, tr("This key has already been assigned"),
                    CMessageBox::Ok | CMessageBox::Cancel, parent);
    box.setInformativeText(key.count() == owners.count()
                               ? tr("%1 is assigned to \"%2\". Reassign it to \"%3\"?").arg(text(key), owner, action)
                               : tr("%1 is assigned to \"%2\". Take it away there, and give %3 to \"%4\"?").arg(text(owners), owner, text(key), action));
    box.setDefaultButton(CMessageBox::Cancel);
    return box.exec() == CMessageBox::Ok;
}

QString CKeyQuestion::text(const QKeySequence &key)
{
    return key.toString(QKeySequence::NativeText);
}

QString CKeyQuestion::text(const Obstacle &obstacle, const QKeySequence &key)
{
    const QString first = text(CKeyPairs::firstOf(key));
    QStringList quoted;
    for (const QString &name : obstacle.names)
        quoted.append(QStringLiteral("\"%1\"").arg(name));
    const QString names = quoted.join(QStringLiteral(", "));
    switch (obstacle.kind) {
    case Obstacle::Kind::None:
        break;
    case Obstacle::Kind::Taken:
        return CKeyPairs::isPair(key) ? tr("%1 is already used by %2.").arg(text(key), names)
                                      : tr("%1 is already used by %2. No second key can follow it.").arg(first, names);
    case Obstacle::Kind::Own:
        return tr("%1 is already a key of this command.").arg(text(key));
    case Obstacle::Kind::Reserved:
        return tr("The %1 key is reserved and cannot be assigned.").arg(first);
    case Obstacle::Kind::FirstTaken:
        return tr("%1 is already used by %2, so no second key can follow it.").arg(first, names);
    case Obstacle::Kind::StartsPairs: {
        QStringList shown = obstacle.names.mid(0, mostNames);
        QString all = shown.join(QStringLiteral("; "));
        if (obstacle.names.size() > mostNames)
            all = tr("%1 and %2 more").arg(all).arg(obstacle.names.size() - mostNames);
        return tr("%1 is the first key of %2. Press a second key.").arg(first, all);
    }
    }
    return {};
}
