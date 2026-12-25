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

#include "search_results/results_panel.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "search_results/result_look.h"
#include "documents/text_styler.h"
#include "files_on_disk/shown_path.h"
#include "language_switch.h"
#include "search/text_search.h"
#include "search/wait_cursor.h"
#include "search_results/search_in_results_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QApplication>
#include <QClipboard>
#include <QFileInfo>
#include <QMainWindow>
#include <QMenu>
#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// results_panel.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language
// v1.2.174: Paths are shown as Windows writes them
// v1.0.139: Localization is called Regional Formats
// v0.2.72: Initial release

namespace chrono_text {

namespace {

using text_search::Position;
using text_search::Range;

constexpr int firstHeight = 200;

const QString wrapKey = QStringLiteral("search/results-wrap");
const QString purgeKey = QStringLiteral("search/results-purge");

QByteArray bytesOf(ScintillaEditBase *area, const Range &range)
{
    const Position length = range.end - range.start;
    return {reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, static_cast<Scintilla::uptr_t>(range.start), length)), length};
}

// Where a result is in a text that can have changed since: at its place, or else in its line, or else at that line.
Range placeIn(ScintillaEditBase *area, const ResultList::Result &result)
{
    const Position length = area->send(SCI_GETLENGTH);
    const Range place = result.file->place(result.hit);
    if (result.file->isSure() && place.end <= length)
        return place;
    const bool fits = place.start >= 0 && place.end <= length;
    if (fits && !result.text.isEmpty() && bytesOf(area, {place.start, std::min<Position>(place.start + result.text.size(), length)}) == result.text)
        return place;
    const auto line = static_cast<Scintilla::uptr_t>(std::min<Position>(result.line, area->send(SCI_GETLINECOUNT)) - 1);
    const Position start = area->send(SCI_POSITIONFROMLINE, line);
    const Position inLine = result.text.isEmpty() ? -1 : bytesOf(area, {start, area->send(SCI_GETLINEENDPOSITION, line)}).indexOf(result.text);
    return inLine < 0 ? Range{start, start} : Range{start + inLine, start + inLine + result.text.size()};
}

} // namespace

ResultsPanel::ResultsPanel(DocumentTabs *tabs, FileCommands *files, TextStyler *styler, QSettings *settings, std::function<void(const QString &)> showProblem,
                           QMainWindow *window)
    : DockPanel(QStringLiteral("search-results"), Qt::BottomDockWidgetArea, Qt::BottomDockWidgetArea, firstHeight, settings, window)
    , m_tabs(tabs)
    , m_files(files)
    , m_settings(settings)
    , m_showProblem(std::move(showProblem))
    , m_list(new ResultList)
    , m_wraps(isOn(wrapKey))
    , m_purges(isOn(purgeKey))
{
    setWidget(m_list);
    showTranslated(this, [this] { setWindowTitle(tr("Search Results")); });
    m_list->setWrapsLines(m_wraps);
    m_list->showTheme(styler->theme(result_look::language));
    connect(styler, &TextStyler::themeChanged, this, [this, styler] { m_list->showTheme(styler->theme(result_look::language)); });
    connect(m_list, &ResultList::chosen, this, &ResultsPanel::goTo);
    connect(m_list, &ResultList::menuAsked, this, &ResultsPanel::showMenu);
    connect(m_list, &ResultList::changed, this, &ResultsPanel::usableChanged);
    connect(this, &QDockWidget::visibilityChanged, this, &ResultsPanel::usableChanged);
    connect(this, &DockPanel::closed, this, &ResultsPanel::focusText);
}

bool ResultsPanel::isOn(const QString &key) const
{
    return m_settings != nullptr && m_settings->value(key, false).toBool();
}

void ResultsPanel::setRegionalFormats(const CRegionalFormats &regionalFormats)
{
    m_regionalFormats = regionalFormats;
    m_list->setRegionalFormats(regionalFormats);
}

ResultManner ResultsPanel::manner() const
{
    ResultManner manner;
    manner.lineLabel = tr("Line %1:");
    manner.regionalFormats = m_regionalFormats;
    manner.hasOneHitPerRow = m_hasOneHitPerRow;
    return manner;
}

void ResultsPanel::add(const FoundResults &results)
{
    if (m_purges)
        m_list->clear();
    m_list->add(results);
}

