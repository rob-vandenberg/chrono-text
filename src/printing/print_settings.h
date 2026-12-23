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

#include <QString>

#include <array>

class QSettings;

// --- Version ------------------------------------------------------------
// print_settings.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.91: Initial release

namespace chrono_text {

// Preferences › Printing.
struct PrintSettings {
    enum class Colors { AsOnScreen, Inverted, BlackOnWhite, NoBackground };
    // The header or the footer: its texts at the left, in the middle and at the right, with variables; all empty: there is none.
    struct Line {
        std::array<QString, 3> texts;
        QString font = QStringLiteral("Noto Sans Mono");
        int size = 9;  // points
        bool isBold = false;
        bool isItalic = false;
        bool isEmpty() const { return texts[0].isEmpty() && texts[1].isEmpty() && texts[2].isEmpty(); }
        bool operator==(const Line &) const = default;
    };
    static constexpr int leastSize = 4;
    static constexpr int mostSize = 72;
    static constexpr int mostMargin = 999;

    bool hasLineNumbers = true;
    bool formFeedStartsPage = false;
    Colors colors = Colors::NoBackground;
    std::array<int, 4> margins{};  // left, top, right and bottom, in mm; 0 is that of the printer
    Line header;
    Line footer;

    bool operator==(const PrintSettings &) const = default;
};

PrintSettings keptPrintSettings(const QSettings *settings);
void keepPrintSettings(QSettings &settings, const PrintSettings &printing);

} // namespace chrono_text
