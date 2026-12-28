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

#include "theme_editor/theme_sample.h"

#include "search_results/found_text.h"
#include "search_results/result_look.h"
#include "documents/lexer_setup.h"
#include "documents/languages.h"
#include "editor_themes/standard_colors.h"
#include "settings/application_color.h"
#include "documents/text_area.h"
#include "documents/text_look.h"
#include "documents/text_styler.h"
#include "view/fold_margin.h"
#include "theme_editor/style_names.h"
#include "theme_editor/user_language_sample.h"
#include "user_languages/language_key.h"
#include "user_languages/user_languages.h"
#include "chrono/look/window_colours.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QApplication>
#include <QFile>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QToolTip>
#include <QWheelEvent>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <limits>

// --- Version ------------------------------------------------------------
// theme_sample.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.197: A sample made of the words of a language of the user
// v1.3.186: Every part of the text area can differ per language; borders
// v1.2.165: The sample of all languages keeps its height with one value for all styles too
// v1.2.164: The sample of all languages is as high as the page has room for
// v1.2.161: No color of the interface in the code: from src/ui-themes and the base colours
// v1.2.160: Files with clear names and places
// v1.2.155: The standard colors stand below normal text in the list of parts; the box of the parameters fits below the sample of all languages
// v1.1.153: The frame of the focus in the focus colour
// v0.2.100: The margins, indent guides and brackets of the text area in every sample, and everything else in that of All languages
// v0.2.80: Without the signs to fold
// v0.2.72: The list of search results
// v0.2.70: Bookmarks and changed lines
// v0.2.69: What every sample has comes after the parts of the language
// v0.1.68: Tells which parts it shows, and brings one into view
// v0.1.64: A sample can have text of another language around it; the DOS style
// v0.1.60: Initial release

namespace chrono_text {

namespace {

constexpr int besideCaret = 4;  // pixels that count as the caret
constexpr int chosenFrame = 2;
const QString lineName = QStringLiteral("Current line background colour");
const QString selectedName = QStringLiteral("Selected text colour");
const QString caretName = QStringLiteral("Caret colour");
const QString numbersName = QStringLiteral("Line number margin");

QString fileOf(const QString &language)
{
    return QStringLiteral(":/data/samples/%1.txt").arg(language.isEmpty() ? languages::normal : language);
}

ThemePart global(const QString &name)
{
    return {{}, 0, name};
}

// Takes a mark out of the text and gives its place; the places of other marks, taken out before, that stand after it move along.
int takeMark(QByteArray &text, const QByteArray &mark, const std::vector<int *> &others = {})
{
    const auto place = static_cast<int>(text.indexOf(mark));
    text.remove(place, mark.size());
    for (int *other : others) {
        if (*other > place)
            *other -= static_cast<int>(mark.size());
    }
    return place;
}

// The HTML around a script, for example.
bool isOfOther(const ThemePart &part, const QString &language)
{
    return !part.language.isEmpty() && part.language != language;
}

bool isSpace(int character)
{
    return character == ' ' || character == '\t' || character == '\n' || character == 0;
}

// A global style of one language has the places of that of all languages.
ThemePart inSample(const ThemePart &part)
{
    return part.isGlobal() ? part.in({}) : part;
}

} // namespace

// The frames, over the text.
class ThemeSample::Frames : public QWidget
{
public:
    explicit Frames(ThemeSample *sample)
        : QWidget(sample->m_area->viewport())
        , m_sample(sample)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

