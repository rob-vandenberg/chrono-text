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

#include "theme_editor/theme_name_dialog.h"

#include "documents/theme_folder.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_window_look.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// theme_name_dialog.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.1.64: A sentence below the name
// v0.1.62: Also for another name of a theme
// v0.1.61: Initial release

namespace chrono_text {

namespace {

constexpr int fieldWidth = 320;

} // namespace

ThemeNameDialog::ThemeNameDialog(const QString &title, const QString &button, const QString &proposed, QWidget *parent, const QString &renamed, const QString &note)
    : FixedDialog(parent)
    , m_renamed(renamed)
    , m_field(new QLineEdit(proposed))
    , m_problem(new QLabel)
{
    setWindowTitle(title);
    auto *label = new QLabel(tr("Name of the theme:"));
    label->setBuddy(m_field);
    setScaledFixedWidth(m_field, fieldWidth);
    setScaledFixedWidth(m_problem, fieldWidth);
    m_problem->setWordWrap(true);
    m_problem->setMinimumHeight(m_problem->fontMetrics().height());  // the window keeps its size when the sentence comes
    auto *buttons = new QDialogButtonBox;
    m_ok = buttons->addButton(button, QDialogButtonBox::AcceptRole);
    m_ok->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    m_ok->setDefault(true);
    buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole)->setIcon(CWindowLook::icon(QStringLiteral("cancel")));
    auto *column = new QVBoxLayout(this);
    column->addWidget(label);
    column->addWidget(m_field);
    if (!note.isEmpty()) {
        auto *sentence = new QLabel(note);
        sentence->setTextFormat(Qt::PlainText);
        sentence->setWordWrap(true);
        setScaledFixedWidth(sentence, fieldWidth);
        column->addWidget(sentence);
    }
    column->addWidget(m_problem);
    column->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &ThemeNameDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &ThemeNameDialog::reject);
    connect(m_field, &QLineEdit::textEdited, m_problem, &QLabel::clear);
    m_field->selectAll();
    m_field->setFocus();
}

QString ThemeNameDialog::name() const
{
    return m_field->text().trimmed();
}

void ThemeNameDialog::accept()
{
    if (theme_folder::problemOf(name(), m_renamed) == theme_folder::NameProblem::None) {
        FixedDialog::accept();
        return;
    }
    showProblem();
    m_field->setFocus();
    m_field->selectAll();
}

void ThemeNameDialog::showProblem()
{
    switch (theme_folder::problemOf(name(), m_renamed)) {
    case theme_folder::NameProblem::None:
        m_problem->clear();
        break;
    case theme_folder::NameProblem::Empty:
        m_problem->setText(tr("Type a name."));
        break;
    case theme_folder::NameProblem::NoFileName:
        m_problem->setText(tr("A name can't start with a dot or have a / in it."));
        break;
    case theme_folder::NameProblem::TooLong:
        m_problem->setText(tr("This name is too long."));
        break;
    case theme_folder::NameProblem::Taken:
        m_problem->setText(tr("There is already a theme with this name."));
        break;
    }
}

} // namespace chrono_text
