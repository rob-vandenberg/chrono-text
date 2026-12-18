// SPDX-License-Identifier: AGPL-3.0-only
//
// CShortcutsWindow, the window Keyboard Shortcuts of a Chrono program that gives its shortcuts a window of their own.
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

#include "shared/sections_window/pages/c_shortcuts_window.h"
#include "shared/sections_window/c_settings_file.h"
#include "shared/sections_window/c_window_look.h"
#include "shared/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QCloseEvent>
#include <QDate>
#include <QSettings>

#include <utility>

// --- Version ------------------------------------------------------------
// c_shortcuts_window.cpp 0.3.132

// --- Version history ----------------------------------------------------
// v0.3.132: A smallest size of its own
// v0.2.104: Import is no longer only from a file
// v0.2.97: It has Import and Export when the program writes and reads its file
// v0.2.96: Initial release

namespace {

constexpr int smallestPage = 400;
const QString pageKey = QStringLiteral("shortcuts-window/page");

} // namespace

CShortcutsWindow::CShortcutsWindow(const QString &programName, QSettings *settings, CShortcutProgram &program, File file, QSize firstSize, QSize smallestSize,
                                   QWidget *parent)
    : CSettingsWindow(programName, settings, QStringLiteral("shortcuts-window/place"), firstSize, smallestSize,
                      file.parts && file.read ? Files::ImportAndExport : Files::None, parent)
    , m_programName(programName)
    , m_file(std::move(file))
{
    if (m_file.read)
        setFileReader(m_file.read);
    CKeyboardShortcutsSection::addPagesTo(*this, program);
    showTexts();
    openLastPage();
    // While a search finds nothing the page of before it stays the last.
    connect(this, &CSectionsWindow::currentSectionChanged, this, [this] {
        if (const auto *page = qobject_cast<CKeyboardShortcutsSection *>(shownSection()); page != nullptr)
            m_lastPage = page->pageId();
    });
}

void CShortcutsWindow::openLastPage()
{
    if (settings() != nullptr)
        m_lastPage = settings()->value(pageKey).toString();
    for (int index = 0; index < sectionCount(); ++index) {
        if (const auto *page = qobject_cast<CKeyboardShortcutsSection *>(section(index)); page != nullptr && page->isPage(m_lastPage)) {
            setCurrentSection(index);
            return;
        }
    }
}

QString CShortcutsWindow::titleText() const
{
    return tr("Keyboard Shortcuts");
}

QString CShortcutsWindow::closeQuestion() const
{
    return tr("Save the changes you made in Keyboard Shortcuts?");
}

CSettingsWindow::FileTexts CShortcutsWindow::fileTexts(int skipped) const
{
    return {.importTitle = tr("Import Keyboard Shortcuts"),
            .exportTitle = tr("Export Keyboard Shortcuts"),
            .importTip = tr("Import keyboard shortcuts"),
            .exportTip = tr("Export all keyboard shortcuts to a file"),
            .fileName = tr("%1 shortcuts %2", "the name of a file: program and date").arg(m_programName, QDate::currentDate().toString(Qt::ISODate)),
            .importFilter = tr("Keyboard shortcuts (*.json *.xml)"),
            .exportFilter = tr("Keyboard shortcuts (*.json)"),
            .skipped = tr("Skipped shortcuts: %1. This version of %2 doesn't know them, or their key isn't allowed.").arg(skipped).arg(m_programName)};
}

int CShortcutsWindow::smallestPageHeight() const
{
    return CWindowLook::scaledSize(smallestPage);
}

void CShortcutsWindow::closeEvent(QCloseEvent *event)
{
    CSettingsWindow::closeEvent(event);
    if (event->isAccepted() && settings() != nullptr && !m_lastPage.isEmpty())
        settings()->setValue(pageKey, m_lastPage);
}
