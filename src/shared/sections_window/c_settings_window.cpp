// SPDX-License-Identifier: AGPL-3.0-only
//
// CSettingsWindow, the Settings window of every Chrono program.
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

#include "shared/sections_window/c_settings_window.h"

#include "shared/sections_window/c_window_look.h"

#include "c_message_box.h"
#include "shared/sections_window/c_settings_section.h"

#include <QBoxLayout>
#include <QCloseEvent>
#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QPushButton>
#include <QScrollArea>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_settings_window.cpp 0.1.58

// --- Version history ----------------------------------------------------
// v0.1.58: The window stays open when a section could not save; Restore Defaults follows the page
// v0.1.43: Restore Defaults is grey on a page without a setting that can be changed
// v0.0.37: The smallest height is without the search field
// v0.0.36: The keys to the search field and the sections are handed in; a section can change its name
// v0.0.34: The search field
// v0.0.29: In no namespace; the scaling, colours, icons and window place come from CWindowLook
// v0.0.28: Initial release

namespace {

constexpr int smallestContentWidth = 760;
constexpr int betweenButtons = 6;
constexpr int edge = 12;
constexpr int aboveButtons = 24;

} // namespace

CSettingsWindow::CSettingsWindow(const QString &programName, QSettings *settings, QSize firstSize, QWidget *parent)
    : CSectionsWindow(settings, QStringLiteral("settings-window/place"), firstSize, QSize(smallestContentWidth, 0), parent)
    , m_programName(programName)
    , m_restoreDefaults(new QPushButton)
    , m_buttons(new QDialogButtonBox)
{
    m_ok = m_buttons->addButton(QDialogButtonBox::Ok);
    m_apply = m_buttons->addButton(QDialogButtonBox::Apply);
    m_cancel = m_buttons->addButton(QDialogButtonBox::Cancel);
    // Enter never presses a button here; Restore Defaults is never the default.
    for (QPushButton *button : {m_restoreDefaults, m_ok, m_apply, m_cancel}) {
        button->setAutoDefault(false);
        button->setDefault(false);
    }
    showIcons();
    m_restoreDefaults->setObjectName(QStringLiteral("restoreDefaults"));
    pageButtons()->addWidget(m_restoreDefaults);
    rightButtons()->addWidget(m_buttons);
    CWindowLook::whenScaled(m_buttons, [this] { m_buttons->layout()->setSpacing(CWindowLook::scaledSize(betweenButtons)); });
    connect(m_restoreDefaults, &QPushButton::clicked, this, &CSettingsWindow::restoreDefaults);
    connect(m_ok, &QPushButton::clicked, this, [this] {
        if (saved())
            close();
    });
    connect(m_apply, &QPushButton::clicked, this, &CSettingsWindow::apply);
    connect(m_cancel, &QPushButton::clicked, this, &QWidget::close);
    enableSearch();
    setKeys({});
    // Nothing to restore while a search finds nothing.
    connect(this, &CSectionsWindow::currentSectionChanged, this, &CSettingsWindow::showRestoreDefaults);
    showTexts();
    showApply();
}

int CSettingsWindow::addSection(CSettingsSection *section, int parentSection)
{
    m_sections.push_back(section);
    connect(section, &CSettingsSection::changed, this, [this] {
        showApply();
        showRestoreDefaults();
    });
    const int index = CSectionsWindow::addSection(section->title(), section, parentSection);
    connect(section, &CSettingsSection::titleChanged, this, [this, section, index] { setSectionName(index, section->title()); });
    return index;
}

CSettingsSection *CSettingsWindow::section(int index) const
{
    return index >= 0 && index < static_cast<int>(m_sections.size()) ? m_sections[static_cast<std::size_t>(index)] : nullptr;
}

bool CSettingsWindow::hasChanges() const
{
    return std::any_of(m_sections.begin(), m_sections.end(), [](const CSettingsSection *section) { return section->hasChanges(); });
}

QPushButton *CSettingsWindow::restoreDefaultsButton() const
{
    return m_restoreDefaults;
}

QPushButton *CSettingsWindow::okButton() const
{
    return m_ok;
}

QPushButton *CSettingsWindow::applyButton() const
{
    return m_apply;
}

QPushButton *CSettingsWindow::cancelButton() const
{
    return m_cancel;
}

