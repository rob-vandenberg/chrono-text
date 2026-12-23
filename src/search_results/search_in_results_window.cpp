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
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// search_in_results_window.cpp 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Icon on Cancel
// v1.2.156: On the shared CDialogWindow
// v0.2.72: Initial release

namespace chrono_text {

SearchInResultsWindow::SearchInResultsWindow(QWidget *parent)
    : CDialogWindow(parent)
    , m_text(new QLineEdit)
    , m_wholeWord(new QCheckBox(tr("Match whole w&ord only")))
    , m_matchCase(new QCheckBox(tr("Match &case")))
{
    setWindowTitle(tr("Find in these search results"));
    setBlocking(true);
    setAttribute(Qt::WA_DeleteOnClose);
    m_text->setObjectName(QStringLiteral("findWhat"));
    auto *fields = new QFormLayout;
    fields->addRow(tr("Fi&nd what:"), m_text);
    auto *rows = new QVBoxLayout;
    rows->addLayout(fields);
    rows->addWidget(m_wholeWord);
    rows->addWidget(m_matchCase);
    setContents(rows, {tr("Find &All"), Button(Cancel, tr("Cancel"))});
    constexpr int width = 420;
    setFirstSize(QSize(width, 0));
    m_find = pushButton(defaultButton());
    m_find->setEnabled(false);
    connect(m_text, &QLineEdit::textChanged, this, [this](const QString &text) { m_find->setEnabled(!text.isEmpty()); });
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
    CDialogWindow::accept();
}

} // namespace chrono_text
