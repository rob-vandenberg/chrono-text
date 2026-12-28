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

#include "user_folders.h"
#include "documents/document_tabs.h"
#include "editor_themes/own_parts.h"
#include "documents/text_look.h"
#include "documents/text_styler.h"
#include "editor_themes/theme_folder.h"
#include "theme_editor/theme_sample.h"
#include "view/fold_margin.h"
#include "view/folding.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAbstractItemView>
#include <QApplication>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// test_theme_sample.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.172: Also runs on Windows
// v1.2.164: The sample of all languages is as high as the page has room for
// v1.2.160: Files with clear names and places
// v1.2.155: The standard colors in the sample of all languages; its height is the lower of all lines and half the page
// v0.2.105: The margins of the changes and of the signs to fold
// v0.2.100: Initial release

using namespace chrono_text;

// The sample of a page of the Theme Editor, by itself.
class TestThemeSample : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void everyLanguageHasTheMarginsAndBrackets();
    void withoutSignsToFoldItHasBoxes();
    void besideASignItIsTheMargin();
    void theBarOfTheChangesIsWiderForTheMouse();
    void allLanguagesShowsEverything();
    void aChangedColorShowsAtOnce();
    void theSampleOfAllLanguagesScrolls();
    void theWheelStopsAtItsEnd();
    void theArrowKeysSkipWhatIsHidden();

private:
    void open(const QString &language, const TextLook &look = {});
    static ThemePart part(const QString &name) { return {{}, 0, name}; }
    // What a click on the first place of the part chooses; "no place" when there is none in view.
    QString clicked(const QString &name);
    void turnWheel(int steps);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<DocumentTabs> m_tabs;
    std::unique_ptr<TextStyler> m_styler;
    std::unique_ptr<QScrollArea> m_page;
    ThemeSample *m_sample = nullptr;
};

void TestThemeSample::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useConfigFolder(m_folder->path());
    m_tabs = std::make_unique<DocumentTabs>();
}

void TestThemeSample::cleanup()
{
    m_page.reset();
    m_styler.reset();
    m_tabs.reset();
    m_folder.reset();
}

void TestThemeSample::open(const QString &language, const TextLook &look)
{
    m_page.reset();
    if (m_styler == nullptr || m_styler->look() != look)
        m_styler = std::make_unique<TextStyler>(m_tabs.get(), TextMode::Light, ModeThemes{}, look);
    m_page = std::make_unique<QScrollArea>();
    m_page->setWidgetResizable(true);
    auto *inside = new QWidget;
    auto *layout = new QVBoxLayout(inside);
    m_sample = new ThemeSample(language);
    layout->addWidget(m_sample);
    auto *below = new QWidget;
    below->setFixedHeight(600);
    layout->addWidget(below);
    m_page->setWidget(inside);
    m_page->resize(800, 700);
    std::vector<int> styles;
    if (const LexerTheme *lexer = m_styler->theme().lexer(language)) {
        for (const ThemeStyle &style : lexer->styles)
            styles.push_back(style.id);
    }
    m_sample->show(*m_styler, styles);
    m_page->show();
    QCoreApplication::processEvents();
}

QString TestThemeSample::clicked(const QString &name)
{
    m_sample->bringIntoView(part(name));
    const QWidget *text = m_sample->textArea()->viewport();
    QSignalSpy chosen(m_sample, &ThemeSample::chosen);
    for (const QRect &place : m_sample->placesOf(part(name))) {
        for (int y = place.top() + 1; y < place.bottom(); y += 2) {
            for (const int x : {place.center().x(), place.left() + 3, place.right() - 3}) {
                if (!text->rect().contains(x, y) || m_sample->partAt({x, y}) != part(name))
                    continue;
                QTest::mouseClick(m_sample->textArea()->viewport(), Qt::LeftButton, {}, {x, y});
                return chosen.isEmpty() ? QStringLiteral("nothing") : chosen.last().first().value<ThemePart>().name;
            }
        }
    }
    return QStringLiteral("no place");
}

