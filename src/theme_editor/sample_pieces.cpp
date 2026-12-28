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

#include "theme_editor/sample_pieces.h"

#include "highlights/mark_look.h"
#include "completion/completion_list.h"
#include "completion/known_words.h"
#include "completion/parameter_box.h"
#include "editor_themes/own_parts.h"
#include "editor_themes/part_colors.h"
#include "editor_themes/standard_colors.h"
#include "documents/text_styler.h"
#include "marks/text_marks.h"
#include "search/match_background.h"
#include "view/folding.h"
#include "view/hidden_lines.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QWidget>

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

// --- Version ------------------------------------------------------------
// sample_pieces.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: Every part of the text area can differ per language; borders
// v1.2.160: Files with clear names and places
// v1.2.155: The standard colors
// v0.2.101: Colors that are switched off
// v0.2.100: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

// Indicators that the text area uses for nothing else here.
constexpr int firstIndicator = 8;  // two for each kind of words: what is behind or below them, and their letters
constexpr int firstStyle = STYLE_LASTPREDEFINED + 1;  // of the standard colors, one for each: a text without a language has no styles
constexpr int opaque = 255;
constexpr int rowsOfList = 4;

const QString headLine = QStringLiteral("@head");
const QString foldedLine = QStringLiteral("@folded");
const QString hiddenLine = QStringLiteral("@hidden");
const QString listLine = QStringLiteral("@list");
const QString boxLine = QStringLiteral("@box");
const QString returnLine = QStringLiteral("@return");
const QString multiPart = QStringLiteral("Multi-selected text color");

int ask(const ScintillaEditBase *area, unsigned int message, int first = 0, sptr_t second = 0)
{
    return static_cast<int>(area->send(message, static_cast<uptr_t>(first), second));
}

sptr_t number(const QColor &color)
{
    return color.red() | (color.green() << 8) | (color.blue() << 16);
}

// The kind of a mark, or 0.
int markOf(const QString &part)
{
    if (part == QLatin1String("Find Mark Style"))
        return text_marks::ofFind;
    const QString before = QStringLiteral("Mark Style ");
    return part.startsWith(before) ? part.mid(before.size()).toInt() : 0;
}

// What an element of the text area is colored with; none when it isn't set.
std::optional<QColor> elementOf(const ScintillaEditBase *area, int element)
{
    if (ask(area, SCI_GETELEMENTISSET, element) == 0)
        return std::nullopt;
    const auto color = static_cast<unsigned int>(area->send(SCI_GETELEMENTCOLOUR, static_cast<uptr_t>(element)));
    return QColor(static_cast<int>(color & 0xFF), static_cast<int>((color >> 8) & 0xFF), static_cast<int>((color >> 16) & 0xFF));
}

} // namespace

std::vector<SamplePieces::Piece> SamplePieces::take(QByteArray &text)
{
    const QByteArray open = "\u27EA";
    const QByteArray close = "\u27EB";
    std::vector<Piece> pieces;
    for (qsizetype start = text.indexOf(open); start >= 0; start = text.indexOf(open, start)) {
        const qsizetype middle = text.indexOf('|', start);
        const qsizetype end = text.indexOf(close, middle);
        const QString name = QString::fromUtf8(text.mid(start + open.size(), middle - start - open.size()));
        const QByteArray words = text.mid(middle + 1, end - middle - 1);
        text.replace(start, end + close.size() - start, words);
        pieces.push_back({name, static_cast<int>(start), static_cast<int>(start + words.size())});
        if (name == returnLine)
            text[start] = '\r';  // in place of the line feed
    }
    return pieces;
}