    void showAgain()
    {
        setGeometry(parentWidget()->rect());
        raise();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        // A color that differs from the background of every theme.
        const auto back = static_cast<int>(m_sample->m_area->send(SCI_STYLEGETBACK, STYLE_DEFAULT));
        const QColor shown(back & 0xFF, (back >> 8) & 0xFF, (back >> 16) & 0xFF);
        constexpr int middle = 140;
        const QColor color = qGray(shown.rgb()) > middle ? applicationColor("sample_frame_on_light") : applicationColor("sample_frame_on_dark");
        if (m_sample->m_pieces != nullptr) {
            m_sample->m_pieces->paint(painter);
            for (const QRect &caret : m_sample->m_pieces->carets())
                painter.fillRect(caret, m_sample->m_pieces->caretColor());
        }
        const auto draw = [&](const ThemePart &part, int width) {
            painter.setPen(QPen(color, width, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
            for (const QRect &place : m_sample->placesOf(part)) {
                const int inside = width / 2;
                painter.drawRect(place.adjusted(inside, inside, -(width + 1) / 2, -(width + 1) / 2));
            }
        };
        if (m_sample->m_underMouse && *m_sample->m_underMouse != m_sample->m_chosen && !isOfOther(*m_sample->m_underMouse, m_sample->m_language))
            draw(*m_sample->m_underMouse, 1);
        draw(m_sample->m_chosen, chosenFrame);
        if (m_sample->m_area->hasFocus()) {
            painter.setPen(coloursOf(this).colour(ColourRole::FocusRing));
            painter.drawRect(rect().adjusted(0, 0, -1, -1));
        }
    }

private:
    ThemeSample *m_sample;
};

bool ThemeSample::exists(const QString &language)
{
    return user_language_key::isOne(language) || QFile::exists(fileOf(language));
}

ThemeSample::ThemeSample(const QString &language, QWidget *parent)
    : QWidget(parent)
    , m_language(language)
    , m_area(new TextArea(this))
    , m_frames(new Frames(this))
    , m_marks(m_area)
    , m_chosen(normalText())
{
    auto *inside = new QVBoxLayout(this);
    inside->setContentsMargins(0, 0, 0, 0);
    inside->addWidget(m_area);
    load();
    m_area->installEventFilter(this);
    m_area->viewport()->installEventFilter(this);
    m_area->viewport()->setMouseTracking(true);
    m_area->viewport()->setCursor(Qt::PointingHandCursor);
    connect(m_area->horizontalScrollBar(), &QScrollBar::valueChanged, m_frames, [this] { m_frames->update(); });
    if (m_pieces != nullptr) {
        // It must be plain that there is more.
        m_area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        connect(m_area, &ScintillaEditBase::verticalScrolled, m_frames, [this] {
            m_pieces->placeWindows();
            m_frames->showAgain();
        });
    }
}

QByteArray ThemeSample::fileText() const
{
    if (user_language_key::isOne(m_language)) {
        const UserLanguage *language = UserLanguages::instance().find(m_language);
        return user_language_sample::textOf(language == nullptr ? UserLanguage() : *language);
    }
    QFile file(fileOf(m_language));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

void ThemeSample::load()
{
    m_text = fileText();
    QByteArray text = m_text;
    while (text.endsWith('\n'))
        text.chop(1);
    // The marks in the file: around the selected words, and at the caret.
    std::vector<SamplePieces::Piece> pieces = SamplePieces::take(text);
    std::vector<int *> places;
    for (SamplePieces::Piece &piece : pieces) {
        places.push_back(&piece.start);
        places.push_back(&piece.end);
    }
    m_selectionStart = takeMark(text, "\u27E6", places);
    places.push_back(&m_selectionStart);
    m_selectionEnd = takeMark(text, "\u27E7", places);
    places.push_back(&m_selectionEnd);
    m_caret = takeMark(text, "\u2038", places);
    if (isOfResults()) {
        // The marks around its matches, of two bytes each, go too.
        for (int *place : {&m_selectionStart, &m_selectionEnd, &m_caret}) {
            const QByteArray before = text.left(*place);
            *place -= 2 * static_cast<int>(before.count("\u00AB") + before.count("\u00BB"));
        }
        text = result_look::takeMatches(text, m_resultStyles);
    }
    m_firstCaret = m_caret;
    m_movesFrom = m_caret;
    constexpr int tabWidth = 4;
    m_area->send(SCI_SETCODEPAGE, SC_CP_UTF8);
    m_area->send(SCI_SETREADONLY, 0);
    m_area->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text.constData()));
    m_area->send(SCI_SETREADONLY, 1);
    m_area->send(SCI_SETTABWIDTH, tabWidth);
    m_area->send(SCI_SETVSCROLLBAR, m_language.isEmpty() ? 1 : 0);
    m_area->send(SCI_SETSCROLLWIDTH, 1);
    m_area->send(SCI_SETSCROLLWIDTHTRACKING, 1);
    m_area->send(SCI_USEPOPUP, SC_POPUP_NEVER);
    m_area->send(SCI_SETCARETLINEVISIBLEALWAYS, 1);
    m_area->send(SCI_SETMULTIPLESELECTION, 1);
    m_area->send(SCI_SETADDITIONALCARETSVISIBLE, 0);
    m_area->send(SCI_SETFOCUS, 1);  // the caret shows, whether the user is in the text or not
    m_marks.fitGuides();
    if (m_language.isEmpty()) {
        m_pieces = std::make_unique<SamplePieces>(m_area, std::move(pieces));
        m_marks.setLines(m_pieces->markedLines());
    }
}

void ThemeSample::show(const TextStyler &styler, const std::vector<int> &styles)
{
    // The words of a language of the user can be others by now.
    if (user_language_key::isOne(m_language) && m_text != fileText())
        load();
    const TextTheme &theme = styler.theme(m_language);
    m_styles = styles;
    m_others.clear();
    for (const QString &other : styledWith(m_language)) {
        const LexerTheme *lexer = other == m_language ? nullptr : theme.lexer(other);
        if (lexer == nullptr)
            continue;
        for (const ThemeStyle &style : lexer->styles)
            m_others[other].push_back(style.id);
    }
    m_marks.clear();
    applyTextTheme(m_area, theme, m_language.isEmpty() ? languages::normal : m_language);
    if (m_pieces != nullptr)
        m_pieces->prepare();
    // Everything that has a look is there, also what the user switched off in Settings.
    TextLook look;
    look.hasOwnSelectionColor = styler.look().hasOwnSelectionColor;
    look.caret.blinks = false;
    look.caret.shape = CaretLook::Medium;
    look.caret.frameWidth = styler.look().caret.frameWidth;
    look.margins.showsLineNumbers = !isOfResults();  // those stand in its text
    // The list of search results has no such margins.
    look.margins.showsBookmarks = !isOfResults();
    look.margins.showsChangesInMargin = !isOfResults();
    look.margins.foldSigns = styler.look().margins.foldSigns;
    if (isOfResults())
        look.margins.foldSigns = FoldMargin::None;
    else if (look.margins.foldSigns == FoldMargin::None)
        look.margins.foldSigns = FoldMargin::Box;
    look.margins.leftSpace = 2 * sample_place::besideWords;  // for the frame of a word at the start of a line
    look.symbols.hasIndentGuides = !isOfResults();
    if (m_pieces != nullptr) {
        look.margins.edgeColumns = QString::number(m_pieces->edgeColumn());
        look.margins.colorsBeyondEdge = true;  // one edge, which its pieces make a line
        look.symbols.hasLineEndings = true;
        look.symbols.hasNonPrinting = true;
        look.symbols.hasWrapSigns = true;
        look.symbolsLook = styler.look().symbolsLook;
        look.symbolsLook.hasLineEndingColor = true;
        look.symbolsLook.hasOwnColor = true;
    }
    applyTextLook(m_area, theme, look);
    showEscapeSequences(m_area, true);
    if (isOfResults()) {
        m_area->setLineFrame(std::nullopt, 1);  // the list has none
        result_look::showCurrentLine(m_area, theme);
        m_area->send(SCI_STARTSTYLING, 0);
        m_area->send(SCI_SETSTYLINGEX, static_cast<Scintilla::uptr_t>(m_resultStyles.size()), reinterpret_cast<Scintilla::sptr_t>(m_resultStyles.constData()));
    }
    if (m_pieces != nullptr)
        m_pieces->show(styler);
    // The selected words are an extra selection, so that the caret can stand elsewhere.
    for (const auto &[from, to] : {std::pair(SC_ELEMENT_SELECTION_BACK, SC_ELEMENT_SELECTION_ADDITIONAL_BACK),
                                   std::pair(SC_ELEMENT_SELECTION_TEXT, SC_ELEMENT_SELECTION_ADDITIONAL_TEXT)}) {
        if (m_area->send(SCI_GETELEMENTISSET, static_cast<Scintilla::uptr_t>(from)) != 0)
            m_area->send(SCI_SETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(to), m_area->send(SCI_GETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(from)));
        else
            m_area->send(SCI_RESETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(to));
    }
    if (!isOfResults()) {
        m_area->send(SCI_COLOURISE, 0, -1);
        m_marks.show({m_selectionStart, m_selectionEnd}, look.margins.foldSigns >= FoldMargin::Circle);
    }
    showCaret(m_caret);
    fitHeight();
}

void ThemeSample::showCaret(int position)
{
    m_caret = position;
    m_area->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(m_selectionEnd), m_selectionStart);
    m_area->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(m_caret), m_caret);
    m_frames->showAgain();
}