void TestThemeSample::everyLanguageHasTheMarginsAndBrackets()
{
    QStringList problems;
    open({});
    const std::vector<LexerTheme> lexers = m_styler->theme().lexers;
    for (const LexerTheme &lexer : lexers) {
        if (lexer.name == "searchResult" || !QFile::exists(":/data/samples/" + lexer.name + ".txt"))
            continue;  // a list, with no margins of the text area; and languages without a page
        open(lexer.name);
        ScintillaEditBase *area = m_sample->textArea();
        const auto line = [area](unsigned int message, int each) { return area->send(message, static_cast<Scintilla::uptr_t>(each)); };
        QStringList names{"Bookmark margin", own_parts::bookmarkSign, "Change History margin", "Change History modified", "Change History saved", "Change History revert origin",
                          "Change History revert modified", "Indent guideline style", "Brace highlight style", "Bad brace colour", "Line number margin"};
        // Nothing in these languages makes a block, so their margin is empty.
        const bool hasBlocks = !QStringList{"asn1", "caml", "forth", "props", "sas"}.contains(lexer.name);
        if (folding::canFold(area))
            names += hasBlocks ? QStringList{"Fold margin", "Fold", "Fold active"} : QStringList{"Fold margin"};
        else if (!m_sample->placesOf(part("Fold margin")).empty())
            problems += lexer.name + " has a fold margin";
        const auto state = [&] {
            QList<Scintilla::sptr_t> all;
            for (int each = 0; each < area->send(SCI_GETLINECOUNT); ++each)
                all << line(SCI_MARKERGET, each) << line(SCI_GETFOLDEXPANDED, each) << line(SCI_GETLINEVISIBLE, each);
            return all;
        };
        const auto before = state();
        const std::vector<ThemePart> parts = m_sample->parts();
        for (const QString &name : names) {
            if (const QString found = clicked(name); found != name)
                problems += QString("%1: a click on %2 chooses %3").arg(lexer.name, name, found);
            if (std::find(parts.begin(), parts.end(), part(name)) == parts.end())
                problems += QString("%1: %2 isn't in the list").arg(lexer.name, name);
        }
        if (state() != before)
            problems += lexer.name + ": a click changed something";
    }
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
}

void TestThemeSample::withoutSignsToFoldItHasBoxes()
{
    for (const auto &[signs, shown] : {std::pair(int(FoldMargin::None), SC_MARK_BOXMINUS), std::pair(int(FoldMargin::Circle), SC_MARK_CIRCLEMINUS), std::pair(int(FoldMargin::Arrow), SC_MARK_ARROWDOWN)}) {
        TextLook look;
        look.margins.foldSigns = signs;
        open("cpp", look);
        QCOMPARE(m_sample->textArea()->send(SCI_MARKERSYMBOLDEFINED, SC_MARKNUM_FOLDEROPEN), shown);
        QVERIFY(m_sample->textArea()->send(SCI_GETMARGINWIDTHN, 3) > 0);
        // These have no color of their own where the caret is.
        QCOMPARE(m_sample->placesOf(part("Fold active")).empty(), signs == FoldMargin::Arrow);
    }
}

void TestThemeSample::besideASignItIsTheMargin()
{
    for (const int signs : {int(FoldMargin::Arrow), int(FoldMargin::Box)}) {
        TextLook look;
        look.margins.foldSigns = signs;
        open("cpp", look);
        ScintillaEditBase *area = m_sample->textArea();
        const QRect margin = m_sample->placesOf(part("Fold margin")).front();
        const auto height = static_cast<int>(area->send(SCI_TEXTHEIGHT, 0));
        int heads = 0;
        for (int line = 0; line < area->send(SCI_GETLINECOUNT); ++line) {
            const bool isHead = (area->send(SCI_GETFOLDLEVEL, static_cast<Scintilla::uptr_t>(line)) & SC_FOLDLEVELHEADERFLAG) != 0;
            heads += isHead ? 1 : 0;
            const QString found = m_sample->partAt({margin.center().x(), line * height + height / 2}).name;
            QVERIFY2(isHead ? found.startsWith("Fold") && found != "Fold margin" : found == "Fold margin", qPrintable(QString("line %1: %2").arg(line).arg(found)));
        }
        QVERIFY(heads > 2);
    }
}

void TestThemeSample::theBarOfTheChangesIsWiderForTheMouse()
{
    open("cpp");
    ScintillaEditBase *area = m_sample->textArea();
    const QRect bar = m_sample->placesOf(part("Change History margin")).front();
    QCOMPARE(area->send(SCI_GETMARGINWIDTHN, 2), 4);
    QCOMPARE(bar.width(), 8);
    const auto height = static_cast<int>(area->send(SCI_TEXTHEIGHT, 0));
    for (int line = 0; line < area->send(SCI_GETLINECOUNT); ++line) {
        const int y = line * height + height / 2;
        const QString inside = m_sample->partAt({bar.center().x(), y}).name;
        QVERIFY(inside.startsWith("Change History"));
        // At both sides it ends where a sign stands.
        const QString before = m_sample->partAt({bar.left() - 1, y}).name;
        const QString after = m_sample->partAt({bar.right() + 1, y}).name;
        QCOMPARE(m_sample->partAt({bar.left(), y}).name, before == "Bookmark margin" ? inside : before);
        QCOMPARE(m_sample->partAt({bar.right(), y}).name, after == "Fold margin" ? inside : after);
    }
    for (const char *each : {"Change History modified", "Change History saved", "Change History revert origin", "Change History revert modified"})
        QVERIFY(m_sample->placesOf(part(each)).front().width() >= 4);
    // It looks as narrow as in the tabs.
    QCOMPARE(area->send(SCI_GETMARGINWIDTHN, 2), 4);
}

