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

#include "documents/questions.h"
#include "search/find_settings.h"
#include "search/find_window.h"
#include "search/text_search.h"
#include "shared/localization/c_localization.h"

#include <QObject>
#include <QPointer>

#include <functional>
#include <optional>
#include <utility>
#include <vector>

class QAction;
class QSettings;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// finder.h 0.1.49

// --- Version history ----------------------------------------------------
// v0.1.49: Replacing
// v0.1.45: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class MatchBackground;
class MatchCounter;
class TextStyler;

// Finding in the current tab: the commands Find..., Find Next and Find Previous, and what their window asks. The search
// goes on with the text and options of the last one, also after a restart.
class Finder : public QObject
{
    Q_OBJECT

public:
    // `showResult` shows a result while the window is closed; an empty one takes the last away. `keys` are the commands
    // that work in the window too. Without settings nothing is kept.
    Finder(DocumentTabs *tabs, TextStyler *styler, QSettings *settings, std::function<void(const QString &)> showResult,
           const QList<QAction *> &keys, QWidget *mainWindow);

    void open(FindWindow::Tab tab = FindWindow::Tab::Find);
    // Asks before replacing in every tab; the tests answer themselves.
    void setAsker(Asker asker) { m_asker = std::move(asker); }
    void findNext() { find(false); }
    void findPrevious() { find(true); }

    // The window; null until it is first opened.
    FindWindow *window() const { return m_window; }
    const FindSettings &settings() const { return m_findSettings; }
    void setSettings(const FindSettings &settings);
    // How the numbers it shows are written.
    void setLocalization(const CLocalization &localization) { m_localization = localization; }

private:
    ScintillaEditBase *area() const;
    bool isOpen() const;
    void makeWindow();
    void takeTextFrom(ScintillaEditBase *area);
    void find(bool isBackward);
    // The next match from the selection on, `isAround` when it came from the other side.
    std::optional<text_search::Range> nextMatch(ScintillaEditBase *area, bool isBackward, bool &isAround) const;
    void count();
    // What Count and Replace All work on.
    std::vector<text_search::Range> chosenRanges(ScintillaEditBase *area);
    void replace();
    void replaceAll();
    void replaceInAll();
    // Makes ready for a replace button; false when there is nothing to search for.
    bool startReplacing();
    bool refusesReplacement(const Document *document);
    void showMayReplace();
    QString number(qint64 value) const;
    void showCount(qint64 matches);
    void showResult(ResultLine::Kind kind, const QString &message, const QString &reason = {});
    void clearResult();
    QString reasonNothingFound() const;
    void followSelection();
    void showSelection();
    void showMatches();
    void remember();
    void rememberReplacement();

    DocumentTabs *m_tabs;
    TextStyler *m_styler;
    QSettings *m_settings;
    std::function<void(const QString &)> m_showResult;
    QList<QAction *> m_keys;
    QWidget *m_mainWindow;
    FindWindow *m_window = nullptr;
    MatchCounter *m_counter;
    MatchBackground *m_background;
    SearchOptions m_options;
    FindSettings m_findSettings;
    Asker m_asker = askWithMessageBox;
    CLocalization m_localization;
    enum class Counted { Selection, File, ToEnd, FromStart } m_counted = Counted::File;
    QPointer<ScintillaEditBase> m_followed;
};

} // namespace chrono_text