ScintillaEditBase *ThemeSample::textArea() const
{
    return m_area;
}

QScrollArea *ThemeSample::page() const
{
    for (QWidget *each = parentWidget(); each != nullptr; each = each->parentWidget()) {
        if (auto *found = qobject_cast<QScrollArea *>(each))
            return found;
    }
    return nullptr;
}

// As high as the page has room for, so that the page needs no scroll bar, and half a line at its lower edge shows that there is more.
int ThemeSample::heightOfAll() const
{
    constexpr int fewest = 6;  // lines
    const int line = sample_place::lineHeight(m_area);
    const auto last = static_cast<Scintilla::uptr_t>(sample_place::lines(m_area) - 1);
    // With the room for the box below the last one.
    const auto all = static_cast<int>(m_area->send(SCI_VISIBLEFROMDOCLINE, last) + m_area->send(SCI_WRAPCOUNT, last) + m_area->send(SCI_ANNOTATIONGETLINES, last));
    const QScrollArea *around = page();
    const int frame = 2 * m_area->frameWidth();
    const int room = around == nullptr ? 0 : around->viewport()->height() - m_besides;
    const int lines = std::min(all, std::max(fewest, (room - line / 2 - frame) / line));
    return lines * line + line / 2 + frame;
}

// The height of everything on the page but the sample.
void ThemeSample::measurePage()
{
    const QScrollArea *around = page();
    if (around == nullptr)
        return;
    const QWidget *all = around->widget();
    // Rows that were just shown or hidden count only once the layouts around them know it, from the innermost to the page.
    const QList<QWidget *> inside = all->findChildren<QWidget *>();
    std::for_each(inside.rbegin(), inside.rend(), [](const QWidget *each) {
        if (each->layout() != nullptr)
            each->layout()->activate();
    });
    const int needed = std::max(all->minimumSizeHint().height(), all->heightForWidth(around->viewport()->width()));
    m_besides = std::max(0, needed - minimumHeight()) + (m_more ? m_more() : 0);
}

