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
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "editor_themes/layered_theme.h"
#include "editor_themes/part_colors.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "main_window.h"
#include "marks/text_marks.h"
#include "menu_builder.h"
#include "theme_editor/theme_sample.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_switched_off_colors.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.174: A window that is high enough
// v1.2.172: Also runs on Windows
// v1.2.160: Files with clear names and places
// v1.2.155: A color that no layer has is off; the background is read where no letter reaches, also of )
// v0.2.101: Initial release

using namespace chrono_text;

// What the text area shows where a color of the theme is switched off.
class TestSwitchedOffColors : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void aColorThatNoLayerHasIsOff();
    void theMarginsShowTheTextArea();
    void whatMustBeSeenHasItsStandardColor();
    void aBracketShowsTheLineWithTheCaret();
    void aBracketInBothAreas();
    void aMarkWithoutAColorShowsTheOneBelow();
    void theSampleWithEverythingOff();

private:
    void turnOff(const QString &part, int kind);
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    int ask(unsigned int message, std::uintptr_t first = 0, std::intptr_t second = 0) const { return static_cast<int>(area()->send(message, first, second)); }
    int element(int which) const { return ask(SCI_GETELEMENTCOLOUR, static_cast<std::uintptr_t>(which)) & 0xFFFFFF; }
    static int number(const QColor &color) { return color.red() | color.green() << 8 | color.blue() << 16; }
    static QColor colorBehind(ScintillaEditBase *area, int place);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestSwitchedOffColors::initTestCase()
{
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestSwitchedOffColors::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useConfigFolder(m_folder->path());
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->documentTabs()->current()->setTextFromFile("f(a)\n(\n");
    m_window->resize(700, 500);  // the first line would scroll away in a lower one
    m_window->show();
    m_window->activateWindow();
    area()->setFocus();
}

void TestSwitchedOffColors::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestSwitchedOffColors::turnOff(const QString &part, int kind)
{
    TextTheme theme = m_window->textStyler()->theme();
    for (ThemeStyle &style : theme.globals) {
        if (style.name == part) {
            style.countedColours &= ~kind;
            style.countColours();
        }
    }
    m_window->textStyler()->showChanged(m_window->textStyler()->themeInUse(), theme);
}

// At the left edge of a character, where no letter is: the upper end of ) starts one pixel further.
QColor TestSwitchedOffColors::colorBehind(ScintillaEditBase *area, int place)
{
    const QPoint corner(static_cast<int>(area->send(SCI_POINTXFROMPOSITION, 0, place)), static_cast<int>(area->send(SCI_POINTYFROMPOSITION, 0, place)));
    return area->viewport()->grab().toImage().pixelColor(corner + QPoint(0, 1));
}

void TestSwitchedOffColors::aColorThatNoLayerHasIsOff()
{
    LayeredTheme theme;
    theme.general["Edge colour"].text = Qt::red;
    const TextTheme complete = layered_theme::complete(theme);
    QVERIFY(!part_colors::isOff(complete, "Edge colour", part_colors::Text));
    QVERIFY(part_colors::isOff(complete, "Edge colour", part_colors::Background));
}

void TestSwitchedOffColors::theMarginsShowTheTextArea()
{
    const int canvas = ask(SCI_STYLEGETBACK, STYLE_DEFAULT);
    for (const char *part : {"Bookmark margin", "Change History margin", "Line number margin"})
        turnOff(part, part_colors::Background);
    QCOMPARE(ask(SCI_GETMARGINBACKN, 1), canvas);
    QCOMPARE(ask(SCI_GETMARGINBACKN, 2), canvas);
    QCOMPARE(ask(SCI_STYLEGETBACK, STYLE_LINENUMBER), canvas);
}

void TestSwitchedOffColors::whatMustBeSeenHasItsStandardColor()
{
    const TextTheme theme = m_window->textStyler()->theme();
    turnOff("Caret colour", part_colors::Text);
    turnOff("Selected text colour", part_colors::Background);
    QCOMPARE(element(SC_ELEMENT_CARET), number(part_colors::standard(theme, "Caret colour", part_colors::Text)));
    QCOMPARE(element(SC_ELEMENT_SELECTION_BACK), number(part_colors::standard(theme, "Selected text colour", part_colors::Background)));
    turnOff("Current line background colour", part_colors::Background);
    QCOMPARE(ask(SCI_GETCARETLINEVISIBLE), 0);
}