SamplePieces::SamplePieces(ScintillaEditBase *area, std::vector<Piece> pieces)
    : m_area(area)
    , m_pieces(std::move(pieces))
    , m_compare(area, {lineOf(QStringLiteral("@added")), lineOf(QStringLiteral("@removed")), lineOf(QStringLiteral("@different")), lineOf(QStringLiteral("@moved"))})
    , m_listRoom(new QWidget(area->viewport()))
    , m_boxRoom(new QWidget(area->viewport()))
    , m_list(new CompletionList(m_listRoom))
    , m_box(new ParameterBox(m_boxRoom))
{
    for (QWidget *room : {m_listRoom, m_boxRoom}) {
        room->setAttribute(Qt::WA_TransparentForMouseEvents);
        room->setFocusPolicy(Qt::NoFocus);
    }
    m_list->showAll({{.text = QStringLiteral("robin"), .kind = Suggestion::Kind::Word},
                     {.text = QStringLiteral("robinCount"), .kind = Suggestion::Kind::Function},
                     {.text = QStringLiteral("robins"), .kind = Suggestion::Kind::Word},
                     {.text = QStringLiteral("robins.txt"), .kind = Suggestion::Kind::File}},
                    1);
    const KnownWord function{.name = QStringLiteral("count"),
                             .isFunction = true,
                             .forms = {{.result = QStringLiteral("int"), .description = {}, .parameters = {QStringLiteral("bird"), QStringLiteral("garden"), QStringLiteral("day")}}}};
    m_box->showForm(function, KnownWords{}, 0, 1);
    ask(m_area, SCI_SETWRAPMODE, SC_WRAP_WORD);
    ask(m_area, SCI_ANNOTATIONSETVISIBLE, ANNOTATION_STANDARD);
    text_marks::setUp(m_area);
    hide();
    fold();
}

int SamplePieces::lineOf(const QString &name) const
{
    const auto found = std::find_if(m_pieces.begin(), m_pieces.end(), [&name](const Piece &piece) { return piece.name == name; });
    return found == m_pieces.end() ? 0 : sample_place::lineOf(m_area, found->start);
}

SampleMarks::Lines SamplePieces::markedLines() const
{
    return {.bookmark = lineOf(QStringLiteral("@bookmark")),
            .changes = {lineOf(QStringLiteral("@changed")), lineOf(QStringLiteral("@saved")), lineOf(QStringLiteral("@undone")), lineOf(QStringLiteral("@partly undone"))}};
}

void SamplePieces::fold()
{
    // Plain text has no blocks of itself: the lines that stand deeper below a head are its block.
    bool isInBlock = false;
    for (int line = 0; line < sample_place::lines(m_area); ++line) {
        const int start = sample_place::lineStart(m_area, line);
        const bool isHead = std::any_of(m_pieces.begin(), m_pieces.end(), [start](const Piece &piece) { return piece.start == start && (piece.name == headLine || piece.name == foldedLine); });
        isInBlock = isInBlock && ask(m_area, SCI_GETLINEINDENTATION, line) > 0;
        ask(m_area, SCI_SETFOLDLEVEL, line, isHead ? SC_FOLDLEVELBASE | SC_FOLDLEVELHEADERFLAG : isInBlock ? SC_FOLDLEVELBASE + 1 : SC_FOLDLEVELBASE);
        isInBlock = isInBlock || isHead;
    }
    ask(m_area, SCI_FOLDLINE, lineOf(foldedLine), SC_FOLDACTION_CONTRACT);
}

void SamplePieces::hide()
{
    const int line = lineOf(hiddenLine);
    ask(m_area, SCI_SETSELECTION, sample_place::lineStart(m_area, line), sample_place::lineEnd(m_area, line));
    HiddenLines::of(m_area)->hideSelected();
}

void SamplePieces::prepare()
{
    folding::setCanFold(m_area, true);  // a text without a language can't
}