void ResultsPanel::focusText()
{
    parentWidget()->window()->activateWindow();  // of the main window, also when the panel is loose
    if (m_tabs->current() != nullptr)
        m_tabs->current()->textArea()->setFocus();
}

void ResultsPanel::switchFocus()
{
    if (isVisible() && m_list->textArea()->hasFocus())
        focusText();
    else
        open();
}

void ResultsPanel::goToNext(bool isBackward)
{
    if (const std::optional<ResultList::Result> result = m_list->next(isBackward))
        goTo(*result);
}

void ResultsPanel::goTo(const ResultList::Result &result)
{
    Document *document = result.file->document();
    const std::vector<Document *> all = m_tabs->documents();
    if (std::find(all.begin(), all.end(), document) == all.end()) {
        if (result.file->path().isEmpty()) {
            m_showProblem(tr("The tab \"%1\" is closed.").arg(result.file->name()));
            return;
        }
        if (!QFileInfo(result.file->path()).exists()) {
            m_showProblem(tr("The file \"%1\" isn't there any more.").arg(shownPath(result.file->path())));
            return;
        }
        document = m_files->openPath(result.file->path());
        if (document == nullptr)
            return;
        result.file->follow(document, false);
    }
    m_tabs->setCurrent(document);
    text_search::select(document->textArea(), placeIn(document->textArea(), result));
    focusText();
}

void ResultsPanel::openSelectedPaths()
{
    for (const QString &path : m_list->selectedPaths()) {
        if (QFileInfo(path).exists())
            m_files->openPath(path);
        else
            m_showProblem(tr("The file \"%1\" isn't there any more.").arg(shownPath(path)));
    }
}

void ResultsPanel::searchInResults()
{
    auto *asker = new SearchInResultsWindow(this);
    connect(asker, &SearchInResultsWindow::asked, this, [this](const SearchOptions &options) {
        const WaitCursor cursor(true);
        m_list->add(m_list->searchedAgain(options, manner()));  // never instead of the results it searched
    });
    asker->open();
}

QMenu *ResultsPanel::showMenu(const QPoint &place)
{
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const auto add = [this, menu](const QString &text, bool isEnabled, const std::function<void()> &run) {
        QAction *action = menu->addAction(text);
        action->setEnabled(isEnabled);
        connect(action, &QAction::triggered, this, run);
        return action;
    };
    const bool hasRows = !m_list->isEmpty();
    const auto copyText = [](const QString &text) { QApplication::clipboard()->setText(text); };
    const bool hasPaths = !m_list->selectedPaths().isEmpty();
    add(tr("Find in these search results..."), hasRows, [this] { searchInResults(); });
    menu->addSeparator();
    add(tr("Fold all"), hasRows, [this] { m_list->foldAll(true); });
    add(tr("Unfold all"), hasRows, [this] { m_list->foldAll(false); });
    menu->addSeparator();
    add(tr("Copy"), text_search::hasSelection(m_list->textArea()), [this] { m_list->copy(); });
    add(tr("Copy Selected Line(s)"), !m_list->selectedLines().isEmpty(), [this, copyText] { copyText(m_list->selectedLines()); });
    add(tr("Copy Selected Pathname(s)"), hasPaths, [this, copyText] { copyText(shownPath(m_list->selectedPaths().join(u'\n'))); });
    add(tr("Select all"), hasRows, [this] { m_list->selectAll(); });
    add(tr("Clear all"), hasRows, [this] { m_list->clear(); });
    menu->addSeparator();
    add(tr("Open Selected Pathname(s)"), hasPaths, [this] { openSelectedPaths(); });
    menu->addSeparator();
    const auto addTick = [&](const QString &text, bool &value, const QString &key, const std::function<void()> &use) {
        QAction *action = menu->addAction(text);
        action->setCheckable(true);
        action->setChecked(value);
        connect(action, &QAction::toggled, this, [this, &value, key, use](bool isChosen) {
            value = isChosen;
            if (m_settings != nullptr)
                m_settings->setValue(key, isChosen);
            use();
        });
    };
    addTick(tr("Word wrap long lines"), m_wraps, wrapKey, [this] { m_list->setWrapsLines(m_wraps); });
    addTick(tr("Purge for every search"), m_purges, purgeKey, [] {});
    menu->popup(place);
    return menu;
}

} // namespace chrono_text
