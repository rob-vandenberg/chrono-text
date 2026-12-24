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

#include "files_on_disk/shown_path.h"
#include "keyboard_commands.h"

#include "documents/file_commands.h"
#include "documents/recent_files.h"
#include "language_switch.h"

#include <QAction>
#include <QCoreApplication>
#include <QKeySequence>
#include <QFileInfo>
#include <QMenu>

#include <algorithm>

// --- Version ------------------------------------------------------------
// recent_files_menu.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v0.1.55: In a submenu, and how the files are shown
// v0.0.31: Marks the items that work, for the Keyboard shortcuts section
// v0.0.12: Initial release

namespace chrono_text {

namespace {

QString entryText(int number, QString path)
{
    path = chrono_text::shownPath(path);
    path.replace(QLatin1Char('&'), QStringLiteral("&&"));  // a "&" in the path is shown, never a mnemonic
    // "&1:" to "&9:", then "1&0:": the underlined digit is the mnemonic. The entries above ten have none.
    const QString label = number < 10 ? QStringLiteral("&%1:").arg(number) : number == 10 ? QStringLiteral("1&0:") : QStringLiteral("%1:").arg(number);
    return label + QLatin1Char(' ') + path;
}

} // namespace

RecentFilesMenu::RecentFilesMenu(QMenu *fileMenu, QAction *before, RecentFiles *recent, FileCommands *files)
    : QObject(fileMenu)
    , m_menu(fileMenu)
    , m_submenu(new QMenu(fileMenu))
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
        m_submenu->setTitle(QCoreApplication::translate("Menu", "Recent Files"));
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

void RecentFilesMenu::setLook(bool hasSubmenu, FileSettings::RecentShown shown, int length)
{
    if (hasSubmenu == m_hasSubmenu && shown == m_shown && length == m_length)
        return;
    const bool isMoved = hasSubmenu != m_hasSubmenu;
    m_hasSubmenu = hasSubmenu;
    m_shown = shown;
    m_length = length;
    if (isMoved)
        place();
    rebuild();
}

// The commands keep their keys: these belong to the action, wherever it stands.
void RecentFilesMenu::place()
{
    const QList<QAction *> commands{m_separatorAfterEntries, m_restore, m_openAll, m_empty};
    for (QAction *command : commands)
        (m_hasSubmenu ? m_menu : m_submenu)->removeAction(command);
    if (m_hasSubmenu) {
        m_submenu->addActions(commands);
        m_menu->insertMenu(m_separatorAfterCommands, m_submenu);
    } else {
        m_menu->removeAction(m_submenu->menuAction());
        m_menu->insertActions(m_separatorAfterCommands, commands);
    }
}

QString RecentFilesMenu::shownPath(const QString &path) const
{
    switch (m_shown) {
    case FileSettings::RecentShown::FileName:
        return QFileInfo(path).fileName();
    case FileSettings::RecentShown::Shortened:
        return shortened(path, m_length);
    case FileSettings::RecentShown::FullPath:
        break;
    }
    return path;
}

QString RecentFilesMenu::shortened(const QString &path, int length)
{
    const QString dots = QStringLiteral("...");
    const QString name = QFileInfo(path).fileName();
    if (path.size() <= length)
        return path;
    const qsizetype besideDots = length - dots.size();
    if (name.size() <= besideDots)
        return dots + path.right(besideDots);
    if (name.size() <= length)
        return name;
    const qsizetype room = std::max<qsizetype>(besideDots, 1);
    return name.left(room - room / 2) + dots + name.right(room / 2);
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
        m_submenu->removeAction(entry);
        entry->deleteLater();
    }
    m_entries.clear();
    QMenu *menu = m_hasSubmenu ? m_submenu : m_menu;
    const QStringList paths = m_recent->paths();
    for (int index = 0; index < paths.size(); ++index) {
        auto *entry = new QAction(entryText(index + 1, shownPath(paths[index])), menu);
        connect(entry, &QAction::triggered, this, [this, path = paths[index]] { m_files->openPath(path); });
        menu->insertAction(m_separatorAfterEntries, entry);
        m_entries.push_back(entry);
    }
    const bool shown = !paths.isEmpty();
    m_submenu->menuAction()->setVisible(shown);
    for (QAction *part : {m_separatorAfterEntries, m_restore, m_openAll, m_empty, m_separatorAfterCommands})
        part->setVisible(shown);
}

} // namespace chrono_text
