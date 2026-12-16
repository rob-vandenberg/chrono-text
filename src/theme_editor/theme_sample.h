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

#include "theme_editor/edited_theme.h"

#include <QRect>
#include <QWidget>

#include <map>
#include <optional>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// theme_sample.h 0.2.72

// --- Version history ----------------------------------------------------
// v0.2.72: The list of search results
// v0.1.68: Tells which parts it shows, and brings one into view
// v0.1.64: A sample can have text of another language around it; the DOS style
// v0.1.60: Initial release

namespace chrono_text {

// A short text in a language, colored with the theme that is edited. A click, or the caret moved by the arrow keys, chooses the
// part of the theme that gives the place its look; that part gets a frame, and the one under the mouse a thin one.
class ThemeSample : public QWidget
{
    Q_OBJECT

public:
    // Whether there is a sample for the language; the empty one is plain text.
    static bool exists(const QString &language);
    ThemeSample(const QString &language, QWidget *parent = nullptr);

    // Shows the theme. `styles`: those of the language that can be chosen; any other text is normal text.
    void show(const TextTheme &theme, bool hasOwnSelectionColor, const std::vector<int> &styles);
    // Gives the part its frame.
    void choose(const ThemePart &part);

    // Scrolls to the first place of the part when it is out of view.
    void bringIntoView(const ThemePart &part);

    ScintillaEditBase *textArea() const { return m_area; }
    // What the sample shows and the user can choose there, in the order of the first places.
    std::vector<ThemePart> parts() const;
    // The part at a place in the text area. It can be of another language, around the sample: that one can't be chosen here.
    ThemePart partAt(const QPoint &place) const;
    // Where the part is seen in the text area.
    std::vector<QRect> placesOf(const ThemePart &part) const;

signals:
    void chosen(const chrono_text::ThemePart &part);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    class Frames;

    void load();
    void fitHeight();
    void showCaret(int position);
    bool moveCaret(int key);
    void chooseAt(const QPoint &place);
    ThemePart partOfText(int position) const;
    QString hintOf(const ThemePart &part) const;
    int styleAt(int position) const;
    int lineTop(int line) const;
    int leftOfText() const;
    // The line with the caret: the list of search results has a color of its own for it.
    ThemePart linePart() const;
    bool isOfResults() const;

    QString m_language;
    QByteArray m_resultStyles;
    ScintillaEditBase *m_area;
    Frames *m_frames;
    std::vector<int> m_styles;
    std::map<QString, std::vector<int>> m_others;  // those of the languages around it
    ThemePart m_chosen;
    std::optional<ThemePart> m_underMouse;
    int m_selectionStart = 0;
    int m_selectionEnd = 0;
    int m_caret = 0;
    int m_firstCaret = 0;  // before the arrow keys moved it
    int m_movesFrom = 0;  // where the arrow keys start: the caret, or the last click
};

} // namespace chrono_text