void CSettingsWindow::apply()
{
    for (CSettingsSection *section : m_sections)
        section->save();
    showApply();
}

bool CSettingsWindow::saved()
{
    apply();
    return !hasChanges();
}

void CSettingsWindow::restoreDefaults()
{
    CSettingsSection *current = section(currentSection());
    if (current == nullptr)
        return;
    const QString ownText = current->restoreDefaultsText();
    CMessageBox ask(CMessageBox::NoIcon, tr("Restore defaults"), ownText.isEmpty() ? tr("Restore the default values on this page?") : ownText,
                    CMessageBox::NoButton, this);
    QPushButton *restore = ask.addButton(tr("Restore Defaults"), CMessageBox::ResetRole);
    QPushButton *cancel = ask.addButton(CMessageBox::Cancel);
    ask.setDefaultButton(cancel);
    ask.setEscapeButton(cancel);
    ask.exec();
    if (ask.clickedButton() != restore)
        return;
    current->restoreDefaults();
    showApply();
}

void CSettingsWindow::closeWithoutAsking()
{
    m_asksOnClose = false;
    close();
    m_asksOnClose = true;
}

void CSettingsWindow::closeEvent(QCloseEvent *event)
{
    if (!m_asksOnClose || !hasChanges()) {
        event->accept();
        return;
    }
    CMessageBox ask(CMessageBox::Question, tr("Unsaved changes"), tr("Save the changes you made in Settings?"),
                    CMessageBox::NoButton, this);
    QPushButton *discard = ask.addButton(tr("Discard"), CMessageBox::ResetRole);  // aligned left
    QPushButton *save = ask.addButton(tr("Save"), CMessageBox::AcceptRole);
    QPushButton *cancel = ask.addButton(CMessageBox::Cancel);
    ask.setDefaultButton(cancel);
    ask.setEscapeButton(cancel);
    ask.exec();
    if (ask.clickedButton() == discard) {
        for (CSettingsSection *section : m_sections)
            section->revert();
        showApply();
        event->accept();
    } else if (ask.clickedButton() == save) {
        event->setAccepted(saved());
    } else {
        event->ignore();  // the window stays open with every change as it was
    }
}

void CSettingsWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        close();  // a click on Cancel
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return;  // Enter never presses OK
    default:
        CSectionsWindow::keyPressEvent(event);
    }
}

void CSettingsWindow::changeEvent(QEvent *event)
{
    CSectionsWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
    else if (event->type() == QEvent::PaletteChange)
        showIcons();
}

void CSettingsWindow::showEvent(QShowEvent *event)
{
    CSectionsWindow::showEvent(event);
    // The button box makes its accept button the default as it is shown; OK never is (Enter never presses it).
    m_ok->setDefault(false);
}

void CSettingsWindow::showTexts()
{
    setWindowTitle(tr("%1 - Settings").arg(m_programName));
    m_restoreDefaults->setText(tr("Restore Defaults"));
    m_ok->setText(tr("OK"));
    m_apply->setText(tr("Apply"));
    m_cancel->setText(tr("Cancel"));
    for (int index = 0; index < static_cast<int>(m_sections.size()); ++index)
        setSectionName(index, m_sections[static_cast<std::size_t>(index)]->title());
}

void CSettingsWindow::showApply()
{
    // Greyed while nothing differs from what was saved: after Apply, and when every change was set back by hand.
    m_apply->setEnabled(hasChanges());
}

void CSettingsWindow::showRestoreDefaults()
{
    const CSettingsSection *current = section(currentSection());
    m_restoreDefaults->setEnabled(current != nullptr && current->canRestoreDefaults());
}

void CSettingsWindow::showIcons()
{
    // Again after a switch between light and dark. On Windows buttons have no icons.
#ifndef Q_OS_WIN
    m_ok->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    m_apply->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    m_cancel->setIcon(CWindowLook::icon(QStringLiteral("cancel")));
#endif
}

QSize CSettingsWindow::smallestContent() const
{
    QSize smallest = CSectionsWindow::smallestContent();
    if (!m_sections.empty()) {
        const int height = 2 * CWindowLook::scaledSize(edge) + m_sections.front()->sizeHint().height()
                           + CWindowLook::scaledSize(aboveButtons) + m_buttons->sizeHint().height();
        smallest.setHeight(std::max(smallest.height(), height));
    }
    return smallest;
}
