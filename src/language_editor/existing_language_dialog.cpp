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


#include "language_editor/existing_language_dialog.h"

#include "chrono/dialog/c_wrapped_label.h"
#include "user_languages/user_language.h"

#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

// --- Version ------------------------------------------------------------
// existing_language_dialog.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

constexpr int firstWidth = 420;

} // namespace

ExistingLanguageDialog::ExistingLanguageDialog(const QString &name, QStringList names, QWidget *parent)
    : CDialogWindow(parent)
    , m_names(std::move(names))
    , m_field(new QLineEdit(name))
{
    setWindowTitle(tr("Import User Defined Language"));
    setBlocking(true);
    m_field->setMaxLength(UserLanguage::longestName);
    auto *text = new CWrappedLabel(tr("There is already a language with the name \"%1\". Overwrite it, or rename the one you import?").arg(name));
    text->setTextFormat(Qt::PlainText);
    auto *label = new QLabel(tr("Name:"));
    label->setBuddy(m_field);
    auto *column = new QVBoxLayout;
    column->addWidget(text);
    column->addWidget(label);
    column->addWidget(m_field);
    const Button overwrite(tr("Overwrite"));
    const Button rename(tr("Rename"));
    setContents(column, {overwrite, rename, Cancel});
    // Enter never overwrites.
    setDefaultButton(rename);
    setFirstSize(QSize(firstWidth, 0));
    m_overwrite = pushButton(overwrite);
    m_rename = pushButton(rename);
    m_cancel = pushButton(escapeButton());
    connect(m_field, &QLineEdit::textChanged, this, &ExistingLanguageDialog::showButtons);
    showButtons();
    m_field->setFocus();
    m_field->selectAll();
}

QString ExistingLanguageDialog::nameFor(const QString &name, const QStringList &names, QWidget *parent)
{
    if (!names.contains(name))
        return name;
    ExistingLanguageDialog ask(name, names, parent);
    return ask.exec() == QDialog::Accepted ? ask.name() : QString();
}

QString ExistingLanguageDialog::name() const
{
    return m_field->text().trimmed();
}

void ExistingLanguageDialog::showButtons()
{
    const bool isExisting = m_names.contains(name());
    m_overwrite->setEnabled(isExisting);
    m_rename->setEnabled(!isExisting && !name().isEmpty());
}

} // namespace chrono_text
