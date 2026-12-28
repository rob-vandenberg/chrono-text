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

#include <ScintillaEditBase.h>
#include <QColor>
#include <QObject>

#include <array>
#include <map>
#include <vector>

// --- Version ------------------------------------------------------------
// compare_look.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

class QImage;

namespace chrono_text {

struct TextTheme;

// How the kinds of lines look in a comparison: the background of the whole line, and a sign in a margin of its own that tells them apart without color.
namespace compare_look {

enum class Mark { Added, Removed, Changed, Moved };
constexpr int marks = 4;

struct Colors {
    std::array<QColor, marks> sign;
    std::array<QColor, marks> background;
    QColor words;  // the background of what differs in a changed line
    QColor space;
    QColor pattern;

    static Colors of(const TextTheme &theme);
    bool operator==(const Colors &) const = default;
};

// The sign in the middle of a picture, over its background.
QImage signPicture(Mark mark, int width, int height, const Colors &colors);

// In a text area that belongs to no comparison the marks can't be seen, though its text can have them.
void hide(ScintillaEditBase *area);
// All marks of a text.
void clear(ScintillaEditBase *area);
void setMark(ScintillaEditBase *area, std::ptrdiff_t line, Mark mark);
void clearMark(ScintillaEditBase *area, std::ptrdiff_t line);
void light(ScintillaEditBase *area, std::ptrdiff_t position, std::ptrdiff_t length);
// The margin of the signs, the last one before the text.
constexpr int margin = 4;

} // namespace compare_look

// Shows the marks in one text area, for as long as it lives. The letters of the text stay readable on every background: a color of the theme that would
// be harder to read there than on the paper, and too hard, becomes darker or lighter in this text area.
class CompareLook : public QObject
{
    Q_OBJECT

public:
    explicit CompareLook(ScintillaEditBase *area);
    ~CompareLook() override;

    // The marks alone; the letters keep the colors of the theme.
    void showMarks(const TextTheme &theme);
    // After the look of the theme was set. `isHighContrast` asks for more contrast.
    void show(const TextTheme &theme, bool isHighContrast);
    const compare_look::Colors &colors() const { return m_colors; }
    // The color the theme gives the letters of a style, also when this text area shows a darker or lighter one.
    static Scintilla::sptr_t lettersOf(const ScintillaEditBase *area, int style);
private:
    void fit();
    void makeReadable(double least);

    ScintillaEditBase *m_area;
    compare_look::Colors m_colors;
    std::map<int, std::array<Scintilla::sptr_t, 2>> m_letters;  // by style: of the theme, and here
};

} // namespace chrono_text
