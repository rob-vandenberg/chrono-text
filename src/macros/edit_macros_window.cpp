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

#include "edit_macros_window.h"

#include "custom_texts/key_rows.h"
#include "fixed_dialog.h"
#include "keyboard_commands.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "step_list.h"

#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QVBoxLayout>
// --- Version ------------------------------------------------------------
// edit_macros_window.cpp 0.2.108

// --- Version history ----------------------------------------------------
// v0.2.108: Initial release

namespace chrono_text {

namespace {

constexpr QSize firstSize(760, 480);
constexpr int listWidth = 220;
constexpr int buttonSide = 24;
constexpr int mostCharacters = 100;

} // namespace

EditMacrosWindow::EditMacrosWindow(KeyboardCommands &commands, QWidget *parent)
    : QDialog(parent)
    , m_edited(commands)
    , m_list(new QListWidget)
    , m_delete(new QPushButton(tr("De&lete Macro")))
    , m_macro(new QWidget)
    , m_name(new QLineEdit)
    , m_keys(new KeyRows(m_edited, QString(), [this] { return m_name->text().trimmed(); }))
    , m_steps(new StepList(commands))
    , m_problem(new QLabel)
{
    setWindowTitle(tr("Edit Macros"));
    m_list->setObjectName(QStringLiteral("macros"));
    setScaledFixedWidth(m_list, listWidth);
    m_delete->setObjectName(QStringLiteral("deleteMacro"));
    m_delete->setAutoDefault(false);
    m_name->setObjectName(QStringLiteral("name"));
    m_name->setMaxLength(mostCharacters);

    auto *macrosLabel = new QLabel(tr("&Macros:"));
    auto *nameLabel = new QLabel(tr("&Name:"));
    auto *keysLabel = new QLabel(tr("&Keys:"));
    auto *stepsLabel = new QLabel(tr("&Steps:"));
    macrosLabel->setBuddy(m_list);
    nameLabel->setBuddy(m_name);
    keysLabel->setBuddy(m_keys->addButton());
    stepsLabel->setBuddy(m_steps->list());
    setScaledMinimumHeight(keysLabel, buttonSide);  // level with the first key
    auto *left = new QVBoxLayout;
    left->addWidget(macrosLabel);
    left->addWidget(m_list, 1);
    left->addWidget(m_delete, 0, Qt::AlignLeft);
    auto *fields = new QGridLayout;
    fields->addWidget(nameLabel, 0, 0);
    fields->addWidget(m_name, 0, 1);
    fields->addWidget(keysLabel, 1, 0, Qt::AlignTop);
    fields->addWidget(m_keys, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    auto *right = new QVBoxLayout(m_macro);
    right->setContentsMargins(0, 0, 0, 0);
    right->addLayout(fields);
    right->addWidget(stepsLabel);
    right->addWidget(m_steps, 1);
    auto *both = new QHBoxLayout;
    both->addLayout(left);
    both->addWidget(m_macro, 1);
    m_problem->setObjectName(QStringLiteral("problem"));
    m_problem->setTextFormat(Qt::PlainText);
    m_problem->setMinimumHeight(m_problem->fontMetrics().height());
    auto *buttons = new QDialogButtonBox;
    m_ok = buttons->addButton(tr("&OK"), QDialogButtonBox::AcceptRole);
    m_ok->setObjectName(QStringLiteral("ok"));
    m_ok->setDefault(true);
    m_cancel = buttons->addButton(tr("&Cancel"), QDialogButtonBox::RejectRole);
    m_cancel->setObjectName(QStringLiteral("cancel"));
    m_apply = buttons->addButton(tr("&Apply"), QDialogButtonBox::ApplyRole);
    m_apply->setObjectName(QStringLiteral("apply"));
    auto *column = new QVBoxLayout(this);
    column->addLayout(both, 1);
    column->addWidget(m_problem);
    column->addWidget(buttons);

    for (const Macro &macro : m_edited.all())
        m_list->addItem(macro.name);
    connect(m_list, &QListWidget::currentRowChanged, this, &EditMacrosWindow::showMacro);
    connect(m_delete, &QPushButton::clicked, this, &EditMacrosWindow::removeMacro);
    connect(new QShortcut(QKeySequence::Delete, m_list, nullptr, nullptr, Qt::WidgetShortcut), &QShortcut::activated, this, &EditMacrosWindow::removeMacro);
    connect(m_name, &QLineEdit::textEdited, this, [this] {
        m_edited.rename(m_list->currentRow(), m_name->text().trimmed());
        m_list->currentItem()->setText(m_name->text().trimmed());
        check();
    });
    connect(m_keys, &KeyRows::shown, this, [this] {
        m_edited.setKeys(m_keys->keys());
        orderForTab();
        check();
    });
    connect(m_steps, &StepList::changed, this, [this](const MacroSteps &steps) {
        m_edited.setSteps(m_list->currentRow(), steps);
        check();
    });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        if (m_edited.hasChanges())
            m_edited.keep();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_apply, &QPushButton::clicked, this, [this] {
        m_edited.keep();
        check();
    });
    m_list->setCurrentRow(0);
    showMacro();
    m_list->setFocus();
    resize(scaledSize(firstSize.width()), scaledSize(firstSize.height()));
}

void EditMacrosWindow::showEvent(QShowEvent *event)
{
    if (!event->spontaneous())
        centreOnMainWindow(this);
    QDialog::showEvent(event);
}

void EditMacrosWindow::showMacro()
{
    const int row = m_list->currentRow();
    m_macro->setEnabled(row >= 0);
    m_delete->setEnabled(row >= 0);
    const Macro macro = row < 0 ? Macro() : m_edited.all()[row];
    m_name->setText(macro.name);
    m_keys->setAction(row < 0 ? QString() : KeyboardCommands::macroCommand(macro.id));
    m_steps->setSteps(macro.steps);
    check();
}

void EditMacrosWindow::removeMacro()
{
    const int row = m_list->currentRow();
    if (row < 0)
        return;
    {
        const QSignalBlocker quiet(m_list);
        m_edited.remove(row);
        delete m_list->takeItem(row);
    }
    showMacro();
}

void EditMacrosWindow::orderForTab()
{
    setTabOrder(m_list, m_delete);
    setTabOrder(m_delete, m_name);
    setTabOrder(m_keys->orderAfter(m_name), m_steps->list());
}

void EditMacrosWindow::check()
{
    const QString wrong = problem();
    m_problem->setText(wrong);
    m_ok->setEnabled(wrong.isEmpty());
    m_apply->setEnabled(wrong.isEmpty() && m_edited.hasChanges());
}

QString EditMacrosWindow::problem() const
{
    QStringList names;
    for (const Macro &macro : m_edited.all()) {
        if (macro.name.isEmpty())
            return tr("A macro has no name.");
        if (names.contains(macro.name))
            return tr("There are two macros with the name \u201c%1\u201d.").arg(macro.name);
        names.append(macro.name);
    }
    return {};
}

} // namespace chrono_text