void TestThemeSample::allLanguagesShowsEverything()
{
    open({});
    QStringList names{
        "Line number margin", "Bookmark margin", own_parts::bookmarkSign, own_parts::hiddenArrows, "Change History margin", "Change History modified", "Change History saved",
        "Change History revert origin", "Change History revert modified", "Fold margin", "Fold", "Fold active", own_parts::foldedLine, "Indent guideline style", "Brace highlight style",
        "Bad brace colour", "White space symbol", "EOL custom color", "Non-printing characters custom color", "Edge colour", "Selected text colour", "Multi-selected text color",
        "Multi-edit carets color", "Caret colour", "Current line background colour", "Mark Style 1", "Mark Style 2", "Mark Style 3", "Mark Style 4", "Mark Style 5", "Find Mark Style",
        "Smart Highlighting", "Find matches highlight all", own_parts::links, "URL hovered", "Tags match highlighting", "Tags attribute", own_parts::list, own_parts::chosenInList,
        own_parts::box, own_parts::parameterInBox, own_parts::inputMethod, own_parts::compareAdded, own_parts::compareRemoved, own_parts::compareChanged,
        own_parts::compareWords, own_parts::compareMoved, own_parts::compareSpace};
    for (const StandardColor color : standard_colors::all())
        names += standard_colors::nameOf(color);
    QStringList problems;
    const std::vector<ThemePart> parts = m_sample->parts();
    for (const QString &name : names) {
        if (const QString found = clicked(name); found != name)
            problems += QString("a click on %1 chooses %2").arg(name, found);
        if (std::find(parts.begin(), parts.end(), part(name)) == parts.end())
            problems += name + " isn't in the list";
    }
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    QCOMPARE(parts.size(), std::size_t(names.size()) + 1);  // and normal text
}

void TestThemeSample::aChangedColorShowsAtOnce()
{
    open({});
    connect(m_styler.get(), &TextStyler::themeChanged, m_sample, [this] { m_sample->show(*m_styler, {}); });
    TextTheme theme = m_styler->theme();
    const auto paint = [&theme](const QString &name) {
        ThemeStyle style;
        style.name = name;
        style.foreground = QColor(1, 2, 3);
        style.background = QColor(4, 5, 6);
        std::erase_if(theme.globals, [&name](const ThemeStyle &one) { return one.name == name; });
        theme.globals.push_back(style);
    };
    for (const QString &name : {QStringLiteral("Change History margin"), own_parts::bookmarkSign, QStringLiteral("Fold"), own_parts::list, own_parts::box, QStringLiteral("Mark Style 2")})
        paint(name);
    m_styler->showChanged(m_styler->themeInUse(), theme);
    ScintillaEditBase *area = m_sample->textArea();
    constexpr int back = 4 | (5 << 8) | (6 << 16);
    QCOMPARE(area->send(SCI_GETMARGINBACKN, 2), back);
    QCOMPARE(m_sample->findChild<QWidget *>("completionList")->findChild<QAbstractItemView *>()->palette().color(QPalette::Base), QColor(4, 5, 6));
    QCOMPARE(m_sample->findChild<QWidget *>("parameterBox")->palette().color(QPalette::Window), QColor(4, 5, 6));
    // On the screen too.
    m_sample->bringIntoView(part(own_parts::bookmarkSign));
    const QRect sign = m_sample->placesOf(part(own_parts::bookmarkSign)).front();
    QCOMPARE(area->viewport()->grab(sign).toImage().pixelColor(sign.width() / 2, sign.height() / 2), QColor(4, 5, 6));
}

