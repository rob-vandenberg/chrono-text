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

#include "search_results/search_in_results_window.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// search_in_results_window.cpp 0.2.72

// --- Version history ----------------------------------------------------
// v0.2.72: Initial release

namespace chrono_text {

SearchInResultsWindow::SearchInResultsWindow(QWidget *parent)
    : FixedDialog(parent)
    , m_text(new QLineEdit)
    , m_wholeWord(new QCheckBox(tr("Match whole w&ord only")))
    , m_matchCase(new QCheckBox(tr("Match &case")))
{
    setWindowTitle(tr("Find in these search results"));
    setModal(true);
    setAttribute(Qt::WA_DeleteOnClose);
    m_text->setObjectName(QStringLiteral("findWhat"));
    auto *fields = new QFormLayout;
    fields->addRow(tr("Fi&nd what:"), m_text);
    auto *buttons = new QDialogButtonBox;
    m_find = buttons->addButton(tr("Find &All"), QDialogButtonBox::AcceptRole);
    m_find->setDefault(true);
    m_find->setEnabled(false);
    buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    auto *rows = new QVBoxLayout(this);
    rows->addLayout(fields);
    rows->addWidget(m_wholeWord);
    rows->addWidget(m_matchCase);
    rows->addWidget(buttons);
    connect(m_text, &QLineEdit::textChanged, this, [this](const QString &text) { m_find->setEnabled(!text.isEmpty()); });
    connect(buttons, &QDialogButtonBox::accepted, this, &SearchInResultsWindow::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SearchInResultsWindow::reject);
    m_text->setFocus();
}

void SearchInResultsWindow::accept()
{
    if (m_text->text().isEmpty())
        return;
    SearchOptions options;
    options.text = m_text->text();
    options.isWholeWord = m_wholeWord->isChecked();
    options.matchesCase = m_matchCase->isChecked();
    emit asked(options);
    FixedDialog::accept();
}

} // namespace chrono_text
