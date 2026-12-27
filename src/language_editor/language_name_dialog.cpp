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


#include "language_editor/language_name_dialog.h"

#include "chrono/dialog/c_wrapped_label.h"
#include "user_languages/user_language.h"
#include "user_languages/user_languages.h"

#include <QLineEdit>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// language_name_dialog.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

constexpr int firstWidth = 420;

} // namespace

LanguageNameDialog::LanguageNameDialog(const QString &title, const QString &kept, QWidget *parent)
    : CDialogWindow(parent)
    , m_kept(kept)
    , m_field(new QLineEdit(kept))
    , m_problem(new CWrappedLabel)
{
    setWindowTitle(title);
    setBlocking(true);
    m_field->setMaxLength(UserLanguage::longestName);
    auto *label = new QLabel(tr("Name:"));
    label->setBuddy(m_field);
    auto *column = new QVBoxLayout;
    column->addWidget(label);
    column->addWidget(m_field);
    setContents(column, {Ok, Cancel});
    setMessageLine(m_problem);
    setFirstSize(QSize(firstWidth, 0));
    connect(m_field, &QLineEdit::textEdited, m_problem, &QLabel::clear);
    m_field->selectAll();
    m_field->setFocus();
}

QString LanguageNameDialog::ask(const QString &title, const QString &kept, QWidget *parent)
{
    LanguageNameDialog dialog(title, kept, parent);
    return dialog.exec() == QDialog::Accepted && dialog.name() != kept ? dialog.name() : QString();
}

QString LanguageNameDialog::name() const
{
    return m_field->text().trimmed();
}

void LanguageNameDialog::accept()
{
    if (name() == m_kept || !UserLanguages::instance().names().contains(name())) {
        CDialogWindow::accept();
        return;
    }
    m_problem->setText(tr("This name is used by another language, please give another one."));
    m_field->setFocus();
    m_field->selectAll();
}

} // namespace chrono_text
