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
#include "marks/marker.h"
#include "search/match_counter.h"
#include "search_results/find_all.h"

#include <QEventLoop>

// --- Version ------------------------------------------------------------
// finder_macros.cpp 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Initial release

namespace chrono_text {

// The searches of a macro.

void Finder::note(SearchStep::Action action)
{
    if (m_isRun)
        return;
    SearchStep step{action, m_options};
    step.options.mayGoBackWithExpression = false;  // no choice of the window
    emit used(step);
}

Answer Finder::ask(const Question &question)
{
    const QString which = question.title + u'\n' + question.text;
    if (const auto known = m_answers.constFind(which); m_isRun && known != m_answers.cend())
        return *known;
    const Answer answer = m_asker(isOpen() ? static_cast<QWidget *>(m_window) : m_mainWindow, question);
    if (m_isRun)
        m_answers.insert(which, answer);
    return answer;
}

void Finder::startRun()
{
    m_isRun = true;
    m_answers.clear();
}

void Finder::endRun()
{
    m_isRun = false;
    m_answers.clear();
}

bool Finder::isSearching() const
{
    return m_run != nullptr || m_counter->isCounting() || m_marker->isMarking() || (m_findAll != nullptr && m_findAll->isSearching());
}

// The next step of the macro needs what this one finds.
void Finder::waitForEnd(const std::function<bool()> &isStopped)
{
    if (!isSearching())
        return;
    QEventLoop loop;
    QTimer look;
    connect(&look, &QTimer::timeout, &loop, [this, &loop, &isStopped] {
        if (isStopped()) {
            stopSearching();
            if (m_run != nullptr)
                m_run->cancel();
        }
        if (!isSearching())
            loop.quit();
    });
    look.start(1);
    loop.exec();
}

bool Finder::play(const SearchStep &step, const std::function<bool()> &isStopped)
{
    using Action = SearchStep::Action;
    const bool isOfMarks = step.action == Action::ClearMarks || step.action == Action::CopyMarks;
    if (m_ownOptions || area() == nullptr || (step.options.text.isEmpty() && !isOfMarks))
        return true;
    if (m_window == nullptr)
        makeWindow();
    waitForEnd(isStopped);  // what the user started before the macro
    m_isRunStopped = false;
    m_ownOptions = m_options;
    m_options = step.options;
    m_options.mayGoBackWithExpression = m_findSettings.searchesExpressionsBackward;
    switch (step.action) {
    case Action::FindNext:
    case Action::FindPrevious:
        find(step.action == Action::FindPrevious);
        break;
    case Action::Count:
        count();
        break;
    case Action::FindAll:
    case Action::FindAllInAll:
        findAll(step.action == Action::FindAllInAll);
        break;
    case Action::Replace:
        replace();
        break;
    case Action::ReplaceAll:
        replaceAll();
        break;
    case Action::ReplaceInAll:
        replaceInAll();
        break;
    case Action::FindInFiles:
        findInFiles();
        break;
    case Action::ReplaceInFiles:
        replaceInFiles();
        break;
    case Action::MarkAll:
        markAll();
        break;
    case Action::ClearMarks:
        clearMarks();
        break;
    case Action::CopyMarks:
        copyMarks();
        break;
    }
    waitForEnd(isStopped);
    m_options = *std::exchange(m_ownOptions, std::nullopt);
    return !m_isRunStopped && !isStopped();
}

} // namespace chrono_text
