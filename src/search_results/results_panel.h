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

#pragma once

#include "panels/dock_panel.h"
#include "search_results/result_list.h"

#include <functional>

class QMenu;

// --- Version ------------------------------------------------------------
// results_panel.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v0.2.72: Initial release

namespace chrono_text {

class DocumentTabs;
class FileCommands;
class TextStyler;

// The panel Search Results at the bottom of the window: the list, its menu, and going to a result.
class ResultsPanel : public DockPanel
{
    Q_OBJECT

public:
    ResultsPanel(DocumentTabs *tabs, FileCommands *files, TextStyler *styler, QSettings *settings, std::function<void(const QString &)> showProblem,
                 QMainWindow *window);

    ResultList *list() const { return m_list; }
    void setRegionalFormats(const CRegionalFormats &regionalFormats);
    // Whether a line with several matches stands in the list once for each.
    void setOneHitPerRow(bool hasOneHitPerRow) { m_hasOneHitPerRow = hasOneHitPerRow; }
    ResultManner manner() const;
    // A search is about to start: what was there goes, when the user wants that.
    void add(const FoundResults &results);

    // To the list, or from there back to the text.
    void switchFocus();
    void goToNext(bool isBackward);
    // Its three commands can do something.
    bool isUsable() const { return isVisible() || !m_list->isEmpty(); }

    QMenu *showMenu(const QPoint &place);

signals:
    void usableChanged();

private:
    void goTo(const ResultList::Result &result);
    void openSelectedPaths();
    bool isOn(const QString &key) const;
    void searchInResults();
    void focusText();

    DocumentTabs *m_tabs;
    FileCommands *m_files;
    QSettings *m_settings;
    std::function<void(const QString &)> m_showProblem;
    ResultList *m_list;
    CRegionalFormats m_regionalFormats;
    bool m_hasOneHitPerRow = true;
    bool m_wraps = false;
    bool m_purges = false;
};

} // namespace chrono_text
