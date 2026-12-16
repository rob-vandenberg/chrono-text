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

#include "custom_texts/key_rows.h"
#include "edited_macros.h"
#include "keyboard_commands.h"
#include "settings/scaled_sizes.h"
#include "step_list.h"

#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// macro_page.cpp 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: Initial release

namespace chrono_text {

namespace {

constexpr int buttonSide = 24;
constexpr int mostCharacters = 100;
const QString playback = QStringLiteral("Macro/Playback");  // its keys are those of the last recording

} // namespace

MacroPage::MacroPage(EditedMacros &edited, const KeyboardCommands &commands, const QString &id, QWidget *parent)
    : QWidget(parent)
    , m_edited(edited)
    , m_id(id)
    , m_name(new QLineEdit)
    , m_keys(new KeyRows(edited, id.isEmpty() ? playback : KeyboardCommands::macroCommand(id), [this] { return m_name->text().trimmed(); }))
    , m_steps(new StepList(commands))
    , m_problem(new QLabel)
{
    const Macro *macro = edited.find(id);
    m_name->setObjectName(QStringLiteral("name"));
    m_name->setMaxLength(mostCharacters);
    m_name->setText(macro == nullptr ? QString() : macro->name);
    m_name->setCursorPosition(0);
    m_steps->setSteps(macro == nullptr ? MacroSteps() : macro->steps);
    m_problem->setObjectName(QStringLiteral("problem"));
    m_problem->setTextFormat(Qt::PlainText);
    m_problem->setWordWrap(true);
    m_problem->setMinimumHeight(m_problem->fontMetrics().height());
    m_name->setEnabled(!id.isEmpty());
    m_keys->setEnabled(!id.isEmpty());

    auto *nameLabel = new QLabel(tr("&Name:"));
    auto *keysLabel = new QLabel(tr("&Keys:"));
    auto *stepsLabel = new QLabel(tr("&Steps:"));
    nameLabel->setBuddy(m_name);
    keysLabel->setBuddy(m_keys->addButton());
    stepsLabel->setBuddy(m_steps->list());
    setScaledMinimumHeight(keysLabel, buttonSide);  // level with the first key
    auto *fields = new QGridLayout;
    fields->addWidget(nameLabel, 0, 0);
    fields->addWidget(m_name, 0, 1);
    fields->addWidget(keysLabel, 1, 0, Qt::AlignTop);
    fields->addWidget(m_keys, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->addLayout(fields);
    column->addWidget(stepsLabel);
    column->addWidget(m_steps, 1);
    column->addWidget(m_problem);

    m_keys->showKeys();
    connect(m_name, &QLineEdit::textEdited, this, [this] {
        const QString name = m_name->text().trimmed();
        m_edited.rename(m_id, name);
        emit renamed(name);
    });
    connect(m_keys, &KeyRows::shown, this, [this] {
        m_edited.setKeys(m_keys->keys());
        emit keysChanged();
    });
    connect(m_steps, &StepList::changed, this, [this](const MacroSteps &steps) {
        m_edited.setSteps(m_id, steps);
        emit stepsChanged();
    });
}

void MacroPage::showKeys()
{
    const QSignalBlocker quiet(m_keys);
    m_keys->setAction(m_id.isEmpty() ? playback : KeyboardCommands::macroCommand(m_id));
}

void MacroPage::tell(const QString &problem, const QString &hint)
{
    m_problem->setText(problem);
    m_problem->setToolTip(hint.toHtmlEscaped());
}

} // namespace chrono_text
