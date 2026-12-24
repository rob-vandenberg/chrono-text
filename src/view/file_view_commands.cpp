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

#include "view/file_view_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "files_on_disk/shown_path.h"
#include "view/file_monitor.h"
#include "view/summary_window.h"
#include "view/text_summary.h"

#include <QAction>
#include <QFileInfo>
#include <QMenu>

// --- Version ------------------------------------------------------------
// file_view_commands.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.0.139: Localization is called Regional Formats
// v0.2.81: Initial release

namespace chrono_text {

namespace {

const std::map<Command, Browser> &browserCommands()
{
    static const std::map<Command, Browser> commands{{Command::ViewInDefaultBrowser, Browser::Default}, {Command::ViewInFirefox, Browser::Firefox}, {Command::ViewInChrome, Browser::Chrome}};
    return commands;
}

} // namespace

FileViewCommands::FileViewCommands(const Parts &parts, const std::map<Command, QAction *> &actions, std::function<void(const QString &)> showMessage, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
    , m_actions(actions)
    , m_showMessage(std::move(showMessage))
    , m_browsers(standardBrowsers())
{
    m_actions.at(Command::Monitoring)->setCheckable(true);
    connect(m_parts.tabs, &DocumentTabs::currentChanged, this, &FileViewCommands::showUsable);
    connect(m_parts.tabs, &DocumentTabs::documentChanged, this, &FileViewCommands::showUsable);
    // A browser can be installed while the program runs.
    if (const auto *menu = qobject_cast<QMenu *>(m_actions.at(Command::ViewInFirefox)->parent()))
        connect(menu, &QMenu::aboutToShow, this, &FileViewCommands::showUsable);
    setBrowsers(m_browsers);
}

void FileViewCommands::setBrowsers(Browsers browsers)
{
    m_browsers = std::move(browsers);
    for (const auto &[command, browser] : browserCommands())
        m_actions.at(command)->setVisible(m_browsers.isInstalled(browser));
    showUsable();
}

void FileViewCommands::showUsable()
{
    const Document *document = m_parts.tabs->current();
    const bool hasFile = document != nullptr && !document->isNew() && !document->isUnreachable();
    for (const auto &[command, browser] : browserCommands()) {
        m_actions.at(command)->setEnabled(hasFile);
        if (sender() != m_parts.tabs)
            m_actions.at(command)->setVisible(m_browsers.isInstalled(browser));
    }
    m_actions.at(Command::Monitoring)->setEnabled(hasFile);
    m_actions.at(Command::Monitoring)->setChecked(document != nullptr && document->isFollowing());
}

bool FileViewCommands::run(Command command)
{
    if (const auto browser = browserCommands().find(command); browser != browserCommands().end()) {
        open(browser->second);
        return true;
    }
    if (command == Command::Summary) {
        showSummary();
        return true;
    }
    if (command == Command::Monitoring) {
        monitor();
        showUsable();
        return true;
    }
    return false;
}

void FileViewCommands::open(Browser browser)
{
    const Document *document = m_parts.tabs->current();
    if (document != nullptr && !document->isNew() && !m_browsers.open(browser, QUrl::fromLocalFile(document->path())))
        m_showMessage(tr("The browser can't be started."));
}

void FileViewCommands::showSummary()
{
    if (const Document *document = m_parts.tabs->current(); document != nullptr)
        (new SummaryWindow(summaryText(*document, m_regionalFormats), m_parts.window))->show();
}

void FileViewCommands::monitor()
{
    Document *document = m_parts.tabs->current();
    if (document == nullptr || document->isNew())
        return;
    if (auto *monitor = document->findChild<FileMonitor *>(Qt::FindDirectChildrenOnly); monitor != nullptr && document->isFollowing()) {
        monitor->stop();
        return;
    }
    if (document->isUnsaved()) {
        Question question;
        question.kind = Question::Kind::Information;
        question.title = tr("Monitoring");
        question.text = tr("Save the changes first, then start monitoring.");
        m_parts.files->askQuestion(question);
        return;
    }
    auto *monitor = new FileMonitor(document);
    const auto tellLost = [this, path = document->path()] { m_showMessage(tr("Monitoring stopped: the file \"%1\" is gone.").arg(shownPath(path))); };
    connect(monitor, &FileMonitor::lost, this, tellLost);
    if (!monitor->start()) {
        monitor->deleteLater();
        QFileInfo::exists(document->path()) ? m_showMessage(tr("Cannot open file \"%1\".").arg(shownPath(document->path()))) : tellLost();
    }
}

} // namespace chrono_text
