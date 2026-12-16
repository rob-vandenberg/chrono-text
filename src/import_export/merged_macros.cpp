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

#include "import_export/merged_macros.h"

#include <QCoreApplication>
#include <QRegularExpression>

#include <algorithm>
// --- Version ------------------------------------------------------------
// merged_macros.cpp 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Initial release

namespace chrono_text {

namespace merged_macros {

namespace {

// Whether it has this name, or the one it got because another macro had it.
bool isNamed(const Macro &macro, const QString &name)
{
    static const QRegularExpression number(QStringLiteral("^ \\(\\d+\\)$"));
    return macro.name == name || (macro.name.startsWith(name) && number.match(macro.name.sliced(name.size())).hasMatch());
}

} // namespace

Added add(Macro macro, QList<Macro> &macros)
{
    const auto same = std::find_if(macros.cbegin(), macros.cend(), [&macro](const Macro &one) { return isNamed(one, macro.name) && one.steps == macro.steps; });
    if (same != macros.cend())
        return {*same, true};
    macro.id = Macros::newId();
    macro.name = Macros::freeName(macro.name, macros);
    macros.append(macro);
    return {macro, false};
}

void write(const QList<Macro> &macros, CImportedSettings &imported)
{
    CPassingSettings kept;
    Macros::write(kept.settings(), macros);
    for (const QString &key : kept.settings().allKeys())
        imported.values.insert(key, kept.settings().value(key));
}

QString commandName(const Macro &macro)
{
    return QCoreApplication::translate("chrono_text::KeyboardCommands", "Macro") + QStringLiteral(" \u203a ") + macro.name;
}

} // namespace merged_macros

} // namespace chrono_text
