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

#include "highlights/highlight_rules.h"
#include "highlights/view_highlight.h"

#include <QByteArray>
#include <QUrl>

#include <functional>

// --- Version ------------------------------------------------------------
// text_links.h 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

// The addresses in view look like links, and a double click opens one in the program of the desktop.
class TextLinks : public ViewHighlight
{
    Q_OBJECT

public:
    static constexpr int lineIndicator = 8;  // numbers that no theme names
    static constexpr int letterIndicator = 9;

    using Opener = std::function<bool(const QUrl &)>;

    // `showProblem` says why a link was not opened.
    TextLinks(DocumentTabs *tabs, TextStyler *styler, std::function<void(const QString &)> showProblem, QObject *parent);

    void setRules(const HighlightRules &rules);
    // What opens an address, in place of the desktop; for the tests.
    void setOpener(Opener opener) { m_opener = std::move(opener); }

    // What is opened for an address: for a program or a script only its folder.
    static QUrl toOpen(const QString &address);

protected:
    void update() override;
    void leave() override;
    void forget() override { m_isStale = true; }

private:
    void clear();
    void showLook();
    std::vector<text_search::Range> linksInView() const;
    void openAt(text_search::Position place);
    void open(const QString &address) const;

    std::function<void(const QString &)> m_showProblem;
    Opener m_opener;
    HighlightRules m_rules;
    std::vector<QByteArray> m_starts;
    std::vector<text_search::Range> m_shown;
    bool m_isStale = false;  // the text changed since they were shown
    QMetaObject::Connection m_clicks;
    QPointer<ScintillaEditBase> m_connected;
};

} // namespace chrono_text
