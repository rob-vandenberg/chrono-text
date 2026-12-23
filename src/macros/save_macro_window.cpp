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

#include "save_macro_window.h"

#include "chrono/dialog/c_wrapped_label.h"
#include "keyboard_commands.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// save_macro_window.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.119: Fills in the first free key of Ctrl+M, 1 to Ctrl+M, 9
// v0.2.111: "Key:", because a macro has one key
// v0.2.109: No macro gets the name of the last recording
// v0.2.106: Initial release

namespace chrono_text {

namespace {

constexpr int firstWidth = 420;
constexpr int buttonSide = 24;
constexpr int mostCharacters = 100;
constexpr int mostNumberedKeys = 9;  // Ctrl+M, 1 to Ctrl+M, 9

} // namespace

SaveMacroWindow::SaveMacroWindow(KeyboardCommands &commands, const QString &id, QWidget *parent)
    : CDialogWindow(parent)
    , m_commands(commands)
    , m_name(new QLineEdit)
    , m_keys(new KeyRows(commands, id, [this] { return name().isEmpty() ? windowTitle() : name(); }))
    , m_problem(new CWrappedLabel)
{
    setWindowTitle(tr("Save Macro"));
    setBlocking(true);
    m_name->setObjectName(QStringLiteral("name"));
    m_name->setMaxLength(mostCharacters);
    auto *nameLabel = new QLabel(tr("&Name:"));
    auto *keysLabel = new QLabel(tr("&Key:"));
    nameLabel->setBuddy(m_name);
    keysLabel->setBuddy(m_keys->addButton());
    setScaledMinimumHeight(keysLabel, buttonSide);  // level with the first key
    auto *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    form->addRow(nameLabel, m_name);
    form->addRow(keysLabel, m_keys);
    m_problem->setObjectName(QStringLiteral("problem"));
    m_problem->setMinimumHeight(m_problem->fontMetrics().height());  // the window keeps its size when the sentence comes
    auto *column = new QVBoxLayout;
    column->addLayout(form);
    column->addWidget(m_problem);
    setContents(column, {tr("&OK"), tr("&Cancel")});
    setFirstSize(QSize(firstWidth, 0));
    m_ok = pushButton(defaultButton());
    m_ok->setObjectName(QStringLiteral("ok"));
    connect(m_name, &QLineEdit::textChanged, this, &SaveMacroWindow::check);
    connect(m_keys, &KeyRows::shown, this, [this] {
        setTabOrder(m_keys->orderAfter(m_name), m_ok);
        setTabOrder(m_ok, pushButton(escapeButton()));
    });
    const QKeySequence free = firstFreeKey(commands, id);
    if (free.isEmpty())
        m_keys->showKeys();
    else
        m_keys->offer(free);
    check();
    m_name->setFocus();
}

QString SaveMacroWindow::name() const
{
    return m_name->text().trimmed();
}

QKeySequence SaveMacroWindow::firstFreeKey(const KeyboardCommands &commands, const QString &id)
{
    for (int number = 1; number <= mostNumberedKeys; ++number) {
        const QKeySequence key(QKeyCombination(Qt::ControlModifier, Qt::Key_M), QKeyCombination(Qt::Key(Qt::Key_0 + number)));
        if (CKeyboardShortcutsSection::obstacle(commands, {id, {}, {}}, key, {}).kind == CKeyQuestion::Obstacle::Kind::None)
            return key;
    }
    return {};
}

void SaveMacroWindow::check()
{
    const bool isTaken = name() == Macros::recordingName() || m_commands.macros()->named(name()) != nullptr;
    m_problem->setText(isTaken ? tr("There is already a macro with this name.") : QString());
    m_ok->setEnabled(!isTaken && !name().isEmpty());
}

} // namespace chrono_text