void ThemeSample::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_pieces == nullptr)
        return;
    // A higher window gives it more lines.
    if (const QScrollArea *around = page()) {
        around->viewport()->installEventFilter(this);
        around->widget()->installEventFilter(this);
    }
    measurePage();
    fitHeight();
}

void ThemeSample::fitHeight()
{
    if (m_pieces != nullptr) {
        // Wrapped, so that its height is known.
        m_area->send(SCI_ENSUREVISIBLE, static_cast<Scintilla::uptr_t>(sample_place::lines(m_area) - 1));
        m_pieces->placeWindows();
        if (const int height = heightOfAll(); height != minimumHeight() || height != maximumHeight())
            setFixedHeight(height);
        m_frames->showAgain();
        return;
    }
    // All lines, and some empty room below them; the page scrolls, not the sample.
    const int line = static_cast<int>(m_area->send(SCI_TEXTHEIGHT, 0));
    int widest = 0;
    const auto lines = static_cast<int>(m_area->send(SCI_GETLINECOUNT));
    for (int each = 0; each < lines; ++each) {
        const auto end = m_area->send(SCI_GETLINEENDPOSITION, static_cast<Scintilla::uptr_t>(each));
        widest = std::max(widest, static_cast<int>(m_area->send(SCI_POINTXFROMPOSITION, 0, end) + m_area->send(SCI_GETXOFFSET)));
    }
    const int frame = 2 * m_area->frameWidth();
    const int bar = widest > width() - frame ? m_area->horizontalScrollBar()->sizeHint().height() : 0;
    const int height = lines * line + line / 2 + frame + bar;
    if (height != m_area->height() || height != minimumHeight())
        setFixedHeight(height);
    m_frames->showAgain();
}

void ThemeSample::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    fitHeight();
}

