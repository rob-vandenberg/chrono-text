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

#include "chrono/dialog/file_name.h"
#include "chrono/dialog/c_wrapped_label.h"
#include "editor_themes/theme_folder.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_window_look.h"
#include "settings_pages/wrapping_choice.h"

#include <QButtonGroup>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// theme_name_dialog.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.174: A name that no file can have, in one place
// v1.2.162: Its buttons have the icons of the library; the message stands in the room above the buttons
// v1.2.160: Files with clear names and places
// v1.2.156: On the shared CDialogWindow
// v1.2.155: A new theme with every box off, or a copy, for dark or light mode
// v1.0.133: Uses the Chrono C++ library
// v0.1.64: A sentence below the name
// v0.1.62: Also for another name of a theme
// v0.1.61: Initial release

namespace chrono_text {

namespace {

constexpr int firstWidth = 420;
constexpr int aboveFor = 8;

} // namespace

ThemeNameDialog::ThemeNameDialog(const QString &title, const QString &button, const QString &proposed, QWidget *parent, const QString &renamed)
    : CDialogWindow(parent)
    , m_renamed(renamed)
    , m_label(new QLabel(tr("Name of the theme:")))
    , m_field(new QLineEdit(proposed))
    , m_problem(new CWrappedLabel)
    , m_start(new QVBoxLayout)
{
    setWindowTitle(title);
    setBlocking(true);
    m_label->setBuddy(m_field);
    auto *column = new QVBoxLayout;
    column->addWidget(m_label);
    column->addWidget(m_field);
    column->addLayout(m_start);
    setContents(column, {Button(Ok, button), Button(Cancel, tr("Cancel"))});
    setMessageLine(m_problem);
    setFirstSize(QSize(firstWidth, 0));
    m_ok = pushButton(defaultButton());
    m_cancel = pushButton(escapeButton());
    connect(m_field, &QLineEdit::textEdited, m_problem, &QLabel::clear);
    m_field->selectAll();
    m_field->setFocus();
}

void ThemeNameDialog::askForStart(const QString &copied, bool isDark)
{
    m_label->setText(tr("Name:"));
    const auto choice = [this](const QString &words, QButtonGroup *group) {
        auto *button = new WrappingChoice<QRadioButton>;  // the name of a theme can be long
        button->setText(words);
        group->addButton(button);
        m_start->addWidget(button);
        return button;
    };
    auto *starts = new QButtonGroup(this);
    m_new = choice(tr("New theme"), starts);
    m_copy = choice(tr("A copy of %1").arg(QString(copied).replace(QLatin1Char('&'), QLatin1String("&&"))), starts);
    auto *forMode = new QLabel(tr("For:"));
    setScaledMargins(forMode, QMargins(0, aboveFor, 0, 0));
    m_start->addWidget(forMode);
    auto *modes = new QButtonGroup(this);
    m_dark = choice(tr("Dark mode"), modes);
    m_light = choice(tr("Light mode"), modes);
    m_new->setChecked(true);
    (isDark ? m_dark : m_light)->setChecked(true);
    // Tab goes from the top to the bottom; the buttons were there before the choices.
    QWidget *before = m_field;
    for (QWidget *each : {static_cast<QWidget *>(m_new), static_cast<QWidget *>(m_copy), static_cast<QWidget *>(m_dark), static_cast<QWidget *>(m_light),
                          static_cast<QWidget *>(m_ok), static_cast<QWidget *>(m_cancel)}) {
        setTabOrder(before, each);
        before = each;
    }
    // The mode the user chose comes back after a look at the copy.
    connect(m_copy, &QRadioButton::toggled, this, [this, forMode, isDark, wasDark = isDark](bool isCopied) mutable {
        if (isCopied)
            wasDark = m_dark->isChecked();
        ((isCopied ? isDark : wasDark) ? m_dark : m_light)->setChecked(true);
        forMode->setEnabled(!isCopied);
        m_dark->setEnabled(!isCopied);
        m_light->setEnabled(!isCopied);
    });
}

bool ThemeNameDialog::isCopy() const
{
    return m_copy != nullptr && m_copy->isChecked();
}

bool ThemeNameDialog::isDark() const
{
    return m_dark != nullptr && m_dark->isChecked();
}

QString ThemeNameDialog::name() const
{
    return m_field->text().trimmed();
}

void ThemeNameDialog::accept()
{
    if (theme_folder::problemOf(name(), m_renamed) == theme_folder::NameProblem::None) {
        CDialogWindow::accept();
        return;
    }
    showProblem();
    m_field->setFocus();
    m_field->selectAll();
}

void ThemeNameDialog::showProblem()
{
    m_problem->setText(sentenceFor(name(), m_renamed));
}

QString ThemeNameDialog::sentenceFor(const QString &typed, const QString &renamed)
{
    const QString name = typed.trimmed();
    switch (theme_folder::problemOf(name, renamed)) {
    case theme_folder::NameProblem::None:
        break;
    case theme_folder::NameProblem::Empty:
        return tr("Type a name.");
    case theme_folder::NameProblem::NoFileName:
        return name.startsWith(QLatin1Char('.')) || chrono::canBeFileName(name) ? tr("A name can't start with a dot or have a / in it.") : tr("A file can't have this name.");
    case theme_folder::NameProblem::TooLong:
        return tr("This name is too long.");
    case theme_folder::NameProblem::Taken:
        return tr("There is already a theme with this name.");
    }
    return {};
}

} // namespace chrono_text
