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

#include "theme_editor/theme_target_dialog.h"

#include "import_export/reference_program.h"

#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// theme_target_dialog.cpp 2.0.196

// --- Version history ----------------------------------------------------
// v2.0.196: Initial release

namespace chrono_text {

namespace {

constexpr int firstWidth = 420;

} // namespace

ThemeTargetDialog::ThemeTargetDialog(QWidget *parent)
    : CDialogWindow(parent)
{
    setWindowTitle(tr("Export Theme"));
    setBlocking(true);
    auto *column = new QVBoxLayout;
    column->addWidget(new QLabel(tr("Export this theme for:")));
    // The names of the programs are the same in every language.
    for (const QString &program : {QStringLiteral("Chrono Text"), reference_program::name, QStringLiteral("VS Code")}) {
        auto *button = new QRadioButton(program);
        column->addWidget(button);
        m_choices.append(button);
    }
    m_choices.constFirst()->setChecked(true);
    const Button action(Ok, tr("Export..."));
    setContents(column, {action, Cancel});
    setFirstSize(QSize(firstWidth, 0));
    m_export = pushButton(action);
    m_choices.constFirst()->setFocus();
}

std::optional<ThemeTarget> ThemeTargetDialog::ask(QWidget *parent)
{
    ThemeTargetDialog dialog(parent);
    return dialog.exec() == QDialog::Accepted ? std::optional(dialog.target()) : std::nullopt;
}

ThemeTarget ThemeTargetDialog::target() const
{
    for (const ThemeTarget each : {ThemeTarget::ReferenceProgram, ThemeTarget::VsCode}) {
        if (choice(each)->isChecked())
            return each;
    }
    return ThemeTarget::ChronoText;
}

} // namespace chrono_text
