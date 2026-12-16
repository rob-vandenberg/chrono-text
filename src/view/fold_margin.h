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

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// fold_margin.h 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Initial release

namespace chrono_text {

struct TextTheme;

// The margin with the signs to fold of one text area, beside the text. It is only there in a language that can fold. Its size follows the zoom and the font.
class FoldMargin : public QObject
{
    Q_OBJECT

public:
    enum Signs { Simple, Arrow, Circle, Box, None };

    // The one of this text area, made at the first use; it lives as long as the text area.
    static FoldMargin *of(ScintillaEditBase *area);
    // After the theme and the language.
    void show(const TextTheme &theme, int signs);

private:
    explicit FoldMargin(ScintillaEditBase *area);
    void fit();

    ScintillaEditBase *m_area;
    bool m_isShown = false;
};

} // namespace chrono_text
