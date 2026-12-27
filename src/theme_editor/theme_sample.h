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
#include "theme_editor/sample_marks.h"
#include "theme_editor/sample_pieces.h"

#include <QElapsedTimer>
#include <QRect>
#include <QWidget>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// theme_sample.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: A sample made of the words of a language of the user
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.164: The sample of all languages is as high as the page has room for
// v0.2.100: The margins, indent guides and brackets of the text area in every sample, and everything else in that of All languages
// v0.2.72: The list of search results
// v0.1.68: Tells which parts it shows, and brings one into view
// v0.1.64: A sample can have text of another language around it; the DOS style
// v0.1.60: Initial release

class QScrollArea;
class QWheelEvent;

namespace chrono_text {

class TextArea;
class TextStyler;

// A short text in a language, colored with the theme that is edited. A click, or the caret moved by the arrow keys, chooses the
// part of the theme that gives the place its look; that part gets a frame, and the one under the mouse a thin one. It has the margins of the text area
// and shows everything that a theme colors, also what the user switched off. That of a language shows all its lines; that of all languages is longer,
// and scrolls.
class ThemeSample : public QWidget
{
    Q_OBJECT

public:
    // Whether there is a sample for the language; the empty one is plain text.
    static bool exists(const QString &language);
    ThemeSample(const QString &language, QWidget *parent = nullptr);

    // Of the sample of all languages: what the page around it can still need below it, besides what it shows now.
    void keepRoomFor(const std::function<int()> &more) { m_more = more; }
    // Shows the theme. `styles`: those of the language that can be chosen; any other text is normal text.
    void show(const TextStyler &styler, const std::vector<int> &styles);
    // Gives the part its frame.
    void choose(const ThemePart &part);

    // Scrolls to the first place of the part when it is out of view, the sample and the page around it.
    void bringIntoView(const ThemePart &part);

    ScintillaEditBase *textArea() const;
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
    void showEvent(QShowEvent *event) override;

private:
    class Frames;

    void load();
    QByteArray fileText() const;
    void fitHeight();
    void measurePage();
    int heightOfAll() const;
    QScrollArea *page() const;
    void scrollBy(const QWheelEvent &event);
    void showCaret(int position);
    bool moveCaret(int key);
    void chooseAt(const QPoint &place);
    ThemePart partOfText(int position) const;
    ThemePart partAtCaret(int position) const;
    std::vector<SampleSpot> spots(int caret) const;
    QString hintOf(const ThemePart &part) const;
    int styleAt(int position) const;
    int lineTop(int line) const;
    // The line with the caret: the list of search results has a color of its own for it.
    ThemePart linePart() const;
    bool isOfResults() const;

    QString m_language;
    QByteArray m_text;  // as it was loaded, with its marks
    QByteArray m_resultStyles;
    TextArea *m_area;
    Frames *m_frames;
    SampleMarks m_marks;
    std::unique_ptr<SamplePieces> m_pieces;  // of all languages only
    QElapsedTimer m_wheelTurned;
    std::function<int()> m_more;
    int m_besides = 0;  // the height of the page without the sample
    int m_wheelRest = 0;  // what the wheel turned less than a line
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