void ThemeSample::choose(const ThemePart &chosenPart)
{
    const ThemePart part = inSample(chosenPart);
    m_chosen = part;
    m_frames->showAgain();
}

int ThemeSample::styleAt(int position) const
{
    // Text without a lexer has one style of its own in the theme.
    if (m_language == QLatin1String("nfo"))
        return STYLE_DEFAULT;
    if (const std::optional<int> below = m_marks.styleAt(position))
        return *below;
    return static_cast<int>(m_area->send(SCI_GETSTYLEINDEXAT, static_cast<Scintilla::uptr_t>(position)));
}

int ThemeSample::lineTop(int line) const
{
    return static_cast<int>(m_area->send(SCI_POINTYFROMPOSITION, 0, m_area->send(SCI_POSITIONFROMLINE, static_cast<Scintilla::uptr_t>(line))));
}

bool ThemeSample::isOfResults() const
{
    return m_language == result_look::language;
}

ThemePart ThemeSample::linePart() const
{
    return isOfResults() ? ThemePart{m_language, result_style::currentLine, {}} : global(lineName);
}

std::vector<SampleSpot> ThemeSample::spots(int caret) const
{
    if (isOfResults())
        return {};
    std::vector<SampleSpot> all = m_marks.spots(caret);
    if (m_pieces != nullptr) {
        // The windows lie over the text, and the text over its guides and spaces.
        const std::vector<SampleSpot> pieces = m_pieces->spots();
        all.insert(all.end(), pieces.begin(), pieces.end());
    }
    return all;
}

ThemePart ThemeSample::partAtCaret(int position) const
{
    for (const SampleSpot &spot : spots(position)) {
        if (spot.beside > 0 && spot.place.adjusted(spot.beside, 0, -spot.beside, 0).contains(sample_place::across(m_area, position), sample_place::top(m_area, position)))
            return global(spot.part);
    }
    return partOfText(position);
}

// The style of the text there. Spaces between words are empty room, so they are normal text; those inside a comment are not.
ThemePart ThemeSample::partOfText(int position) const
{
    const int style = styleAt(position);
    const auto length = static_cast<int>(m_area->send(SCI_GETLENGTH));
    const auto character = [this](int at) { return static_cast<int>(m_area->send(SCI_GETCHARAT, static_cast<Scintilla::uptr_t>(at))); };
    if (position >= length)
        return normalText();
    QString language = m_language;
    if (std::find(m_styles.begin(), m_styles.end(), style) == m_styles.end()) {
        const auto owner = std::find_if(m_others.begin(), m_others.end(), [style](const auto &other) { return std::find(other.second.begin(), other.second.end(), style) != other.second.end(); });
        if (owner == m_others.end())
            return normalText();
        language = owner->first;
    }
    int first = position;
    int last = position;
    while (first > 0 && styleAt(first - 1) == style)
        --first;
    while (last + 1 < length && styleAt(last + 1) == style)
        ++last;
    for (int at = first; at <= last; ++at) {
        if (!isSpace(character(at)))
            return {language, style, {}};
    }
    return normalText();
}

ThemePart ThemeSample::partAt(const QPoint &place) const
{
    const auto position = static_cast<int>(m_area->send(SCI_CHARPOSITIONFROMPOINTCLOSE, static_cast<Scintilla::uptr_t>(place.x()), place.y()));
    const auto caretLine = static_cast<int>(m_area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(m_caret)));
    const int top = lineTop(caretLine);
    const bool isInCaretLine = place.y() >= top && place.y() < top + static_cast<int>(m_area->send(SCI_TEXTHEIGHT, 0));
    const auto caret = static_cast<int>(m_area->send(SCI_POINTXFROMPOSITION, 0, m_caret));
    if (isInCaretLine && std::abs(place.x() - caret) <= besideCaret)
        return global(caretName);
    for (const SampleSpot &spot : spots(m_caret)) {
        if (spot.place.adjusted(spot.beside, 0, -spot.beside, 0).contains(place))
            return global(spot.part);
    }
    if (place.x() < sample_place::leftOfText(m_area) - static_cast<int>(m_area->send(SCI_GETMARGINWIDTHN, compare_look::margin)))
        return global(numbersName);
    if (place.x() < sample_place::leftOfText(m_area))
        return normalText();  // the margin of the signs of a comparison
    if (position >= m_selectionStart && position < m_selectionEnd)
        return global(selectedName);
    const ThemePart text = position < 0 ? normalText() : partOfText(position);
    return isInCaretLine && text == normalText() ? linePart() : text;
}

