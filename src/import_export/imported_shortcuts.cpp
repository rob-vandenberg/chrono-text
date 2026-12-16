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

#include "import_export/imported_shortcuts.h"

#include "keyboard_commands.h"

#include <QCoreApplication>
#include <QSettings>

// --- Version ------------------------------------------------------------
// imported_shortcuts.cpp 0.2.104

// --- Version history ----------------------------------------------------
// v0.2.104: Initial release

namespace chrono_text {

namespace imported_shortcuts {

namespace {

constexpr int mostLines = 15;

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

} // namespace

QHash<QString, QString> names(const KeyboardCommands &commands)
{
    QHash<QString, QString> all;
    for (const CShortcutProgram::Action &action : commands.actions())
        all.insert(action.id, action.group + QStringLiteral(" \u203a ") + action.name);
    return all;
}

CImportedSettings withKeys(const KeyboardCommands &commands, const CShortcutProgram::Keys &keys)
{
    CImportedSettings imported;
    CPassingSettings now;
    commands.write(now.settings());
    for (const QString &key : now.settings().allKeys())
        imported.values.insert(key, now.settings().value(key));
    for (auto each = keys.cbegin(); each != keys.cend(); ++each)
        imported.values.insert(KeyboardCommands::settingsKey(each.key()), KeyboardCommands::keysText(each.value()));
    return imported;
}

QString note(qsizetype taken, const QStringList &left, const QStringList &counted)
{
    QStringList paragraphs{text(QT_TRANSLATE_NOOP("Import", "Shortcuts taken over: %1.")).arg(taken)};
    if (!left.isEmpty()) {
        QStringList lines{text(QT_TRANSLATE_NOOP("Import", "Not taken over:"))};
        lines += left.mid(0, mostLines);
        if (left.size() > mostLines)
            lines.append(text(QT_TRANSLATE_NOOP("Import", "and %1 more")).arg(left.size() - mostLines));
        paragraphs.append(lines.join(QLatin1Char('\n')));
    }
    if (!counted.isEmpty())
        paragraphs.append(text(QT_TRANSLATE_NOOP("Import", "Also not taken over:")) + QLatin1Char('\n') + counted.join(QLatin1Char('\n')));
    return paragraphs.join(QStringLiteral("\n\n"));
}

} // namespace imported_shortcuts

} // namespace chrono_text
