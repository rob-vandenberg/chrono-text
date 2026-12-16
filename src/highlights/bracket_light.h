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

#include "highlights/partner_search.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>

#include <optional>

// --- Version ------------------------------------------------------------
// bracket_light.h 0.2.95

// --- Version history ----------------------------------------------------
// v0.2.95: Initial release

namespace chrono_text {

class Document;

// The bracket at the caret of one text area and its partner light up, with the indent guide between them. It belongs to that text area, and shows
// its own caret also while another area is in use.
class BracketLight : public QObject
{
    Q_OBJECT

public:
    BracketLight(Document *document, ScintillaEditBase *area);

    // Looks again, also when nothing moved.
    void renew();

private:
    void update();
    void goOn(int milliseconds);
    void show();
    void clear();
    std::optional<text_search::Position> bracketAtCaret() const;
    std::ptrdiff_t guideFor(text_search::Position one, text_search::Position other) const;

    QPointer<Document> m_document;
    ScintillaEditBase *m_area;
    std::optional<text_search::Position> m_place;  // of the bracket that is shown or looked up
    QString m_language;
    bool m_hasGuides = false;
    bool m_isKnown = false;  // false: the text changed since
    bool m_isShown = false;
    std::optional<PartnerSearch> m_search;
    QTimer m_turn;
};

} // namespace chrono_text