void SamplePieces::showWords(const TextStyler &styler)
{
    const TextTheme &theme = styler.theme();
    struct Look {
        int shape = INDIC_HIDDEN;
        QColor color;
        int strength = text_marks::transparency;
        std::optional<QColor> letters;
        QColor border;
    };
    const auto behind = [&styler](const QString &part) {
        const MarkLook look = MarkLook::of(styler.theme(), part);
        return Look{.shape = look.background.isValid() ? INDIC_FULLBOX : INDIC_HIDDEN, .color = look.background, .letters = std::nullopt, .border = look.border};
    };
    std::map<QString, Look> looks;
    for (const char *part : {"Find matches highlight all", "Smart Highlighting", "Tags match highlighting", "Tags attribute"})
        looks[QLatin1String(part)] = behind(QLatin1String(part));
    looks[own_parts::links] = {.shape = INDIC_PLAIN, .color = own_parts::text(theme, own_parts::links), .letters = own_parts::ownText(theme, own_parts::links), .border = {}};
    const QString underMouse = QStringLiteral("URL hovered");
    if (part_colors::isOff(theme, underMouse, part_colors::Text)) {
        looks[underMouse] = looks[own_parts::links];
    } else {
        const QColor color = MatchBackground::textColourIn(theme, underMouse);
        looks[underMouse] = {.shape = INDIC_PLAIN, .color = color, .letters = color, .border = {}};
    }
    if (const std::optional<QColor> color = elementOf(m_area, SC_ELEMENT_SELECTION_ADDITIONAL_BACK))
        looks[multiPart] = {.shape = INDIC_FULLBOX, .color = *color, .strength = opaque, .letters = elementOf(m_area, SC_ELEMENT_SELECTION_ADDITIONAL_TEXT), .border = {}};
    const auto set = [this](unsigned int message, int indicator, sptr_t value) { m_area->send(message, static_cast<uptr_t>(indicator), value); };
    const auto fill = [this](int indicator, const Piece &piece) {
        ask(m_area, SCI_SETINDICATORCURRENT, indicator);
        ask(m_area, SCI_INDICATORFILLRANGE, piece.start, piece.end - piece.start);
    };
    // The numbers of the marks, from text_marks, are never used for these.
    constexpr int numbersOfMarks = 12;
    int next = firstIndicator;
    for (const auto &[name, look] : looks) {
        if (next == numbersOfMarks)
            next += text_marks::kinds + 2;
        const int shape = next++;
        const int letters = next++;  // or the frame: no words have both
        set(SCI_INDICSETSTYLE, shape, look.shape);
        set(SCI_INDICSETFORE, shape, number(look.color));
        set(SCI_INDICSETALPHA, shape, look.strength);
        set(SCI_INDICSETOUTLINEALPHA, shape, look.strength);
        set(SCI_INDICSETUNDER, shape, look.shape == INDIC_FULLBOX ? 1 : 0);
        set(SCI_INDICSETSTYLE, letters, look.letters ? INDIC_TEXTFORE : INDIC_HIDDEN);
        set(SCI_INDICSETFORE, letters, number(look.letters.value_or(QColor())));
        if (!look.letters)
            mark_look::dressFrame(m_area, letters, look.border);
        for (const Piece &piece : m_pieces) {
            if (piece.name != name)
                continue;
            fill(shape, piece);
            fill(letters, piece);
        }
    }
    text_marks::Palette palette{};
    for (const Piece &piece : m_pieces) {
        if (const int kind = markOf(piece.name); kind != 0) {
            const MarkLook look = MarkLook::of(theme, piece.name);
            palette.at(static_cast<std::size_t>(kind - 1)) = {.color = text_marks::numberOf(look.background), .border = text_marks::numberOf(look.border)};
        }
        if (piece.name == own_parts::inputMethod)
            fill(INDICATOR_IME, piece);
        if (piece.name == own_parts::compareWords)
            compare_look::light(m_area, piece.start, piece.end - piece.start);
    }
    for (const Piece &piece : m_pieces) {
        if (const int kind = markOf(piece.name); kind != 0)
            text_marks::add(m_area, kind, {piece.start, piece.end}, palette);
    }
}

void SamplePieces::showStandardColors(const TextTheme &theme)
{
    for (const Piece &piece : m_pieces) {
        const StandardColor color = standard_colors::named(piece.name);
        const ThemeStyle *style = color == StandardColor::None ? nullptr : theme.global(piece.name);
        if (style == nullptr)
            continue;
        const int own = firstStyle + static_cast<int>(color);
        ask(m_area, SCI_STYLESETFORE, own, number(style->foreground.value_or(theme.normalText())));
        ask(m_area, SCI_STYLESETBACK, own, number(style->background.value_or(theme.normalBackground())));
        ask(m_area, SCI_STARTSTYLING, piece.start);
        ask(m_area, SCI_SETSTYLING, piece.end - piece.start, own);
    }
}