std::vector<QRect> ThemeSample::placesOf(const ThemePart &chosenPart) const
{
    const ThemePart part = inSample(chosenPart);
    const auto height = static_cast<int>(m_area->send(SCI_TEXTHEIGHT, 0));
    const QRect all = m_area->viewport()->rect();
    const int left = sample_place::leftOfText(m_area);
    const auto across = [this](int position) { return static_cast<int>(m_area->send(SCI_POINTXFROMPOSITION, 0, position)); };
    const auto lineOf = [this](int position) { return static_cast<int>(m_area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(position))); };
    if (part.language.isEmpty()) {
        if (part.name == numbersName)
            return {QRect(0, 0, static_cast<int>(m_area->send(SCI_GETMARGINWIDTHN, 0)), all.height())};
        if (part == linePart())
            return {QRect(left, lineTop(lineOf(m_caret)), all.width() - left, height)};
        if (part.name == caretName)
            return {QRect(across(m_caret) - besideCaret, lineTop(lineOf(m_caret)), 2 * besideCaret + CaretLook::Medium, height)};
        if (part.name == selectedName)
            return {QRect(across(m_selectionStart) - sample_place::besideWords, lineTop(lineOf(m_selectionStart)), across(m_selectionEnd) - across(m_selectionStart) + 2 * sample_place::besideWords, height)};
        if (part == normalText())
            return {QRect(left, 0, all.width() - left, all.height())};
        std::vector<QRect> places;
        for (const SampleSpot &spot : spots(m_caret)) {
            if (spot.part == part.name)
                places.push_back(spot.place);
        }
        return places;
    }
    if (part == linePart())
        return {QRect(left, lineTop(lineOf(m_caret)), all.width() - left, height)};
    std::vector<QRect> places;
    const auto lines = static_cast<int>(m_area->send(SCI_GETLINECOUNT));
    for (int line = 0; line < lines; ++line) {
        const auto end = static_cast<int>(m_area->send(SCI_GETLINEENDPOSITION, static_cast<Scintilla::uptr_t>(line)));
        auto first = static_cast<int>(m_area->send(SCI_POSITIONFROMLINE, static_cast<Scintilla::uptr_t>(line)));
        while (first < end) {
            int last = first;
            while (last < end && styleAt(last) == styleAt(first))
                ++last;
            // The words alone, without the spaces around them.
            int from = first;
            int to = last;
            const auto isSpaceAt = [this](int at) { return isSpace(static_cast<int>(m_area->send(SCI_GETCHARAT, static_cast<Scintilla::uptr_t>(at)))); };
            while (from < to && isSpaceAt(from))
                ++from;
            while (to > from && isSpaceAt(to - 1))
                --to;
            if (styleAt(first) == part.style && from < to)
                places.emplace_back(across(from) - sample_place::besideWords, lineTop(line), across(to) - across(from) + 2 * sample_place::besideWords, height);
            first = last;
        }
    }
    return places;
}

std::vector<ThemePart> ThemeSample::parts() const
{
    // With their places; the line numbers stand before the first text, and what lies over the text comes after the text itself.
    std::vector<std::pair<int, ThemePart>> found;
    const auto length = static_cast<int>(m_area->send(SCI_GETLENGTH));
    const auto add = [&found](int position, const ThemePart &part) {
        if (std::none_of(found.begin(), found.end(), [&part](const auto &one) { return one.second == part; }))
            found.emplace_back(position, part);
    };
    for (int position = 0; position < length; ++position) {
        if (position > 0 && styleAt(position) == styleAt(position - 1))
            continue;
        if (const ThemePart part = partOfText(position); !isOfOther(part, m_language))
            add(position, part);
    }
    add(length, normalText());  // the empty room beside the text
    if (!isOfResults())
        add(std::numeric_limits<int>::min(), global(numbersName));
    for (const SampleSpot &spot : spots(m_firstCaret))
        add(spot.position, global(spot.part));
    const auto line = m_area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(m_firstCaret));
    add(static_cast<int>(m_area->send(SCI_POSITIONFROMLINE, static_cast<Scintilla::uptr_t>(line))), linePart());
    add(m_selectionStart, global(selectedName));
    add(m_firstCaret, global(caretName));
    // What every sample has stands behind the parts of the language.
    const auto isOfEverySample = [this](const ThemePart &part) { return part == linePart() || (part.language.isEmpty() && part != normalText() && standard_colors::named(part.name) == StandardColor::None); };
    std::stable_sort(found.begin(), found.end(), [&](const auto &one, const auto &other) {
        return std::pair(isOfEverySample(one.second), one.first) < std::pair(isOfEverySample(other.second), other.first);
    });
    std::vector<ThemePart> parts;
    for (const auto &[position, part] : found)
        parts.push_back(part);
    return parts;
}

