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

#include "files_on_disk/rename_window.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

// --- Version ------------------------------------------------------------
// rename_window.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.89: Initial release

namespace chrono_text {

RenameWindow::RenameWindow(const QString &name, int selected, Check problemWith, Check rename, QWidget *parent)
    : FixedDialog(parent)
    , m_before(name)
    , m_problemWith(std::move(problemWith))
    , m_rename(std::move(rename))
    , m_field(new QLineEdit(name))
    , m_problem(new QLabel)
{
    setWindowTitle(tr("Rename"));
    setModal(true);
    setAttribute(Qt::WA_DeleteOnClose);
    auto *label = new QLabel(tr("New &name:"));
    label->setBuddy(m_field);
    constexpr int width = 380;
    setScaledMinimumWidth(m_field, width);
    m_problem->setWordWrap(true);
    m_problem->setTextFormat(Qt::PlainText);
    setScaledMinimumHeight(m_problem, 34);  // two lines, so that the window stays the same
    m_problem->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    auto *buttons = new QDialogButtonBox;
    m_ok = buttons->addButton(tr("OK"), QDialogButtonBox::AcceptRole);
    m_ok->setDefault(true);
    buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    auto *rows = new QVBoxLayout(this);
    rows->addWidget(label);
    rows->addWidget(m_field);
    rows->addWidget(m_problem);
    rows->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &RenameWindow::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &RenameWindow::reject);
    connect(m_field, &QLineEdit::textChanged, this, &RenameWindow::check);
    m_field->setFocus();
    m_field->setSelection(0, selected);
    check();
}

void RenameWindow::check()
{
    const QString problem = m_field->text() == m_before ? QString() : m_problemWith(m_field->text());
    m_problem->setText(problem);
    m_ok->setEnabled(problem.isEmpty());
}

void RenameWindow::accept()
{
    check();  // a file with the name can have come in the meantime
    if (!m_ok->isEnabled())
        return;
    if (m_field->text() != m_before) {
        if (const QString problem = m_rename(m_field->text()); !problem.isEmpty()) {
            m_problem->setText(problem);
            return;
        }
    }
    FixedDialog::accept();
}

} // namespace chrono_text
