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

#include <QObject>

#include <cstdint>
#include <optional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_place.h 0.1.47

// --- Version history ----------------------------------------------------
// v0.1.47: Initial release

namespace chrono_text {

// Where the user is in a text: the main selection and the part in view.
struct TextPlace
{
    // The first line in view and how far the text is scrolled sideways, in pixels.
    struct View
    {
        std::int64_t firstLine = 0;
        int xOffset = 0;
    };

    std::int64_t caret = 0;
    std::int64_t anchor = 0;
    std::optional<View> view;     // none: show the caret
    bool isTextChanged = false;   // the text is another one than when the place was taken
};

// The place in `area` now, or the one it will get when it is shown for the first time.
TextPlace textPlace(const ScintillaEditBase *area);

// Puts a place back: the selection at once, without scrolling, and the part in view just before the first painting,
// because only then the area has its real size.
class TextPlaceRestorer : public QObject
{
    Q_OBJECT

public:
    TextPlaceRestorer(ScintillaEditBase *area, const TextPlace &place);

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    friend TextPlace textPlace(const ScintillaEditBase *area);

    // Whether nothing has moved the selection or the view since.
    bool isWaiting() const;
    void showView();

    ScintillaEditBase *m_area;
    TextPlace m_place;
    bool m_isDone = false;
};

} // namespace chrono_text