void ThemeSample::bringIntoView(const ThemePart &chosenPart)
{
    const ThemePart part = inSample(chosenPart);
    const std::vector<QRect> places = placesOf(part);
    // Those as high as the sample are everywhere.
    if (places.empty() || places.front().height() >= m_area->viewport()->height())
        return;
    QRect place = places.front();
    if (m_pieces != nullptr) {
        // Half a line at the edges is no place to see something.
        const int line = sample_place::lineHeight(m_area);
        const int above = -place.top();
        const int below = place.bottom() + 1 - (m_area->viewport()->height() - line / 2);
        const int lines = above > 0 ? -((above + line - 1) / line) : below > 0 ? std::min((below + line - 1) / line, place.top() / line) : 0;
        if (lines != 0) {
            m_area->verticalScrollBar()->setValue(m_area->verticalScrollBar()->value() + lines);
            place = placesOf(part).front();
        }
    } else if (part != linePart()) {
        // Where it is in the text when nothing is scrolled; the margins stay where they are.
        QScrollBar *bar = m_area->horizontalScrollBar();
        const int scrolled = bar->value();
        bar->setValue(0);
        place = placesOf(part).front();
        const int start = place.left() - sample_place::leftOfText(m_area);
        const int end = place.right() + 1 - m_area->viewport()->width();
        const bool isInMargin = start < -sample_place::besideWords;
        bar->setValue(isInMargin ? scrolled : std::min(std::max(scrolled, end), std::max(0, start)));  // its start is what matters
        place = placesOf(part).front();
    }
    if (QScrollArea *around = page()) {
        const QPoint middle = m_area->viewport()->mapTo(around->widget(), place.center());
        around->ensureVisible(middle.x(), middle.y(), 0, place.height());
    }
}

void ThemeSample::chooseAt(const QPoint &place)
{
    const auto position = static_cast<int>(m_area->send(SCI_POSITIONFROMPOINT, static_cast<Scintilla::uptr_t>(place.x()), place.y()));
    m_movesFrom = position;
    const ThemePart part = partAt(place);
    if (!isOfOther(part, m_language))
        emit chosen(part);
}

QString ThemeSample::hintOf(const ThemePart &part) const
{
    if (part.language.isEmpty())
        return style_names::ofGlobal(part.name);
    if (isOfOther(part, m_language))
        return tr("This belongs to %1").arg(languages::shownName(part.language));
    return style_names::ofLanguage(part.language, part.style);
}

bool ThemeSample::moveCaret(int key)
{
    const auto from = static_cast<Scintilla::uptr_t>(m_movesFrom);
    const auto line = static_cast<int>(m_area->send(SCI_LINEFROMPOSITION, from));
    const auto lines = static_cast<int>(m_area->send(SCI_GETLINECOUNT));
    const auto ofLine = [this](int each) { return static_cast<Scintilla::uptr_t>(each); };
    int to = m_movesFrom;
    switch (key) {
    case Qt::Key_Left:
        to = static_cast<int>(m_area->send(SCI_POSITIONBEFORE, from));
        break;
    case Qt::Key_Right:
        to = static_cast<int>(m_area->send(SCI_POSITIONAFTER, from));
        break;
    case Qt::Key_Home:
        to = static_cast<int>(m_area->send(SCI_POSITIONFROMLINE, ofLine(line)));
        break;
    case Qt::Key_End:
        to = static_cast<int>(m_area->send(SCI_GETLINEENDPOSITION, ofLine(line)));
        break;
    case Qt::Key_Up:
    case Qt::Key_Down: {
        int other = std::clamp(line + (key == Qt::Key_Up ? -1 : 1), 0, lines - 1);
        while (!sample_place::isShown(m_area, other))
            other += key == Qt::Key_Up ? -1 : 1;  // the first and the last line always show
        to = static_cast<int>(m_area->send(SCI_FINDCOLUMN, ofLine(other), m_area->send(SCI_GETCOLUMN, from)));
        break;
    }
    default:
        return false;
    }
    // Not into lines that are folded or hidden.
    while (!sample_place::isShown(m_area, sample_place::lineOf(m_area, to))) {
        const int hidden = sample_place::lineOf(m_area, to);
        to = to > m_movesFrom ? sample_place::lineStart(m_area, hidden + 1) : sample_place::lineEnd(m_area, hidden - 1);
    }
    m_movesFrom = to;
    showCaret(to);
    m_area->send(SCI_SCROLLCARET);
    emit chosen(partAtCaret(to));
    return true;
}

