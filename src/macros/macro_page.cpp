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

#include "macro_page.h"

#include "edited_macros.h"
#include "keyboard_commands.h"
#include "step_list.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// macro_page.cpp 0.2.110

// --- Version history ----------------------------------------------------
// v0.2.110: Only the name, the steps and their buttons; Delete Macro beside the name
// v0.2.109: Initial release

namespace chrono_text {

namespace {

constexpr int mostCharacters = 100;

} // namespace

MacroPage::MacroPage(EditedMacros &edited, const KeyboardCommands &commands, const QString &id, QWidget *parent)
    : QWidget(parent)
    , m_edited(edited)
    , m_id(id)
    , m_name(new QLineEdit)
    , m_steps(new StepList(commands))
    , m_delete(new QPushButton(tr("De&lete Macro")))
{
    const Macro *macro = edited.find(id);
    m_name->setObjectName(QStringLiteral("name"));
    m_name->setMaxLength(mostCharacters);
    m_name->setText(macro == nullptr ? QString() : macro->name);
    m_name->setCursorPosition(0);
    m_steps->setSteps(macro == nullptr ? MacroSteps() : macro->steps);
    m_delete->setObjectName(QStringLiteral("deleteMacro"));
    m_delete->setAutoDefault(false);
    m_name->setEnabled(!id.isEmpty());

    auto *nameLabel = new QLabel(tr("&Name:"));
    auto *stepsLabel = new QLabel(tr("&Steps:"));
    nameLabel->setBuddy(m_name);
    stepsLabel->setBuddy(m_steps->list());
    auto *nameRow = new QHBoxLayout;
    nameRow->addWidget(nameLabel);
    nameRow->addWidget(m_name, 1);
    m_steps->addAbove(nameRow, m_delete, stepsLabel);
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->addWidget(m_steps);

    connect(m_name, &QLineEdit::textEdited, this, [this] {
        const QString name = m_name->text().trimmed();
        m_edited.rename(m_id, name);
        emit renamed(name);
    });
    connect(m_delete, &QPushButton::clicked, this, &MacroPage::deleteAsked);
    connect(m_steps, &StepList::changed, this, [this](const MacroSteps &steps) {
        m_edited.setSteps(m_id, steps);
        emit stepsChanged();
    });
}

} // namespace chrono_text
