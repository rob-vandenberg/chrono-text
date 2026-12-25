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

#include "theme_editor/existing_theme_dialog.h"

#include "chrono/dialog/c_wrapped_label.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_folder.h"
#include "theme_editor/theme_name_dialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

// --- Version ------------------------------------------------------------
// existing_theme_dialog.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

namespace {

constexpr int firstWidth = 420;

QString fileWith(const QString &typed, const QStringList &names)
{
    const QString name = typed.trimmed();
    for (const QString &file : names) {
        if (text_themes::shownName(file).compare(name, Qt::CaseInsensitive) == 0 || file.compare(theme_folder::fileOf(name), Qt::CaseInsensitive) == 0)
            return file;
    }
    return {};
}

} // namespace

ExistingThemeDialog::ExistingThemeDialog(const QString &name, QStringList names, QWidget *parent)
    : CDialogWindow(parent)
    , m_names(std::move(names))
    , m_field(new QLineEdit(name))
    , m_problem(new CWrappedLabel)
{
    setWindowTitle(tr("Import Theme"));
    setBlocking(true);
    auto *text = new CWrappedLabel(tr("There is already a theme with the name \"%1\". Overwrite it, or rename the one you import?").arg(name));
    text->setTextFormat(Qt::PlainText);
    auto *label = new QLabel(ThemeNameDialog::tr("Name:"));
    label->setBuddy(m_field);
    auto *column = new QVBoxLayout;
    column->addWidget(text);
    column->addWidget(label);
    column->addWidget(m_field);
    const Button overwrite(tr("Overwrite"));
    const Button rename(tr("Rename"));
    setContents(column, {overwrite, rename, Button(Cancel, ThemeNameDialog::tr("Cancel"))});
    // Enter never overwrites.
    setDefaultButton(rename);
    setMessageLine(m_problem);
    setFirstSize(QSize(firstWidth, 0));
    m_overwrite = pushButton(overwrite);
    m_rename = pushButton(rename);
    m_cancel = pushButton(escapeButton());
    connect(m_field, &QLineEdit::textChanged, this, &ExistingThemeDialog::showButtons);
    showButtons();
    m_field->setFocus();
    m_field->selectAll();
}

QString ExistingThemeDialog::fileFor(const QString &name, const QStringList &names, QWidget *parent)
{
    const QString file = fileWith(name, names);
    if (file.isEmpty())
        return theme_folder::fileOf(name);
    ExistingThemeDialog ask(text_themes::shownName(file), names, parent);
    if (ask.exec() != QDialog::Accepted)
        return {};
    const QString chosen = ask.existing();
    return chosen.isEmpty() ? theme_folder::fileOf(ask.field()->text()) : chosen;
}

QString ExistingThemeDialog::existing() const
{
    return fileWith(m_field->text(), m_names);
}

void ExistingThemeDialog::showButtons()
{
    m_problem->clear();
    const bool isExisting = !existing().isEmpty();
    m_overwrite->setEnabled(isExisting);
    m_rename->setEnabled(!isExisting && !m_field->text().trimmed().isEmpty());
}

void ExistingThemeDialog::accept()
{
    if (existing().isEmpty()) {
        if (const QString problem = ThemeNameDialog::sentenceFor(m_field->text(), {}); !problem.isEmpty()) {
            m_problem->setText(problem);
            m_field->setFocus();
            m_field->selectAll();
            return;
        }
    }
    CDialogWindow::accept();
}

} // namespace chrono_text