void ThemeSample::scrollBy(const QWheelEvent &event)
{
    constexpr int step = 120;  // what a wheel turns at once
    QScrollBar *bar = m_area->verticalScrollBar();
    m_wheelRest += event.angleDelta().y() * QApplication::wheelScrollLines();
    const int lines = m_wheelRest / step;
    m_wheelRest -= lines * step;
    bar->setValue(bar->value() - lines);
}

bool ThemeSample::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_area && watched != m_area->viewport()) {
        // The page around it.
        const bool isView = page() != nullptr && watched == page()->viewport();
        if (event->type() == (isView ? QEvent::Resize : QEvent::LayoutRequest)) {
            measurePage();
            fitHeight();
        }
        return QWidget::eventFilter(watched, event);
    }
    const bool isText = watched == m_area->viewport();
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
        if (isText && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
            m_area->setFocus(Qt::MouseFocusReason);
            chooseAt(static_cast<QMouseEvent *>(event)->position().toPoint());
        }
        return isText;
    case QEvent::MouseButtonRelease:
    case QEvent::ContextMenu:
        return isText;
    case QEvent::MouseMove:
        if (isText) {
            m_underMouse = partAt(static_cast<QMouseEvent *>(event)->position().toPoint());
            m_frames->update();
        }
        return isText;
    case QEvent::Leave:
        if (isText) {
            m_underMouse.reset();
            m_frames->update();
        }
        return false;
    case QEvent::ToolTip:
        if (isText) {
            const auto *help = static_cast<QHelpEvent *>(event);
            QToolTip::showText(help->globalPos(), hintOf(partAt(help->pos())), m_area);
        }
        return isText;
    case QEvent::Wheel: {
        // At its end the page scrolls, but not in the same turn of the wheel.
        constexpr int pause = 400;  // milliseconds between two turns
        const auto *wheel = static_cast<QWheelEvent *>(event);
        const QScrollBar *bar = m_area->verticalScrollBar();
        const int turned = wheel->angleDelta().y();
        const bool canScroll = m_pieces != nullptr && turned != 0 && (turned > 0 ? bar->value() > bar->minimum() : bar->value() < bar->maximum());
        const bool isSameTurn = m_wheelTurned.isValid() && m_wheelTurned.elapsed() < pause;
        event->setAccepted(canScroll || isSameTurn);
        if (canScroll)
            scrollBy(*wheel);
        if (event->isAccepted())
            m_wheelTurned.start();
        else
            m_wheelRest = 0;
        return true;
    }
    case QEvent::KeyPress:
        if (watched != m_area || moveCaret(static_cast<QKeyEvent *>(event)->key()))
            return true;
        event->ignore();  // the window's: Tab, Esc
        return true;
    case QEvent::FocusOut:
        if (watched == m_area)
            QMetaObject::invokeMethod(m_area, [this] { m_area->send(SCI_SETFOCUS, 1); }, Qt::QueuedConnection);
        m_frames->update();
        return false;
    case QEvent::FocusIn:
        m_frames->update();
        return false;
    case QEvent::Resize:
        if (isText)
            m_frames->showAgain();
        return false;
    default:
        return QWidget::eventFilter(watched, event);
    }
}

} // namespace chrono_text
