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

#include "chrono/dialog/c_window_blocker.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "files_on_disk/shown_path.h"
#include "search/search_progress_window.h"
#include "search/wait_cursor.h"
#include "search_results/results_panel.h"

#include <QDir>
#include <QFileInfo>

#include <utility>

// --- Version ------------------------------------------------------------
// finder_files.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.156: Our own modal in place of Qt's
// v1.0.139: Localization is called Regional Formats
// v0.2.107: Searches in files of a macro are recorded and played
// v0.2.92: Keeps the old version of a file
// v0.2.74: Replace in Files
// v0.2.73: Initial release

namespace chrono_text {

void Finder::followFolder()
{
    const Document *document = m_tabs->current();
    if (m_window != nullptr)
        m_window->setCurrentFolder(document == nullptr || document->isNew() ? QString() : QFileInfo(document->path()).absolutePath());
}

std::optional<FilesIn> Finder::filesWanted(const QString &name)
{
    QString folder = m_options.folder.trimmed();
    if (folder == QLatin1String("~") || QDir::fromNativeSeparators(folder).startsWith(QLatin1String("~/")))
        folder.replace(0, 1, QDir::homePath());
    if (folder.isEmpty()) {
        showResult(ResultLine::Kind::Problem, tr("%1: Choose the folder to search.").arg(name));
        return std::nullopt;
    }
    if (!QDir::isAbsolutePath(folder) || !QFileInfo(folder).isDir()) {
        showResult(ResultLine::Kind::Problem, tr("%1: The folder \"%2\" doesn't exist.").arg(name, shownPath(folder)));
        return std::nullopt;
    }
    return FilesIn{QDir::cleanPath(folder), FileFilters(m_options.filters), m_options.isInSubFolders, m_options.isInHiddenFolders};
}

void Finder::watch(FilesRun *run, const QString &name)
{
    m_run = run;
    m_runName = name;
    m_window->setMayUseFiles(false);
    m_searchedFor.start();
    constexpr int oftenEnough = 100;  // milliseconds
    m_progressTimer.start(oftenEnough);
}

void Finder::stopWatching()
{
    m_run = nullptr;
    m_progressTimer.stop();
    if (m_progress != nullptr) {
        m_progress->hide();
        m_progress->deleteLater();
        m_progress = nullptr;
    }
    m_window->setMayUseFiles(true);
}

void Finder::findInFiles()
{
    if (m_findInFiles == nullptr || m_run != nullptr || area() == nullptr)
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
    const std::optional<FilesIn> where = filesWanted(tr("Find in Files"));
    if (!where)
        return;
    note(SearchStep::Action::FindInFiles);
    showResult(ResultLine::Kind::Information, tr("Find in Files: searching..."));
    m_findInFiles->start({.options = m_options,
                          .query = query,
                          .where = *where,
                          .searchesSavedFiles = m_findSettings.searchesSavedFiles,
                          .rules = m_decodeRules});
    watch(m_findInFiles, tr("Find in Files"));
}

void Finder::replaceInFiles()
{
    if (m_replaceInFiles == nullptr || m_run != nullptr || area() == nullptr || !startReplacing())
        return;
    rememberFiles();
    stopSearching();
    const text_search::Query query = text_search::queryFor(m_options);
    if (refusesExpression(query))
        return;
    const QString name = tr("Replace in Files");
    const std::optional<FilesIn> where = filesWanted(name);
    if (!where)
        return;
    const QString filters = m_options.filters.trimmed();
    const ReplaceInFiles::Wanted wanted{.options = m_options, .query = query, .where = *where, .rules = m_decodeRules, .oldVersion = m_oldVersion};
    const Question question{.kind = Question::Kind::Warning,
                            .title = name,
                            .text = (filters.isEmpty() ? tr("Replace all occurrences in: %1, for every file?").arg(shownPath(where->folder))
                                                       : tr("Replace all occurrences in: %1, for files: %2?").arg(shownPath(where->folder), filters))
                                    + QStringLiteral("\n\n") + tr("Files on disk are changed at once, and Undo doesn't bring them back."),
                            .answers = {Answer::Replace, Answer::Cancel},
                            .defaultAnswer = Answer::Cancel};
    if (ask(question) != Answer::Replace)
        return;
    note(SearchStep::Action::ReplaceInFiles);
    showResult(ResultLine::Kind::Information, tr("Replace in Files: replacing..."));
    m_replaceInFiles->start(wanted);
    watch(m_replaceInFiles, name);
}

void Finder::showFilesProgress()
{
    const FilesRun::Progress progress = m_run->progress();
    const bool isNew = m_progress == nullptr;
    if (isNew) {
        // A short search is over before its window could be read.
        constexpr int tooShortToShow = 300;  // milliseconds
        if (m_searchedFor.elapsed() < tooShortToShow)
            return;
        m_progress = new SearchProgressWindow(m_runName, m_run == m_replaceInFiles ? tr("Replaced:") : tr("Hits:"), m_mainWindow);
        connect(m_progress, &SearchProgressWindow::cancelled, m_run, &FilesRun::cancel);
        // The keyboard stays where the user is.
        m_progress->setAttribute(Qt::WA_ShowWithoutActivating, !m_window->isActiveWindow());
    }
    m_progress->showProgress(shownPath(progress.folder), progress.file, number(progress.hits), progress.done, progress.files);
    if (isNew)
        m_progress->show();
}

void Finder::showFoundInFiles(const FindInFiles::Summary &summary)
{
    // Who went on working in the text meanwhile keeps the keyboard there.
    const bool isWaitedFor = m_window->isActiveWindow() || (m_progress != nullptr && m_progress->isActiveWindow());
    stopWatching();
    m_isRunStopped = summary.isStopped;
    const bool staysOpen = isOpen() && (summary.hits == 0 || summary.tookTooLong || m_findSettings.staysOpenAfterFindAll);
    if (!staysOpen && isOpen())
        CWindowBlocker::close(m_window);  // also while a dialog is open
    m_panel->open(isWaitedFor);
    if (staysOpen && isWaitedFor)
        m_window->activateWindow();
    SearchOptions options = m_options;
    options.wrapsAround = true;  // it doesn't count here
    QString result = ResultList::summary(summary.hits, summary.files, summary.searched, m_regionalFormats, summary.skipped);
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

void Finder::showReplacedInFiles(const ReplaceInFiles::Summary &summary)
{
    stopWatching();
    m_isRunStopped = summary.isStopped;
    qint64 replaced = summary.replaced;
    int files = summary.files;
    int waiting = 0;  // tabs, to be saved
    QStringList problems;
    for (const ReplaceInFiles::NotReplaced &each : summary.notReplaced) {
        switch (each.problem) {
        case ReplaceInFiles::Problem::ReadOnly:
            problems += tr("%1: it is read-only.").arg(shownPath(each.path));
            break;
        case ReplaceInFiles::Problem::Encoding:
            problems += tr("%1: its encoding, %2, can't hold the new text.").arg(shownPath(each.path), each.encoding);
            break;
        case ReplaceInFiles::Problem::Bytes:
            problems += tr("%1: it holds bytes that don't belong to its encoding, %2.").arg(shownPath(each.path), each.encoding);
            break;
        case ReplaceInFiles::Problem::TooLarge:
            problems += tr("%1: its text would become larger than 2 GB.").arg(shownPath(each.path));
            break;
        case ReplaceInFiles::Problem::TooLong:
            problems += tr("%1: the regular expression takes too long in it.").arg(shownPath(each.path));
            break;
        case ReplaceInFiles::Problem::Changed:
            problems += tr("%1: another program changed it meanwhile.").arg(shownPath(each.path));
            break;
        case ReplaceInFiles::Problem::DiskFull:
            problems += tr("%1: the disk is full.").arg(shownPath(each.path));
            break;
        case ReplaceInFiles::Problem::OldVersion:
            problems += tr("%1: its old version could not be kept in \"%2\".").arg(shownPath(each.path), shownPath(each.encoding));
            break;
        case ReplaceInFiles::Problem::Failed:
            problems += tr("%1: it can't be written. Its folder may not take new files.").arg(shownPath(each.path));
            break;
        }
    }
    // The files that are open: the text in their tab is replaced, with Undo. After Cancel nothing changes any more.
    for (const ReplaceInFiles::InTab &each : summary.isStopped ? std::vector<ReplaceInFiles::InTab>() : summary.inTabs) {
        if (each.document == nullptr) {
            problems += tr("%1: its tab was closed meanwhile.").arg(shownPath(each.path));
            continue;
        }
        try {
            const WaitCursor cursor(true);
            const qint64 before = replaced;
            if (const QString problem = replaceInTab(each.document, shownPath(each.path), summary.wanted.options, summary.wanted.query, replaced); !problem.isEmpty())
                problems += problem;
            if (replaced > before) {
                ++files;
                ++waiting;
            }
        } catch (const text_search::TakesTooLong &) {
            problems += tr("%1: the regular expression takes too long in it.").arg(shownPath(each.path));
        }
    }
    QString result = tr("Replaced %1 in %2.", "312 occurrences / 14 files")
                         .arg(replaced == 1 ? tr("1 occurrence") : tr("%1 occurrences").arg(number(replaced)), files == 1 ? tr("1 file") : tr("%1 files").arg(number(files)));
    if (waiting > 0)
        result += u' ' + (waiting == 1 ? tr("1 file is open and waits to be saved.") : tr("%1 files are open and wait to be saved.").arg(number(waiting)));
    if (summary.isStopped)
        result += u' ' + tr("(stopped)");
    SearchOptions options = summary.wanted.options;
    options.wrapsAround = true;  // it doesn't count here
    QStringList reasons;
    if (summary.skipped > 0)
        reasons += tr("Files and folders that were skipped, because they aren't text or may not be read: %1").arg(number(summary.skipped));
    if (replaced == 0 && problems.isEmpty())
        reasons += reasonNothingFound(options);
    reasons.removeAll(QString());
    showResult(problems.isEmpty() ? ResultLine::Kind::Information : ResultLine::Kind::Problem, result, reasons.join(u'\n'));
    if (problems.isEmpty())
        return;
    constexpr qsizetype mostShown = 15;
    QString names = problems.mid(0, mostShown).join(u'\n');
    if (problems.size() > mostShown)
        names += u'\n' + tr("and %1 more").arg(number(problems.size() - mostShown));
    ask({.kind = Question::Kind::Warning, .title = tr("Replace in Files"), .text = result + QStringLiteral("\n\n") + tr("Not replaced in:") + u'\n' + names});
}

} // namespace chrono_text
