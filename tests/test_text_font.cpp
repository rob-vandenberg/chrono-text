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

#include "theme_editor_fixture.h"

#include "documents/line_height.h"
#include "documents/text_font.h"
#include "menu_table.h"
#include "printing/print_styles.h"
#include "settings/installed_fonts.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings_pages/font_size_list.h"

#include <QSpinBox>
#include <QWheelEvent>

#include <tuple>

// --- Version ------------------------------------------------------------
// test_text_font.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.119: Tests for the fixed widths of the font lists and the new list of sizes
// v0.2.117: The theme of the last test is made without warnings
// v0.2.116: Cascadia Mono at first, steps of 5, the font group works at once
// v0.2.115: Initial release

// The size list of the Theme Editor, the line height, and Font family, Font size and Line height in Settings › Text area › Theme.

class TestTextFont : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void init() { start(); }
    void cleanup() { finish(); }

    void theKeysAndTheWheelWalkThroughTheSizes();
    void aTypedSizeGoesToItsNeighbours();
    void theLineHeightShowsAtNormalTextOnly();
    void theLineHeightIsAppliedSavedAndRead();
    void aLineHeightOutOfItsLimitsIsNone();
    void theGroupStartsWithItsFirstValues();
    void themesThatDecideKeepTheirOwnFont();
    void aThemeWithoutAFontTakesThatOfSettings();
    void withoutThemesEveryPartHasTheFontOfSettings();
    void theThemeEditorGreysWhatSettingsDecides();
    void paperHasTheFontOfTheScreen();
    void theValuesAreKeptExportedAndRestored();
    void theFontGroupWorksAtOnceAndCancelBringsItBack();
    void aFontOfTheThemeThatIsMissingIsThatOfSettings();
    void theListsHaveFixedWidthsAndTheirSizes();

private:
    ColorsPage *settingsPage();
    void applySettings();
    int size(int style) const { return styled(SCI_STYLEGETSIZE, style); }
    QByteArray font(int style) const;
    void key(QWidget *widget, Qt::Key key) const { QTest::keyClick(widget, key); }
};

ColorsPage *TestTextFont::settingsPage()
{
    if (m_preferences->window() == nullptr || !m_preferences->window()->isVisible())
        m_preferences->open();
    return m_preferences->window()->findChild<ColorsPage *>();
}

void TestTextFont::applySettings()
{
    m_preferences->window()->applyButton()->click();
}

QByteArray TestTextFont::font(int style) const
{
    QByteArray name(100, '\0');
    area()->send(SCI_STYLEGETFONT, static_cast<Scintilla::uptr_t>(style), reinterpret_cast<Scintilla::sptr_t>(name.data()));
    return name.left(name.indexOf('\0'));
}

