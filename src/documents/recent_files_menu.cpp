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


#include "documents/recent_files_menu.h"

#include "keyboard_commands.h"

#include "documents/file_commands.h"
#include "documents/recent_files.h"
#include "language_switch.h"

#include <QAction>
#include <QCoreApplication>
#include <QKeySequence>
#include <QMenu>

// --- Version ------------------------------------------------------------
// recent_files_menu.cpp 0.0.31

// --- Version history ----------------------------------------------------
// v0.0.31: Marks the items that work, for the Keyboard shortcuts section
// v0.0.12: Initial release

namespace chrono_text {

namespace {

QString entryText(int number, QString path)
{
    path.replace(QLatin1Char('&'), QStringLiteral("&&"));  // a "&" in the path is shown, never a mnemonic
    // "&1:" to "&9:", then "1&0:": the underlined digit is the mnemonic.
    const QString label = number < 10 ? QStringLiteral("&%1:").arg(number) : QStringLiteral("1&0:");
    return label + QLatin1Char(' ') + path;
}

} // namespace

RecentFilesMenu::RecentFilesMenu(QMenu *fileMenu, QAction *before, RecentFiles *recent, FileCommands *files)
    : QObject(fileMenu)
    , m_menu(fileMenu)
    , m_before(before)
    , m_recent(recent)
    , m_files(files)
    , m_separatorAfterEntries(new QAction(fileMenu))
    , m_restore(new QAction(fileMenu))
    , m_openAll(new QAction(fileMenu))
    , m_empty(new QAction(fileMenu))
    , m_separatorAfterCommands(new QAction(fileMenu))
{
    m_separatorAfterEntries->setSeparator(true);
    m_separatorAfterCommands->setSeparator(true);
    m_restore->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+T"), QKeySequence::PortableText));
    markWorking(m_restore, QStringLiteral("Restore Recent Closed File"));
    markWorking(m_openAll, QStringLiteral("Open All Recent Files"));
    markWorking(m_empty, QStringLiteral("Empty Recent Files List"));
    m_menu->insertActions(m_before, {m_separatorAfterEntries, m_restore, m_openAll, m_empty, m_separatorAfterCommands});
    showTranslated(m_menu, [this] {
        m_restore->setText(QCoreApplication::translate("Menu", "Restore Recent Closed File"));
        m_openAll->setText(QCoreApplication::translate("Menu", "Open All Recent Files"));
        m_empty->setText(QCoreApplication::translate("Menu", "Empty Recent Files List"));
    });
    connect(m_restore, &QAction::triggered, this, [this] {
        if (!m_recent->paths().isEmpty())
            m_files->openPath(m_recent->paths().constFirst());
    });
    connect(m_openAll, &QAction::triggered, this, [this] {
        for (const QString &path : m_recent->paths())
            m_files->openPath(path);
    });
    connect(m_empty, &QAction::triggered, m_recent, &RecentFiles::clear);
    connect(m_recent, &RecentFiles::changed, this, &RecentFilesMenu::rebuild);
    rebuild();
}

QStringList RecentFilesMenu::entryTexts() const
{
    QStringList texts;
    for (const QAction *entry : m_entries)
        texts.append(entry->text());
    return texts;
}

QAction *RecentFilesMenu::restoreAction() const
{
    return m_restore;
}

QAction *RecentFilesMenu::openAllAction() const
{
    return m_openAll;
}

QAction *RecentFilesMenu::emptyAction() const
{
    return m_empty;
}

void RecentFilesMenu::rebuild()
{
    // An entry may be rebuilt away while its own click is being handled: it leaves the menu now and goes later.
    for (QAction *entry : m_entries) {
        m_menu->removeAction(entry);
        entry->deleteLater();
    }
    m_entries.clear();
    const QStringList paths = m_recent->paths();
    for (int index = 0; index < paths.size(); ++index) {
        auto *entry = new QAction(entryText(index + 1, paths[index]), m_menu);
        connect(entry, &QAction::triggered, this, [this, path = paths[index]] { m_files->openPath(path); });
        m_menu->insertAction(m_separatorAfterEntries, entry);
        m_entries.push_back(entry);
    }
    const bool shown = !paths.isEmpty();
    for (QAction *part : {m_separatorAfterEntries, m_restore, m_openAll, m_empty, m_separatorAfterCommands})
        part->setVisible(shown);
}

} // namespace chrono_text
