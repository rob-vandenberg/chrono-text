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

// --- Version ------------------------------------------------------------
// matching_tags.h 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

// The tag at the caret and its partner light up, in the languages that have tags.
class MatchingTags : public ViewHighlight
{
    Q_OBJECT

public:
    static constexpr int tagIndicator = 27;  // the numbers the themes give these colours
    static constexpr int attributeIndicator = 26;

    using ViewHighlight::ViewHighlight;

    void setRules(const HighlightRules &rules);

protected:
    void update() override;
    void leave() override;
    void forget() override { m_place = -1; }

private:
    void clear();

    HighlightRules m_rules;
    QString m_language;
    text_search::Position m_place = -1;  // the caret for which the tags were looked up; -1: the text changed since
    bool m_isShown = false;
};

} // namespace chrono_text