void TestSwitchedOffColors::aBracketShowsTheLineWithTheCaret()
{
    turnOff("Brace highlight style", part_colors::Background);
    turnOff("Bad brace colour", part_colors::Background);
    const auto toColor = [](int number) { return QColor(number & 0xFF, (number >> 8) & 0xFF, (number >> 16) & 0xFF); };
    const QColor line = toColor(element(SC_ELEMENT_CARET_LINE_BACK));
    const QColor canvas = toColor(ask(SCI_STYLEGETBACK, STYLE_DEFAULT));
    QVERIFY(line != canvas);
    ask(SCI_GOTOPOS, 2);
    QTRY_COMPARE(colorBehind(area(), 1), line);
    QCOMPARE(colorBehind(area(), 3), line);
    ask(SCI_GOTOPOS, 5);  // the lonely one
    QTRY_COMPARE(colorBehind(area(), 5), line);
    ask(SCI_GOTOPOS, 2);
    QTRY_COMPARE(colorBehind(area(), 1), line);
    // With the line switched off too, the background of the text area is behind them.
    turnOff("Current line background colour", part_colors::Background);
    QTRY_COMPARE(colorBehind(area(), 1), canvas);
}

void TestSwitchedOffColors::aBracketInBothAreas()
{
    turnOff("Brace highlight style", part_colors::Background);
    m_window->actionFor(Command::CloneToOtherView)->trigger();
    Document *document = m_window->documentTabs()->current();
    ScintillaEditBase *one = m_window->documentTabs()->textAreaIn(0);
    ScintillaEditBase *other = m_window->documentTabs()->textAreaIn(1);
    QVERIFY(one != nullptr && other != nullptr && document != nullptr);
    other->send(SCI_GOTOPOS, 6);
    one->send(SCI_GOTOPOS, 2);
    one->setFocus();
    QCoreApplication::processEvents();
    // The marks of the one area aren't drawn in the other.
    const Scintilla::sptr_t canvas = other->send(SCI_STYLEGETBACK, STYLE_DEFAULT);
    QTRY_COMPARE(number(colorBehind(other, 1)), static_cast<int>(canvas));
}

void TestSwitchedOffColors::aMarkWithoutAColorShowsTheOneBelow()
{
    ask(SCI_GOTOPOS, 7);  // another line than the marks
    text_marks::Palette palette;
    const QColor without = colorBehind(area(), 0);
    text_marks::add(area(), 2, {0, 2}, palette);
    QCOMPARE(colorBehind(area(), 0), without);
    palette[0].color = 0x0000FF;
    text_marks::add(area(), 1, {0, 2}, palette);
    const QColor below = colorBehind(area(), 0);
    QVERIFY(below != without);
    text_marks::add(area(), 2, {0, 2}, palette);
    QCOMPARE(colorBehind(area(), 0), below);
}

void TestSwitchedOffColors::theSampleWithEverythingOff()
{
    TextTheme theme = m_window->textStyler()->theme();
    const auto off = [](std::vector<ThemeStyle> &styles) {
        for (ThemeStyle &style : styles) {
            if (style.name == "Default Style")
                continue;
            style.countedColours = 0;
            style.countColours();
        }
    };
    off(theme.globals);
    for (LexerTheme &lexer : theme.lexers)
        off(lexer.styles);
    m_window->textStyler()->showChanged(m_window->textStyler()->themeInUse(), theme);
    ThemeSample sample{QString()};
    sample.resize(700, 600);
    sample.show(*m_window->textStyler(), {});
    sample.QWidget::show();
    const QImage picture = sample.grab().toImage();
    QVERIFY(!picture.isNull());
    for (const int margin : {1, 2})
        QCOMPARE(sample.textArea()->send(SCI_GETMARGINBACKN, static_cast<std::uintptr_t>(margin)), sample.textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT));
}

QTEST_MAIN(TestSwitchedOffColors)
#include "test_switched_off_colors.moc"
