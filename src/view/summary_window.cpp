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

#include "view/summary_window.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// summary_window.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.81: Initial release

namespace chrono_text {

namespace {

// At 100%.
constexpr int fieldWidth = 460;
constexpr int fieldHeight = 250;

} // namespace

SummaryWindow::SummaryWindow(const QString &text, QWidget *parent)
    : FixedDialog(parent)
    , m_field(new QPlainTextEdit(text))
{
    setWindowTitle(tr("Summary"));
    setModal(true);
    setAttribute(Qt::WA_DeleteOnClose);
    m_field->setReadOnly(true);
    m_field->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_field->setTabChangesFocus(true);
    setScaledMinimumWidth(m_field, fieldWidth);
    setScaledMinimumHeight(m_field, fieldHeight);
    auto *buttons = new QDialogButtonBox;
    QPushButton *close = buttons->addButton(tr("OK"), QDialogButtonBox::AcceptRole);
    close->setDefault(true);
    connect(buttons, &QDialogButtonBox::accepted, this, &SummaryWindow::accept);
    auto *rows = new QVBoxLayout(this);
    rows->addWidget(m_field);
    rows->addWidget(buttons);
    close->setFocus();
}

} // namespace chrono_text