void TestTextFont::theKeysAndTheWheelWalkThroughTheSizes()
{
    window()->showLanguage({});
    QComboBox *sizes = page()->sizeList();
    QCOMPARE(sizes->currentText(), QString("10"));
    key(sizes, Qt::Key_Down);
    QCOMPARE(sizes->currentText(), QString("11"));
    QCOMPARE(size(STYLE_DEFAULT), 11);
    key(sizes, Qt::Key_Down);
    QCOMPARE(sizes->currentText(), QString("12"));
    key(sizes, Qt::Key_Up);
    key(sizes, Qt::Key_Up);
    key(sizes, Qt::Key_Up);
    QCOMPARE(sizes->currentText(), QString("9"));
    QCOMPARE(size(STYLE_DEFAULT), 9);
    // The wheel, with the focus in the list.
    window()->activateWindow();
    sizes->setFocus();
    QTRY_VERIFY(sizes->hasFocus());
    QWheelEvent down(QPointF(5, 5), sizes->mapToGlobal(QPointF(5, 5)), {}, QPoint(0, -120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(sizes, &down);
    QCOMPARE(sizes->currentText(), QString("10"));
    QCOMPARE(size(STYLE_DEFAULT), 10);
    // A part that can follow normal text has that first.
    choose("Bookmark sign");
    window()->showLanguage("cpp");
    QCOMPARE(page()->sizeList()->itemText(0), QString("Same as normal text"));
}

void TestTextFont::aTypedSizeGoesToItsNeighbours()
{
    window()->showLanguage({});
    QComboBox *sizes = page()->sizeList();
    // Down at once after typing: from 17, not from the size before.
    sizes->lineEdit()->clear();
    QTest::keyClicks(sizes->lineEdit(), "17");
    key(sizes, Qt::Key_Down);
    QCOMPARE(sizes->currentText(), QString("18"));
    QCOMPARE(size(STYLE_DEFAULT), 18);
    // After the pause it counts, and stands between its neighbours.
    sizes->lineEdit()->clear();
    QTest::keyClicks(sizes->lineEdit(), "17");
    QTRY_COMPARE(size(STYLE_DEFAULT), 17);
    const int place = sizes->findText("17");
    QVERIFY(place > 0);
    QCOMPARE(sizes->itemText(place - 1), QString("16"));
    QCOMPARE(sizes->itemText(place + 1), QString("18"));
    QCOMPARE(sizes->currentIndex(), place);
    key(sizes, Qt::Key_Up);
    QCOMPARE(sizes->currentText(), QString("16"));
    // What is no size isn't taken: the size in use comes back.
    sizes->lineEdit()->setText("x");
    sizes->lineEdit()->setModified(true);
    emit sizes->lineEdit()->editingFinished();
    QCOMPARE(sizes->currentText(), QString("16"));
    QCOMPARE(size(STYLE_DEFAULT), 16);
}

void TestTextFont::theLineHeightShowsAtNormalTextOnly()
{
    window()->showLanguage({});
    QVERIFY(page()->lineHeightBox()->isVisibleTo(page()));
    QCOMPARE(page()->lineHeightBox()->value(), 100);
    QCOMPARE(page()->lineHeightBox()->singleStep(), 5);
    QCOMPARE(page()->lineHeightBox()->minimum(), 100);
    QCOMPARE(page()->lineHeightBox()->maximum(), 200);
    choose("Bookmark sign");
    QVERIFY(!page()->lineHeightBox()->isVisibleTo(page()));
    window()->showLanguage("cpp");
    QVERIFY(!page()->lineHeightBox()->isVisibleTo(page()));
}

void TestTextFont::theLineHeightIsAppliedSavedAndRead()
{
    window()->showLanguage({});
    const int text = static_cast<int>(area()->send(SCI_TEXTHEIGHT));
    page()->lineHeightBox()->setValue(150);
    const int above = static_cast<int>(area()->send(SCI_GETEXTRAASCENT));
    const int below = static_cast<int>(area()->send(SCI_GETEXTRADESCENT));
    QCOMPARE(above + below, static_cast<int>(std::lround(text * 0.5)));
    QVERIFY(below == above || below == above + 1);  // an odd pixel below
    QCOMPARE(static_cast<int>(area()->send(SCI_TEXTHEIGHT)), text + above + below);
    // It follows the zoom.
    area()->send(SCI_SETZOOM, 4);
    QCOMPARE(static_cast<int>(area()->send(SCI_GETEXTRAASCENT) + area()->send(SCI_GETEXTRADESCENT)),
             static_cast<int>(std::lround(line_height::ofText(area()) * 0.5)));
    area()->send(SCI_SETZOOM, 0);
    // Typed as it is.
    page()->lineHeightBox()->setValue(115);
    window()->applyButton()->click();
    const QByteArray saved = read(folder() + "themes/chrono-light.xml");
    const qsizetype start = saved.indexOf("name=\"Default Style\"");
    QVERIFY(saved.mid(start, saved.indexOf("/>", start) - start).contains("lineHeight=\"115\""));
    QCOMPARE(text_themes::load("chrono-light.xml").lineHeight(), 115);
    reopen();
    window()->showLanguage({});
    QCOMPARE(page()->lineHeightBox()->value(), 115);
    QVERIFY(area()->send(SCI_GETEXTRADESCENT) > 0);
    // Cancel brings it back.
    const auto extra = area()->send(SCI_GETEXTRADESCENT);
    page()->lineHeightBox()->setValue(200);
    QVERIFY(area()->send(SCI_GETEXTRADESCENT) > extra);
    answer("Discard", [this] { QTest::keyClick(window(), Qt::Key_Escape); });
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(area()->send(SCI_GETEXTRADESCENT), extra);
}

void TestTextFont::aLineHeightOutOfItsLimitsIsNone()
{
    const auto read = [](const QByteArray &value) {
        const QByteArray text = "<NotepadPlus><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"000000\" bgColor=\"FFFFFF\""
                                + value + " /></GlobalStyles></NotepadPlus>";
        const std::optional<TextTheme> theme = text_themes::parse(text);
        return theme ? theme->global("Default Style")->lineHeight : std::optional<int>(-1);
    };
    QCOMPARE(read(""), std::optional<int>());
    QCOMPARE(read(" lineHeight=\"99\""), std::optional<int>());
    QCOMPARE(read(" lineHeight=\"201\""), std::optional<int>());
    QCOMPARE(read(" lineHeight=\"x\""), std::optional<int>());
    QCOMPARE(read(" lineHeight=\"100\""), std::optional<int>(100));
    QCOMPARE(read(" lineHeight=\"200\""), std::optional<int>(200));
}

void TestTextFont::theGroupStartsWithItsFirstValues()
{
    ColorsPage *page = settingsPage();
    QCOMPARE(page->familyList()->currentText(), QString("Cascadia Mono"));
    QCOMPARE(page->sizeList()->currentText(), QString("10"));
    QCOMPARE(page->sizeList()->itemText(0), QString("5"));  // no "Same as normal text" here
    QCOMPARE(page->lineHeightBox()->value(), 100);
    QCOMPARE(page->lineHeightBox()->singleStep(), 5);
    QVERIFY(page->themesDecideBox()->isChecked());
    QCOMPARE(page->familyList()->findText("Noto Sans 950u"), -1);
    // The size list walks as that of the Theme Editor.
    key(page->sizeList(), Qt::Key_Down);
    QCOMPARE(page->sizeList()->currentText(), QString("11"));
    QVERIFY(page->hasChanges());
}

void TestTextFont::themesThatDecideKeepTheirOwnFont()
{
    window()->closeWithoutAsking();
    const QByteArray before = font(STYLE_DEFAULT);
    ColorsPage *page = settingsPage();
    page->familyList()->setCurrentIndex(page->familyList()->findText("Cascadia Mono"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    page->lineHeightBox()->setValue(150);
    applySettings();
    // The default theme has Courier New at 10 points and no line height: only that comes from Settings.
    QCOMPARE(font(STYLE_DEFAULT), before);
    QCOMPARE(size(STYLE_DEFAULT), 10);
    QVERIFY(area()->send(SCI_GETEXTRADESCENT) > 0);
}

void TestTextFont::aThemeWithoutAFontTakesThatOfSettings()
{
    window()->closeWithoutAsking();
    QByteArray theme = read(":/data/themes/chrono-light.xml");
    theme.replace("fontName=\"Courier New\" fontStyle=\"0\" fontSize=\"10\"", "fontStyle=\"0\"");
    write(folder() + "themes/Plain.xml", theme);
    m_window->textStyler()->readThemesAgain();
    ColorsPage *page = settingsPage();
    const int plain = page->lightList()->findData("Plain.xml");
    QVERIFY(plain >= 0);
    page->lightList()->setCurrentIndex(plain);
    emit page->lightList()->activated(plain);
    QCOMPARE(font(STYLE_DEFAULT), QByteArray("Cascadia Mono"));
    QCOMPARE(size(STYLE_DEFAULT), 10);
    page->familyList()->setCurrentIndex(page->familyList()->findText("Cascadia Code"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    key(page->sizeList(), Qt::Key_Down);
    // At once, and Apply keeps it.
    QCOMPARE(font(STYLE_DEFAULT), QByteArray("Cascadia Code"));
    QCOMPARE(size(STYLE_DEFAULT), 11);
    applySettings();
    QCOMPARE(size(STYLE_DEFAULT), 11);
    QCOMPARE(font(cppWord), QByteArray("Cascadia Code"));
}

void TestTextFont::withoutThemesEveryPartHasTheFontOfSettings()
{
    window()->closeWithoutAsking();
    const bool wasBold = area()->send(SCI_STYLEGETBOLD, cppWord) != 0;
    const auto foreground = area()->send(SCI_STYLEGETFORE, cppWord);
    ColorsPage *page = settingsPage();
    page->familyList()->setCurrentIndex(page->familyList()->findText("Cascadia Mono"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    page->sizeList()->lineEdit()->setText("14");
    page->sizeList()->lineEdit()->setModified(true);
    emit page->sizeList()->lineEdit()->editingFinished();
    page->lineHeightBox()->setValue(120);
    page->themesDecideBox()->setChecked(false);
    QCOMPARE(font(cppWord), QByteArray("Cascadia Mono"));  // at once
    applySettings();
    for (const int style : {STYLE_DEFAULT, cppWord, STYLE_LINENUMBER, 1, 6}) {
        QCOMPARE(font(style), QByteArray("Cascadia Mono"));
        QCOMPARE(size(style), 14);
    }
    QVERIFY(area()->send(SCI_GETEXTRADESCENT) > 0);
    QCOMPARE(area()->send(SCI_STYLEGETBOLD, cppWord) != 0, wasBold);
    QCOMPARE(area()->send(SCI_STYLEGETFORE, cppWord), foreground);
    // A new tab too; and on again, the theme's own come back.
    m_window->actionFor(Command::New)->trigger();
    QCOMPARE(font(STYLE_DEFAULT), QByteArray("Cascadia Mono"));
    page->themesDecideBox()->setChecked(true);
    applySettings();
    QCOMPARE(size(STYLE_DEFAULT), 10);
    QCOMPARE(read(folder() + "themes/chrono-light.xml"), QByteArray("none"));  // the theme file isn't changed
}

void TestTextFont::theThemeEditorGreysWhatSettingsDecides()
{
    ColorsPage *settings = settingsPage();
    settings->themesDecideBox()->setChecked(false);
    applySettings();
    window()->showLanguage({});
    for (QWidget *field : std::initializer_list<QWidget *>{page()->fontList(), page()->sizeList(), page()->lineHeightBox()})
        QVERIFY(!field->isEnabled());
    QVERIFY(page()->boldBox()->isEnabled());
    // They show what is in use, not the Courier New of the theme.
    QCOMPARE(page()->fontList()->currentText(), QString("Cascadia Mono"));
    window()->showLanguage("cpp");
    QCOMPARE(page()->fontList()->currentText(), QString("Cascadia Mono"));
    QCOMPARE(page()->sizeList()->currentText(), QString("10"));
    QVERIFY(!page()->fontList()->isEnabled());
    QVERIFY(!page()->sizeList()->isEnabled());
    QVERIFY(page()->boldBox()->isEnabled());
    settings->themesDecideBox()->setChecked(true);
    applySettings();
    QVERIFY(page()->fontList()->isEnabled());
}

void TestTextFont::paperHasTheFontOfTheScreen()
{
    window()->closeWithoutAsking();
    constexpr int resolution = 72;  // a point is a dot
    QCOMPARE(PrintStyles(area(), PrintSettings::Colors::AsOnScreen, resolution).format(cppWord).font().family(), QString::fromUtf8(font(cppWord)));
    ColorsPage *page = settingsPage();
    page->familyList()->setCurrentIndex(page->familyList()->findText("Cascadia Mono"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    key(page->sizeList(), Qt::Key_Down);
    page->themesDecideBox()->setChecked(false);
    applySettings();
    area()->send(SCI_SETZOOM, 3);  // the zoom stays on the screen
    const PrintStyles paper(area(), PrintSettings::Colors::AsOnScreen, resolution);
    for (const int style : {STYLE_DEFAULT, cppWord}) {
        QCOMPARE(paper.format(style).font().family(), QString("Cascadia Mono"));
        QCOMPARE(paper.format(style).font().pixelSize(), 11);
    }
    QCOMPARE(paper.format(cppWord).font().bold(), area()->send(SCI_STYLEGETBOLD, cppWord) != 0);
}

void TestTextFont::theValuesAreKeptExportedAndRestored()
{
    window()->closeWithoutAsking();
    ColorsPage *page = settingsPage();
    page->lineHeightBox()->setValue(130);
    page->themesDecideBox()->setChecked(false);
    key(page->sizeList(), Qt::Key_Down);
    applySettings();
    QCOMPARE(m_settings->value("editor/line-height").toInt(), 130);
    QCOMPARE(m_settings->value("editor/font-size").toInt(), 11);
    QCOMPARE(m_settings->value("editor/font-family").toString(), QString("Cascadia Mono"));
    QCOMPARE(m_settings->value("editor/themes-choose-font").toBool(), false);
    // Export and import.
    QSettings exported(m_folder->filePath("exported.ini"), QSettings::IniFormat);
    page->write(exported);
    QCOMPARE(exported.value("editor/line-height").toInt(), 130);
    exported.setValue("editor/font-size", 16);
    exported.setValue("editor/themes-choose-font", true);
    page->load(exported);
    QCOMPARE(page->sizeList()->currentText(), QString("16"));
    QVERIFY(page->themesDecideBox()->isChecked());
    QVERIFY(page->hasChanges());
    // Values out of their limits, and a factory reset, are the first values.
    QSettings wrong(m_folder->filePath("wrong.ini"), QSettings::IniFormat);
    wrong.setValue("editor/font-size", 0);
    wrong.setValue("editor/line-height", 250);
    wrong.setValue("editor/font-family", "");
    QCOMPARE(text_font::kept(&wrong), TextFont());
    QSettings empty(m_folder->filePath("empty.ini"), QSettings::IniFormat);
    QCOMPARE(text_font::kept(&empty), TextFont());
    page->restoreDefaults();
    QCOMPARE(page->lineHeightBox()->value(), 100);
    QCOMPARE(page->sizeList()->currentText(), QString("10"));
    QVERIFY(page->themesDecideBox()->isChecked());
}

void TestTextFont::theFontGroupWorksAtOnceAndCancelBringsItBack()
{
    window()->closeWithoutAsking();
    const QByteArray before = font(cppWord);
    const auto extra = area()->send(SCI_GETEXTRADESCENT);
    ColorsPage *page = settingsPage();
    page->familyList()->setCurrentIndex(page->familyList()->findText("Source Code Pro"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    page->themesDecideBox()->setChecked(false);
    key(page->sizeList(), Qt::Key_Down);
    page->lineHeightBox()->setValue(150);
    // In the tabs at once, before Apply or OK.
    QCOMPARE(font(cppWord), QByteArray("Source Code Pro"));
    QCOMPARE(size(cppWord), 11);
    QVERIFY(area()->send(SCI_GETEXTRADESCENT) > extra);
    QVERIFY(page->hasChanges());
    // The question whether to discard the changes.
    QTimer::singleShot(0, m_preferences->window(), [] {
        QWidget *question = QApplication::activeModalWidget();
        QVERIFY(question != nullptr);
        for (QPushButton *button : question->findChildren<QPushButton *>()) {
            if (button->text().remove('&') == "Discard")
                button->click();
        }
    });
    m_preferences->window()->cancelButton()->click();
    QCOMPARE(font(cppWord), before);
    QCOMPARE(size(cppWord), 10);
    QCOMPARE(area()->send(SCI_GETEXTRADESCENT), extra);
    QVERIFY(!m_settings->contains("editor/font-family"));
}

void TestTextFont::aFontOfTheThemeThatIsMissingIsThatOfSettings()
{
    window()->closeWithoutAsking();
    // The default theme names Courier New, which isn't on the computer of the tests.
    QVERIFY(!InstalledFonts::instance().isInstalled("Courier New"));
    QCOMPARE(font(STYLE_DEFAULT), QByteArray("Cascadia Mono"));
    ColorsPage *page = settingsPage();
    page->familyList()->setCurrentIndex(page->familyList()->findText("Roboto Mono"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    QVERIFY(page->themesDecideBox()->isChecked());
    for (const int style : {STYLE_DEFAULT, cppWord})
        QCOMPARE(font(style), QByteArray("Roboto Mono"));
    // A font the computer has stays the theme's.
    ThemeStyle own;
    own.name = "Default Style";
    own.fontName = "Source Code Pro";
    TextTheme theme;
    theme.globals.push_back(own);
    QCOMPARE(text_font::applied(theme, {}).globals[0].fontName, QString("Source Code Pro"));
}

void TestTextFont::theListsHaveFixedWidthsAndTheirSizes()
{
    const QStringList sizes{"5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "18", "20", "22", "24", "28", "36", "48"};
    const auto check = [&sizes](QComboBox *fonts, QComboBox *sizeList) {
        fonts->window()->show();
        QVERIFY(QTest::qWaitForWindowExposed(fonts->window()));
        QCOMPARE(fonts->width(), scaledSize(180));
        fonts->showPopup();
        QTRY_VERIFY(fonts->view()->isVisible());
        QCOMPARE(fonts->view()->width(), scaledSize(300));
        fonts->hidePopup();
        QStringList shown;
        for (int item = sizeList->itemText(0).toInt() > 0 ? 0 : 1; item < sizeList->count(); ++item)
            shown << sizeList->itemText(item);
        QCOMPARE(shown, sizes);
    };
    window()->showLanguage({});
    check(page()->fontList(), page()->sizeList());
    // A size that the list doesn't have, as that of a theme, stands at its place.
    for (const auto &[typed, before, after] : {std::tuple{"26", "24", "28"}, std::tuple{"72", "48", ""}}) {
        QComboBox *list = page()->sizeList();
        list->lineEdit()->clear();
        QTest::keyClicks(list->lineEdit(), typed);
        QTRY_COMPARE(size(STYLE_DEFAULT), QString(typed).toInt());
        const int place = list->findText(typed);
        QCOMPARE(list->itemText(place - 1), QString(before));
        QCOMPARE(list->itemText(place + 1), QString(after));
    }
    window()->closeWithoutAsking();
    ColorsPage *settings = settingsPage();
    check(settings->familyList(), settings->sizeList());
}

QTEST_MAIN(TestTextFont)
#include "test_text_font.moc"
