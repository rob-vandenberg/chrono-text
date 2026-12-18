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

#include "search/incremental_bar.h"
#include "search/text_search.h"
#include "chrono/regional_formats/c_regional_formats.h"

#include <QObject>
#include <QPointer>

class QAction;
class QSettings;
class QVBoxLayout;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// incremental_search.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.69: Initial release

namespace chrono_text {

class DocumentTabs;
class MatchBackground;
class MatchCounter;
class TextStyler;

// Search › Incremental Search: every letter typed in the bar searches at once in the current tab.
class IncrementalSearch : public QObject
{
    Q_OBJECT

public:
    // `column` holds the text with its tabs; the bar stands below or above it. Without settings nothing is kept.
    IncrementalSearch(DocumentTabs *tabs, TextStyler *styler, QSettings *settings, QVBoxLayout *column, QAction *next, QAction *previous, QObject *parent);

    // Opens the bar with the selected text. Open already, its field gets the focus; with the focus there, the next match.
    void use();
    void close();
    IncrementalBar *bar() const { return m_bar; }
    void setRegionalFormats(const CRegionalFormats &regionalFormats) { m_regionalFormats = regionalFormats; }

private:
    ScintillaEditBase *area() const;
    text_search::Query query() const;
    // From the start of the present match, so that it grows while it still fits.
    void searchWhatIsTyped();
    void searchNext(bool isBackward);
    void show(const std::optional<text_search::Range> &match, const QString &around);
    void follow();
    void startCounting();
    void showCount(qint64 matches);
    void showMatches();
    void clearResult();
    void place();

    DocumentTabs *m_tabs;
    QSettings *m_settings;
    QVBoxLayout *m_column;
    IncrementalBar *m_bar;
    MatchCounter *m_counter;
    MatchBackground *m_background;
    CRegionalFormats m_regionalFormats;
    QPointer<ScintillaEditBase> m_followed;
    bool m_isAtTop = false;
    QString m_around;         // the message that stands with the count
    qint64 m_upToMatch = -1;  // the number of the match, once it is counted
};

} // namespace chrono_text
