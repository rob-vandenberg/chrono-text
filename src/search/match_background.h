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

#include "documents/document_tabs.h"
#include "search/text_search.h"

#include <QColor>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>

// --- Version ------------------------------------------------------------
// match_background.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language; borders
// v0.2.101: No color when the theme has it switched off
// v0.2.83: The area of tabs that is not in use
// v0.2.71: The same word elsewhere, matching tags and links
// v0.2.69: The bar of Incremental Search has its own
// v0.1.50: Regular expressions
// v0.1.45: Initial release

namespace chrono_text {

class TextStyler;
struct TextTheme;

// Gives every match in view a background in the current tab, shortly after the text, the place in it or the search
// changed. The match that is selected keeps the colour of a selection.
class MatchBackground : public QObject
{
    Q_OBJECT

public:
    // Two at the same time need an indicator each.
    MatchBackground(DocumentTabs *tabs, TextStyler *styler, QObject *parent = nullptr, int ownIndicator = indicator,
                    const QString &themePart = QStringLiteral("Find matches highlight all"), DocumentTabs::Which which = DocumentTabs::Which::InUse);
    ~MatchBackground() override;

    // What to show; an empty query shows nothing.
    void show(const text_search::Query &query);

    // The theme's own colour for matches; when that is the colour of the background, that of the text, or none beside a frame. No valid one when it is switched off:
    // then nothing shows.
    static QColor colourIn(const TextTheme &theme, const QString &themePart = QStringLiteral("Find matches highlight all"));
    // The same for a part of the theme that colours the letters.
    static QColor textColourIn(const TextTheme &theme, const QString &themePart);

    static constexpr int indicator = 28;  // the number the themes give this colour
    static constexpr int incrementalIndicator = 20;  // one that no theme names

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void follow(ScintillaEditBase *area);
    void update();
    std::vector<text_search::Range> matchesInView() const;
    std::vector<text_search::Range> expressionsInView() const;
    void clear();

    DocumentTabs *m_tabs;
    DocumentTabs::Which m_which;
    TextStyler *m_styler;
    QPointer<ScintillaEditBase> m_area;
    text_search::Query m_query;
    std::vector<text_search::Range> m_shown;
    QTimer m_soon;
    int m_indicator;
    QString m_themePart;
};

} // namespace chrono_text