void SamplePieces::show(const TextStyler &styler)
{
    const TextTheme &theme = styler.theme();
    showStandardColors(theme);
    showWords(styler);
    m_compare.show(theme);
    ask(m_area, SCI_SETEDGEMODE, EDGE_LINE);
    m_caretColor = elementOf(m_area, SC_ELEMENT_CARET_ADDITIONAL).value_or(theme.normalText());
    // Where a line starts, and the end of one line: a sign at every space would leave nothing to read.
    ask(m_area, SCI_SETVIEWWS, SCWS_VISIBLEONLYININDENT);
    const QByteArray nothing = "\u200B";
    m_area->send(SCI_SETREPRESENTATION, reinterpret_cast<uptr_t>("\n"), reinterpret_cast<sptr_t>(nothing.constData()));
    m_area->send(SCI_SETREPRESENTATIONAPPEARANCE, reinterpret_cast<uptr_t>("\n"), SC_REPRESENTATION_PLAIN);

    m_list->setColors({.text = own_parts::ownText(theme, own_parts::list),
                       .background = own_parts::ownBackground(theme, own_parts::list),
                       .chosenText = own_parts::ownText(theme, own_parts::chosenInList),
                       .chosenBackground = own_parts::ownBackground(theme, own_parts::chosenInList)});
    m_box->setColors(own_parts::ownText(theme, own_parts::box), own_parts::ownBackground(theme, own_parts::box), own_parts::ownText(theme, own_parts::parameterInBox));
}

int SamplePieces::edgeColumn() const
{
    constexpr int widest = 72;
    constexpr int besideIt = 3;  // the sign of a wrapped line stands at its right
    const int width = m_area->viewport()->width() - sample_place::leftOfText(m_area);
    return std::clamp(static_cast<int>(width / sample_place::columnWidth(m_area)) - besideIt, 1, widest);
}

void SamplePieces::placeWindows()
{
    ask(m_area, SCI_SETEDGECOLUMN, edgeColumn());
    const int height = sample_place::lineHeight(m_area);
    const int left = sample_place::leftOfText(m_area) + ask(m_area, SCI_GETMARGINLEFT);
    const int width = std::max(1, m_area->viewport()->width() - left);
    const auto place = [&](QWidget *room, QWidget *window, const QString &name, int &reserved, const auto &show) {
        constexpr int enough = 1000;
        const int line = lineOf(name);
        const int below = sample_place::top(m_area, sample_place::lineStart(m_area, line)) + ask(m_area, SCI_WRAPCOUNT, line) * height;
        room->setGeometry(left, below, width, enough);
        show(QRect(0, 0, 1, 1));
        const int needed = window->geometry().bottom() + 1;
        room->setGeometry(left, below, width, needed);
        // The text goes on below it.
        if (const int empty = (needed + height / 2 + height - 1) / height; empty != reserved) {
            reserved = empty;
            const QByteArray lines(empty - 1, '\n');
            ask(m_area, SCI_ANNOTATIONSETTEXT, line, reinterpret_cast<sptr_t>(empty == 1 ? " " : lines.constData()));
        }
        room->show();
    };
    place(m_listRoom, m_list, listLine, m_reserved[0], [this](const QRect &line) { m_list->placeAt(line, {}); });
    place(m_boxRoom, m_box, boxLine, m_reserved[1], [this](const QRect &line) { m_box->placeAt(line); });
}

void SamplePieces::addWindows(std::vector<SampleSpot> &spots) const
{
    const auto add = [&spots](const QWidget *room, const QWidget *window, const QRect &inside, const QString &part, int position) {
        if (!room->isHidden())
            spots.push_back({part, inside.translated(window->pos() + room->pos()), position});
    };
    const int list = sample_place::lineEnd(m_area, lineOf(listLine));
    const int box = sample_place::lineEnd(m_area, lineOf(boxLine));
    add(m_listRoom, m_list, m_list->placeOfChosen(), own_parts::chosenInList, list + 1);
    add(m_listRoom, m_list, m_list->rect(), own_parts::list, list);
    add(m_boxRoom, m_box, m_box->placeOfParameter(), own_parts::parameterInBox, box + 1);
    add(m_boxRoom, m_box, m_box->rect(), own_parts::box, box);
}

