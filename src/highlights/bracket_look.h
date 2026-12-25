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

#include "search/text_search.h"

#include <QColor>
#include <QObject>

#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// bracket_look.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v0.2.101: Initial release

namespace chrono_text {

struct TextTheme;

// What the lit brackets of one text area look like. A color of theirs that the theme has switched off is that of the text at the bracket: the
// text area itself would draw the background of normal text there, also on the line with the caret.
class BracketLook : public QObject
{
    Q_OBJECT

public:
    static BracketLook *of(ScintillaEditBase *area);

    // For an area that shows the same text as another: each then marks only its own brackets.
    void differFrom(const BracketLook &other) { m_indicator = other.m_indicator == first ? second : first; }

    void show(const TextTheme &theme);
    void lightPair(text_search::Position one, text_search::Position other);
    void lightAlone(text_search::Position place);
    // A lonely bracket that got its look from the text area's styles, over the style `below`.
    void addAlone(text_search::Position place, int below);
    void clear();

private:
    explicit BracketLook(ScintillaEditBase *area);

    struct Lit {
        int look;  // the style of a lit bracket
        text_search::Position place;
        int below;  // the style of the text there
    };
    struct Off {
        bool text = false;
        bool background = false;
    };
    const Off &offOf(int look) const;
    void light(int look, text_search::Position place);
    void dress();
    void fill();
    void fillFrames();
    bool isOnDrawnLine(text_search::Position place) const;

    // Numbers that no theme names, lower than those of the marks, which stay above them.
    static constexpr int first = 6;
    static constexpr int second = 7;
    static constexpr int firstFrame = 4;
    static constexpr int secondFrame = 5;

    ScintillaEditBase *m_area;
    int m_indicator = first;
    int frame() const { return m_indicator == first ? firstFrame : secondFrame; }

    Off m_pair;
    Off m_alone;
    QColor m_border;  // of the frame of a pair; not valid: none
    std::vector<Lit> m_lit;
    std::vector<text_search::Position> m_filled;
    std::vector<text_search::Position> m_framed;
    bool m_isKnown = false;  // false: the text changed since, and the marks moved along
};

} // namespace chrono_text