void TestThemeSample::theSampleOfAllLanguagesScrolls()
{
    open({});
    QScrollBar *bar = m_sample->textArea()->verticalScrollBar();
    QVERIFY(bar->isVisible());
    QVERIFY(bar->maximum() > 0);
    const auto line = static_cast<int>(m_sample->textArea()->send(SCI_TEXTHEIGHT, 0));
    QVERIFY2(m_sample->height() >= 6 * line && m_sample->height() < 7 * line, qPrintable(QString::number(m_sample->height())));  // beside so much else its smallest height
    QVERIFY(std::abs(m_sample->textArea()->viewport()->height() % line - line / 2) <= 1);  // half a line at its edge
    // A part is brought into view, down and up again, and the list goes along.
    const QWidget *list = m_sample->findChild<QWidget *>("completionList");
    for (const QString &name : {own_parts::list, own_parts::bookmarkSign, own_parts::parameterInBox}) {
        m_sample->bringIntoView(part(name));
        QVERIFY2(m_sample->textArea()->viewport()->rect().contains(m_sample->placesOf(part(name)).front()), qPrintable(name));
        QCOMPARE(list->mapTo(m_sample->textArea()->viewport(), QPoint(0, 0)), m_sample->placesOf(part(own_parts::list)).front().topLeft());
    }
    // The vertical edge is in view in a narrow window too.
    m_page->resize(400, 700);
    QCoreApplication::processEvents();
    QCOMPARE(clicked("Edge colour"), QString("Edge colour"));
    m_page->resize(800, 700);
    QCoreApplication::processEvents();
    // A higher window, a higher sample: as high as its text, or as the room beside the rest of the page.
    const Scintilla::sptr_t last = m_sample->textArea()->send(SCI_GETLINECOUNT) - 1;
    const auto lines = [this, last] { return static_cast<int>(m_sample->textArea()->send(SCI_VISIBLEFROMDOCLINE, static_cast<Scintilla::uptr_t>(last))) + 1  // some are folded
        + static_cast<int>(m_sample->textArea()->send(SCI_ANNOTATIONGETLINES, static_cast<Scintilla::uptr_t>(last))); };  // the box with the parameters, which can need fewer lines without the scroll bar
    const int before = m_sample->height();
    for (const int height : {900, 1000, 2000}) {
        m_page->resize(800, height);
        QCoreApplication::processEvents();
        const QLayout *around = m_page->widget()->layout();
        const QMargins margins = around->contentsMargins();
        const int room = m_page->viewport()->height() - 600 - around->spacing() - margins.top() - margins.bottom();
        const int shown = m_sample->textArea()->viewport()->height() / line;
        QVERIFY(m_sample->height() <= room);
        QVERIFY2(shown == lines() || m_sample->height() > room - 2 * line, qPrintable(QString::number(height)));
    }
    QVERIFY(m_sample->height() > before);
    QCOMPARE(bar->maximum(), 0);  // all of it is in view
    // That of a language has all its lines in view.
    open("cpp");
    QVERIFY(!m_sample->textArea()->verticalScrollBar()->isVisible());
}

void TestThemeSample::turnWheel(int steps)
{
    // As a real wheel: what the sample leaves, its page gets.
    const QWidget *text = m_sample->textArea()->viewport();
    QTest::wheelEvent(m_page->windowHandle(), text->mapTo(m_page.get(), text->rect().center()), QPoint(0, -120 * steps));
}

void TestThemeSample::theWheelStopsAtItsEnd()
{
    open({});
    const QScrollBar *bar = m_sample->textArea()->verticalScrollBar();
    const QScrollBar *page = m_page->verticalScrollBar();
    QVERIFY(page->maximum() > 0);
    turnWheel(1);
    QCOMPARE(bar->value(), QApplication::wheelScrollLines());
    turnWheel(50);
    QCOMPARE(bar->value(), bar->maximum());
    turnWheel(1);  // the same turn goes on
    QCOMPARE(page->value(), 0);
    QTest::qWait(500);
    turnWheel(1);
    QVERIFY(page->value() > 0);
}

void TestThemeSample::theArrowKeysSkipWhatIsHidden()
{
    open({});
    ScintillaEditBase *area = m_sample->textArea();
    QTest::mouseClick(area->viewport(), Qt::LeftButton, {}, m_sample->placesOf(part("Caret colour")).front().center());
    const auto caret = [area] { return static_cast<Scintilla::uptr_t>(area->send(SCI_GETCURRENTPOS)); };
    for (const Qt::Key key : {Qt::Key_Down, Qt::Key_Up, Qt::Key_Right, Qt::Key_Left}) {
        for (int step = 0; step < 220; ++step) {
            QTest::keyClick(area, key);
            QVERIFY(area->send(SCI_GETLINEVISIBLE, static_cast<Scintilla::uptr_t>(area->send(SCI_LINEFROMPOSITION, caret()))) != 0);
        }
        // Not stuck there either.
        if (key == Qt::Key_Down)
            QCOMPARE(area->send(SCI_LINEFROMPOSITION, caret()), area->send(SCI_GETLINECOUNT) - 1);
        if (key == Qt::Key_Up)
            QCOMPARE(area->send(SCI_LINEFROMPOSITION, caret()), 0);
    }
}

QTEST_MAIN(TestThemeSample)
#include "test_theme_sample.moc"