std::vector<QRect> SamplePieces::carets() const
{
    constexpr int width = 2;
    std::vector<QRect> places;
    for (const Piece &piece : m_pieces) {
        if (piece.name == multiPart)
            places.emplace_back(sample_place::across(m_area, piece.end), sample_place::top(m_area, piece.end), width, sample_place::lineHeight(m_area));
    }
    return places;
}

std::vector<SampleSpot> SamplePieces::spots() const
{
    const int height = sample_place::lineHeight(m_area);
    const QRect all = m_area->viewport()->rect();
    const int left = sample_place::leftOfText(m_area);
    std::vector<SampleSpot> spots;
    addWindows(spots);
    // The line below a folded block lies at the end of its first line.
    for (int line = 0; line < sample_place::lines(m_area); ++line) {
        constexpr int thick = 5;
        const int start = sample_place::lineStart(m_area, line);
        if (ask(m_area, SCI_GETFOLDEXPANDED, line) == 0 && sample_place::isShown(m_area, line))
            spots.push_back({own_parts::foldedLine, QRect(left, sample_place::top(m_area, start) + height - thick + 1, all.width() - left, thick), start + 1});
    }
    constexpr int besideCaret = 3;
    for (const QRect &caret : carets())
        spots.push_back({QStringLiteral("Multi-edit carets color"), caret.adjusted(-besideCaret, 0, besideCaret, 0), ask(m_area, SCI_POSITIONFROMPOINT, caret.left(), caret.center().y())});
    for (const Piece &piece : m_pieces) {
        if (piece.name.startsWith(u'@'))
            continue;
        for (const QRect &place : sample_place::around(m_area, piece.start, piece.end))
            spots.push_back({piece.name, place, piece.start, sample_place::besideWords});
    }
    const std::vector<SampleSpot> compared = m_compare.spots();
    spots.insert(spots.end(), compared.begin(), compared.end());
    const auto column = static_cast<int>(std::ceil(sample_place::columnWidth(m_area)));
    const QString spaces = QStringLiteral("White space symbol");
    for (int line = 0; line < sample_place::lines(m_area); ++line) {
        if (!sample_place::isShown(m_area, line))
            continue;
        const int start = sample_place::lineStart(m_area, line);
        const int end = sample_place::lineEnd(m_area, line);
        const int top = sample_place::top(m_area, start);
        if (const int words = ask(m_area, SCI_GETLINEINDENTPOSITION, line); words > start)
            spots.push_back({spaces, QRect(sample_place::across(m_area, start), top, sample_place::across(m_area, words) - sample_place::across(m_area, start), height), start});
        if (ask(m_area, SCI_GETCHARAT, end) == '\r') {
            constexpr int around = 4;
            const int sign = ask(m_area, SCI_TEXTWIDTH, STYLE_CONTROLCHAR, reinterpret_cast<sptr_t>("CR"));
            spots.push_back({QStringLiteral("EOL custom color"), QRect(sample_place::across(m_area, end), sample_place::top(m_area, end), sign + around, height), end});
        }
        // The sign stands at the end of every part of the line but the last.
        for (int part = 0; part + 1 < ask(m_area, SCI_WRAPCOUNT, line); ++part)
            spots.push_back({spaces, QRect(all.width() - column, top + part * height, column, height), start + 1});
    }
    constexpr int besideEdge = 2;
    const int edge = sample_place::across(m_area, 0) + static_cast<int>(edgeColumn() * sample_place::columnWidth(m_area));
    if (edge < all.width())
        spots.push_back({QStringLiteral("Edge colour"), QRect(edge - besideEdge, 0, 2 * besideEdge + 1, all.height()), sample_place::lineStart(m_area, lineOf(QStringLiteral("@edge")))});
    return spots;
}

} // namespace chrono_text
