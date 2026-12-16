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

#include "search/finder.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "search/search_progress_window.h"
#include "search_results/results_panel.h"

#include <QDir>
#include <QFileInfo>

#include <utility>

// --- Version ------------------------------------------------------------
// finder_files.cpp 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Initial release

namespace chrono_text {

void Finder::followFolder()
{
    const Document *document = m_tabs->current();
    if (m_window != nullptr)
        m_window->setCurrentFolder(document == nullptr || document->isNew() ? QString() : QFileInfo(document->path()).absolutePath());
}

void Finder::findInFiles()
{
    if (m_findInFiles == nullptr || m_findInFiles->isSearching() || area() == nullptr)
        return;
    if (m_options.text.isEmpty()) {
        m_window->startTyping();
        return;
    }
    remember();
    rememberFiles();
    stopSearching();
    clearResult();
    const text_search::Query query = text_search::queryFor(m_options);
    if (refusesExpression(query))
        return;
    QString folder = m_options.folder.trimmed();
    if (folder == QLatin1String("~") || folder.startsWith(QLatin1String("~/")))
        folder.replace(0, 1, QDir::homePath());
    if (folder.isEmpty()) {
        showResult(ResultLine::Kind::Problem, tr("Find in Files: Choose the folder to search."));
        return;
    }
    if (!QDir::isAbsolutePath(folder) || !QFileInfo(folder).isDir()) {
        showResult(ResultLine::Kind::Problem, tr("Find in Files: The folder \"%1\" doesn't exist.").arg(folder));
        return;
    }
    m_window->setMayFindInFiles(false);
    showResult(ResultLine::Kind::Information, tr("Find in Files: searching..."));
    m_findInFiles->start({.options = m_options,
                          .query = query,
                          .where = {folder, FileFilters(m_options.filters), m_options.isInSubFolders, m_options.isInHiddenFolders},
                          .searchesSavedFiles = m_findSettings.searchesSavedFiles,
                          .rules = m_decodeRules});
    m_searchedFor.start();
    constexpr int oftenEnough = 100;  // milliseconds
    m_progressTimer.start(oftenEnough);
}

void Finder::showFilesProgress()
{
    const FindInFiles::Progress progress = m_findInFiles->progress();
    if (m_progress == nullptr) {
        // A short search is over before its window could be read.
        constexpr int tooShortToShow = 300;  // milliseconds
        if (m_searchedFor.elapsed() < tooShortToShow)
            return;
        m_progress = new SearchProgressWindow(m_mainWindow);
        connect(m_progress, &SearchProgressWindow::cancelled, m_findInFiles, &FindInFiles::cancel);
        m_progress->showProgress(progress.folder, progress.file, number(progress.hits), progress.done, progress.files);
        // The keyboard stays where the user is.
        m_progress->setAttribute(Qt::WA_ShowWithoutActivating, !m_window->isActiveWindow());
        m_progress->show();
        return;
    }
    m_progress->showProgress(progress.folder, progress.file, number(progress.hits), progress.done, progress.files);
}

void Finder::showFoundInFiles(const FindInFiles::Summary &summary)
{
    m_progressTimer.stop();
    // Who went on working in the text meanwhile keeps the keyboard there.
    const bool isWaitedFor = m_window->isActiveWindow() || (m_progress != nullptr && m_progress->isActiveWindow());
    if (m_progress != nullptr) {
        m_progress->hide();
        m_progress->deleteLater();
        m_progress = nullptr;
    }
    m_window->setMayFindInFiles(true);
    const bool staysOpen = isOpen() && (summary.hits == 0 || summary.tookTooLong || m_findSettings.staysOpenAfterFindAll);
    if (!staysOpen && isOpen())
        m_window->close();
    m_panel->open(isWaitedFor);
    if (staysOpen && isWaitedFor)
        m_window->activateWindow();
    SearchOptions options = m_options;
    options.wrapsAround = true;  // it doesn't count here
    QString result = ResultList::summary(summary.hits, summary.files, summary.searched, m_localization, summary.skipped);
    if (summary.isStopped)
        result += u' ' + tr("(stopped)");
    if (summary.tookTooLong) {
        showResult(ResultLine::Kind::Problem, tr("Find in Files: This regular expression takes too long in some files. They count as skipped."), result);
        return;
    }
    const QString reason = summary.hits == 0 ? reasonNothingFound(options) : QString();
    if (staysOpen || summary.hits == 0)
        showResult(summary.hits == 0 ? ResultLine::Kind::Problem : ResultLine::Kind::Information, tr("Find in Files: %1").arg(result), reason);
}

} // namespace chrono_text
