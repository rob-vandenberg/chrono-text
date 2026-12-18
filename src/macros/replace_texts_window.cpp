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

#include "replace_texts_window.h"

#include "search/finder.h"
#include "search/result_line.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <limits>

// --- Version ------------------------------------------------------------
// replace_texts_window.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.109: Initial release

namespace chrono_text {

namespace {

constexpr int fieldWidth = 340;

} // namespace

ReplaceTextsWindow::ReplaceTextsWindow(const SearchStep &step, QWidget *parent)
    : FixedDialog(parent)
    , m_step(step)
    , m_text(new QLineEdit)
    , m_replacement(new QLineEdit)
    , m_problem(new ResultLine)
{
    setWindowTitle(tr("Change Text"));
    m_text->setObjectName(QStringLiteral("findWhat"));
    m_replacement->setObjectName(QStringLiteral("replaceWith"));
    m_problem->setObjectName(QStringLiteral("problem"));
    for (QLineEdit *field : {m_text, m_replacement}) {
        field->setMaxLength(std::numeric_limits<int>::max());
        setScaledFixedWidth(field, fieldWidth);
    }
    m_text->setText(step.options.text);
    m_replacement->setText(step.options.replacement);
    auto *form = new QFormLayout;
    form->addRow(tr("&Find what:"), m_text);
    form->addRow(tr("Rep&lace with:"), m_replacement);
    auto *buttons = new QDialogButtonBox;
    m_ok = buttons->addButton(tr("&OK"), QDialogButtonBox::AcceptRole);
    m_ok->setObjectName(QStringLiteral("ok"));
    m_ok->setDefault(true);
    buttons->addButton(tr("&Cancel"), QDialogButtonBox::RejectRole)->setObjectName(QStringLiteral("cancel"));
    auto *column = new QVBoxLayout(this);
    column->addLayout(form);
    column->addWidget(m_problem);
    column->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_text, &QLineEdit::textChanged, this, &ReplaceTextsWindow::check);
    check();
    m_text->selectAll();
    m_text->setFocus();
}

SearchStep ReplaceTextsWindow::step() const
{
    SearchStep changed = m_step;
    changed.options.text = m_text->text();
    changed.options.replacement = m_replacement->text();
    return changed;
}

void ReplaceTextsWindow::check()
{
    const QString error = step().expressionError();
    if (error.isEmpty())
        m_problem->clearMessage();
    else
        m_problem->show(ResultLine::Kind::Problem, Finder::wrongExpressionMessage(), error);
    m_ok->setEnabled(error.isEmpty() && !m_text->text().isEmpty());
}

} // namespace chrono_text
