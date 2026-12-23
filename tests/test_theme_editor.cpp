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

#include "documents/part_colors.h"
#include "documents/text_font.h"
#include "printing/print_settings.h"

#include <QLabel>
#include <QSpinBox>

// --- Version ------------------------------------------------------------
// test_theme_editor.cpp 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: The parameter box has the colours of a tooltip where the theme gives none
// v1.0.149: Font family and Font size have tick boxes; a ticked color starts from its grey color
// v1.0.147: Size is a number field: at once, its lowest step is "Same as normal text"
// v1.0.142: A margin that is off has the margin of the program's own theme
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.105: One color for the margin of the signs to fold
// v0.2.103: Its parts and files stand in test_theme_editor_parts.cpp
// v0.2.102: Tab goes from the search field to the dropdown of the themes
// v0.2.101: A tick box for every color
// v0.2.100: The sample of the Theme Editor has margins
// v0.2.99: The parts that only our themes have
// v0.2.98: Braces and the marks can be changed
// v0.2.82: The tab colors work
// v0.2.72: The list of search results
// v0.2.69: What every sample has comes behind the parts of the language
// v0.1.68: The dropdown of the parts; larger numbers in the samples
// v0.1.65: Markdown, Dart, Zig and F#
// v0.1.64: Samples and plain names for all languages
// v0.1.63: OK, Apply and Cancel, as in the Settings window
// v0.1.62: The theme at the top right, with New, Rename and Delete; the search finds the names of parts
// v0.1.61: The user's own themes
// v0.1.60: The Theme Editor (before this version test_styles.cpp)
// v0.1.59: Edit theme changes the theme in use
// v0.1.58: Initial release

// The Theme Editor: the colors and fonts of a theme, live in the tabs, in the user's own copy of its file.
class TestThemeEditor : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void init() { start(); }
    void cleanup() { finish(); }

    void onlyTheChangedValuesDiffer();
    void everyShippedThemeCanBeChanged();
    void aFileOfAnyKindKeepsItsText();
    void aChangeShowsAtOnceAndCancelTakesItBack();
    void savingMakesACopy();
    void whatAnotherProgramChangedStays();
    void aFailedWriteLosesNothing();
    void okAndApply();
    void offTakesTheColorOfNormalText();
    void ourOwnPartsKeepTheirLook();
    void ourOwnPartsShowAtOnce();
    void ourOwnPartsInTheFile();
    void bracesAndMarksShowAtOnce();
    void everyColorHasABox();
    void aColorThatIsOffShowsWhatIsThere();
    void theMarginOfTheSignsToFoldHasOneColor();
    void theColorWindow();
    void theFontAndSizeHaveTickBoxesThatChangeNothingOnScreen();
    void aFontThatIsMissing();
    void theTabsShowTheEditedTheme();
    void anotherThemeToEdit();
    void restoreDefaults();
    void aThemeOfTheUserHasNoDefault();
    void aDamagedFileIsNotWrittenOver();
    void oneValueForAllStyles();
    void theColorsOfNormalTextTakeOthersAlong();
};

void TestThemeEditor::onlyTheChangedValuesDiffer()
{
    const QByteArray before = read(":/data/themes/classic-light.xml");
    const TextTheme from = *text_themes::parse(before);
    TextTheme to = from;
    ThemeStyle &word = to.lexers[12].styles[2];
    QCOMPARE(to.lexers[12].name, QString("cpp"));
    QCOMPARE(word.name, QString("INSTRUCTION WORD"));
    word.writtenForeground = QColor(0xFF, 0, 0);
    word.countedColours = 1;
    word.fontName = QString::fromUtf8("Größe & <x>");
    word.fontSize = 14;
    word.countColours();
    derived_styles::follow(to, from, QStringLiteral("cpp"));
    const std::optional<QByteArray> after = theme_file::changed(before, from, to);
    QVERIFY(after.has_value());
    QCOMPARE(*text_themes::parse(*after), to);
    const QList<QByteArray> oldLines = before.split('\n');
    const QList<QByteArray> newLines = after->split('\n');
    QCOMPARE(newLines.size(), oldLines.size());
    QByteArray changed;
    for (qsizetype line = 0; line < oldLines.size(); ++line) {
        if (oldLines[line] != newLines[line])
            changed += newLines[line];
    }
    QCOMPARE(changed.trimmed(), QByteArray("<WordsStyle name=\"INSTRUCTION WORD\" styleID=\"5\" fgColor=\"FF0000\" bgColor=\"FFFFFF\" "
                                           "fontName=\"Gr&#246;&#223;e &#38; &#60;x&#62;\" fontStyle=\"1\" fontSize=\"14\" keywordClass=\"instre1\" colorStyle=\"1\" />"));
    QCOMPARE(*theme_file::changed(*after, to, from), QByteArray(*after).replace("FF0000\" bgColor=\"FFFFFF\" fontName=\"Gr&#246;&#223;e &#38; &#60;x&#62;\" fontStyle=\"1\" fontSize=\"14\" keywordClass=\"instre1\" colorStyle=\"1\"",
                                                                              "0000FF\" bgColor=\"FFFFFF\" fontName=\"\" fontStyle=\"1\" fontSize=\"\" keywordClass=\"instre1\" colorStyle=\"3\""));
}

void TestThemeEditor::everyShippedThemeCanBeChanged()
{
    for (const QString &name : text_themes::names()) {
        const QByteArray before = read(text_themes::shippedFile(name));
        const TextTheme from = *text_themes::parse(before);
        QCOMPARE(*theme_file::changed(before, from, from), before);
        // Every style of it at once.
        TextTheme to = from;
        for (ThemeStyle &style : to.globals)
            style.fontSize = 77;
        for (LexerTheme &lexer : to.lexers) {
            for (ThemeStyle &style : lexer.styles)
                style.fontSize = 77;
        }
        const std::optional<QByteArray> after = theme_file::changed(before, from, to);
        QVERIFY2(after.has_value(), qPrintable(name));
        QCOMPARE(*text_themes::parse(*after), to);
    }
}

void TestThemeEditor::aFileOfAnyKindKeepsItsText()
{
    const QByteArray text = "<?xml version='1.0'?>\r\n<!-- <WidgetStyle name=\"A\" styleID=\"0\" fgColor=\"111111\"/> -->\n<x><GlobalStyles>"
                            "<WidgetStyle own='1>2' styleID = '0'\n\tname='A' fgColor='111111'></WidgetStyle></GlobalStyles></x>\n\n";
    const TextTheme from = *text_themes::parse(text);
    TextTheme to = from;
    to.globals[0].writtenForeground = QColor(0xAB, 0xCD, 0xEF);
    to.globals[0].fontSize = 9;
    QCOMPARE(*theme_file::changed(text, from, to), QByteArray(text).replace("'111111'", "'ABCDEF' fontSize=\"9\""));
    QVERIFY(!theme_file::changed("<x/>", from, to).has_value());
}

void TestThemeEditor::aChangeShowsAtOnceAndCancelTakesItBack()
{
    const int before = styled(SCI_STYLEGETFORE, cppWord);
    choose(keywords);
    QVERIFY(!window()->applyButton()->isEnabled());
    choose(page()->textColor(), Qt::red);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QCOMPARE(static_cast<int>(page()->sample()->textArea()->send(SCI_STYLEGETFORE, cppWord)), red);
    QVERIFY(window()->applyButton()->isEnabled());
    // Cancel asks; its own Cancel changes nothing.
    const QString text = answer("Cancel", [this] { window()->cancelButton()->click(); });
    QVERIFY(text.contains("Chrono Light"));
    QVERIFY(window()->isVisible());
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    // What was saved stays.
    window()->applyButton()->click();
    QVERIFY(!window()->applyButton()->isEnabled());
    choose(page()->textColor(), Qt::green);
    page()->boldBox()->click();
    answer("Discard", [this] { QTest::keyClick(window(), Qt::Key_Escape); });
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(red != before);
    QVERIFY(!m_window->textStyler()->isEditing());
    // Without changes it only closes.
    m_preferences->openThemeEditor();
    window()->cancelButton()->click();
    QTRY_VERIFY(window() == nullptr);
}

void TestThemeEditor::ourOwnPartsKeepTheirLook()
{
    window()->showLanguage({});
    const QPalette colors = QGuiApplication::palette();
    struct Look {
        const char *part;
        QColor text;
        std::optional<QColor> background;
    };
    const TextTheme theme = text_themes::load("chrono-light.xml");
    const std::vector<Look> looks{
        {"Bookmark sign", QColor(0x1F, 0x5F, 0x9F), QColor(0x4A, 0x90, 0xD9)},
        {"Arrows at hidden lines", theme.textOf("Fold"), {}},
        {"Line below folded lines", theme.normalText(), {}},
        {"Links", theme.normalText(), {}},
        {"Auto-Completion list", colors.color(QPalette::Text), colors.color(QPalette::Base)},
        {"Auto-Completion list: chosen line", colors.color(QPalette::HighlightedText), colors.color(QPalette::Highlight)},
        {"Parameter box", colors.color(QPalette::ToolTipText), colors.color(QPalette::ToolTipBase)},
        {"Parameter box: current parameter", colors.color(QPalette::ToolTipText), {}},
        {"Text typed with an input method", QColor(Qt::blue), {}},
    };
    for (const Look &look : looks) {
        choose(look.part);
        const bool isSign = QString(look.part) == "Bookmark sign";
        ColorChoice *text = isSign ? page()->edgeColor() : page()->textColor();
        ColorChoice *background = isSign ? page()->insideColor() : page()->backgroundColor();
        QVERIFY2(text->button()->shown() == look.text, look.part);
        QVERIFY2(text->isVisibleTo(page()) && !text->isOn(), look.part);
        QVERIFY2(background->isVisibleTo(page()) == look.background.has_value(), look.part);
        if (look.background)
            QVERIFY2(background->button()->shown() == *look.background && !background->isOn(), look.part);
        for (const QWidget *each : std::initializer_list<QWidget *>{isSign ? page()->textColor() : page()->edgeColor(), page()->fontList(), page()->sizeBox(), page()->boldBox(), page()->partNote()})
            QVERIFY2(!each->isVisibleTo(page()), look.part);
    }
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::ourOwnPartsShowAtOnce()
{
    window()->showLanguage({});
    const auto take = [this](const QString &part, ColorChoice *choice, const QColor &color) {
        choose(part);
        choice->box()->click();
        choose(choice, color);
    };
    m_window->documentTabs()->current()->setTextFromFile("http://a.b/c\n");
    m_window->actionFor(Command::CloneToOtherView)->trigger();  // both areas
    take("Line below folded lines", page()->textColor(), Qt::red);
    QCOMPARE(static_cast<int>(area()->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_FOLD_LINE)) & 0xFFFFFF, red);
    for (const int each : {0, 1})
        QCOMPARE(static_cast<int>(m_window->documentTabs()->textAreaIn(each)->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_FOLD_LINE)) & 0xFFFFFF, red);
    take("Text typed with an input method", page()->textColor(), Qt::red);
    for (int indicator = INDICATOR_IME; indicator <= INDICATOR_IME_MAX; ++indicator)
        QCOMPARE(styled(SCI_INDICGETFORE, indicator), red);
    QCOMPARE(styled(SCI_INDICGETSTYLE, TextLinks::letterIndicator), INDIC_HIDDEN);
    take("Links", page()->textColor(), Qt::red);
    QTRY_COMPARE(styled(SCI_INDICGETFORE, TextLinks::lineIndicator), red);
    QCOMPARE(styled(SCI_INDICGETSTYLE, TextLinks::letterIndicator), INDIC_TEXTFORE);
    QCOMPARE(styled(SCI_INDICGETFORE, TextLinks::letterIndicator), red);
    page()->textColor()->box()->click();
    QTRY_COMPARE(styled(SCI_INDICGETSTYLE, TextLinks::letterIndicator), INDIC_HIDDEN);
    take("Auto-Completion list", page()->backgroundColor(), Qt::red);
    take("Auto-Completion list: chosen line", page()->textColor(), Qt::green);
    const QWidget *list = m_window->autoCompletion()->list()->findChild<QListView *>();
    QCOMPARE(list->palette().color(QPalette::Base), QColor(Qt::red));
    QCOMPARE(list->palette().color(QPalette::HighlightedText), QColor(Qt::green));
    QCOMPARE(list->palette().color(QPalette::Text), QGuiApplication::palette().color(QPalette::Text));
    take("Parameter box", page()->backgroundColor(), Qt::red);
    QCOMPARE(m_window->autoCompletion()->box()->palette().color(QPalette::Window), QColor(Qt::red));
    QCOMPARE(m_window->autoCompletion()->box()->palette().color(QPalette::WindowText), QGuiApplication::palette().color(QPalette::WindowText));
}

void TestThemeEditor::ourOwnPartsInTheFile()
{
    const QByteArray shipped = read(":/data/themes/chrono-light.xml");
    window()->showLanguage({});
    choose("Bookmark sign");
    page()->edgeColor()->box()->click();
    QVERIFY(window()->hasChanges());
    page()->edgeColor()->box()->click();
    QVERIFY(!window()->hasChanges());  // the part is gone again
    page()->edgeColor()->box()->click();
    choose(page()->edgeColor(), Qt::red);
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "themes/chrono-light.xml");
    // One line more, and all others as they were.
    QByteArray line;
    QList<QByteArray> lines = own.split('\n');
    for (qsizetype index = 0; index < lines.size(); ++index) {
        if (lines[index].contains("Bookmark sign"))
            line = lines.takeAt(index--);
    }
    QCOMPARE(lines.join('\n'), shipped);
    QVERIFY2(line.contains("<WidgetStyle name=\"Bookmark sign\" styleID=\"0\" fgColor=\"FF0000\""), line.constData());
    QVERIFY2(!line.contains("bgColor"), line.constData());  // only what the user chose
    const TextTheme saved = text_themes::load("chrono-light.xml");
    QCOMPARE(own_parts::text(saved, own_parts::bookmarkSign), QColor(Qt::red));
    QCOMPARE(own_parts::background(saved, own_parts::bookmarkSign), QColor(0x4A, 0x90, 0xD9));
    QCOMPARE(own_parts::text(saved, own_parts::hiddenArrows), saved.textOf("Fold"));
    // A saved one switched off looks as before it was there.
    page()->edgeColor()->box()->click();
    QCOMPARE(page()->edgeColor()->color(), QColor(Qt::red));
    QCOMPARE(*page()->edgeColor()->button()->shown(), QColor(0x1F, 0x5F, 0x9F));
    window()->applyButton()->click();
    QCOMPARE(own_parts::text(text_themes::load("chrono-light.xml"), own_parts::bookmarkSign), QColor(0x1F, 0x5F, 0x9F));
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::savingMakesACopy()
{
    const QByteArray shipped = read(":/data/themes/chrono-light.xml");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "themes/chrono-light.xml");
    QCOMPARE(own.size(), shipped.size());
    QCOMPARE(text_themes::load("chrono-light.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QCOMPARE(heading(), keywords);
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    // Also after the next start.
    cleanup();
    init();
    write(folder() + "themes/chrono-light.xml", own);
    window()->closeWithoutAsking();
    m_window.reset();
    m_preferences.release();  // went with its window
    open();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
}

void TestThemeEditor::whatAnotherProgramChangedStays()
{
    write(folder() + "themes/chrono-light.xml", read(":/data/themes/chrono-light.xml"));
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    write(folder() + "themes/chrono-light.xml", read(":/data/themes/chrono-light.xml").replace("<LexerType name=\"cpp\" desc=\"C++\" ext=\"\">", "<!-- mine --><LexerType name=\"cpp\" desc=\"C++\" ext=\"zz\">"));
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "themes/chrono-light.xml");
    QVERIFY(own.contains("<!-- mine --><LexerType name=\"cpp\" desc=\"C++\" ext=\"zz\">"));
    QCOMPARE(text_themes::load("chrono-light.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditor::aFailedWriteLosesNothing()
{
    const QByteArray before = read(":/data/themes/chrono-light.xml") + "\n";
    write(folder() + "themes/chrono-light.xml", before);
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::ExeOwner));
    QVERIFY(QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::ExeOwner));
    if (QFile(folder() + "themes/probe").open(QIODevice::WriteOnly))
        QSKIP("this user can write everywhere");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    m_window->textStyler()->setAllStyles({.isItalic = true});
    const QString text = answer("OK", [this] { window()->applyButton()->click(); });
    QVERIFY(text.contains(folder() + "themes/chrono-light.xml"));
    QVERIFY(!all_styles::kept(m_settings.get()).isItalic);
    QVERIFY(window()->applyButton()->isEnabled());
    QCOMPARE(read(folder() + "themes/chrono-light.xml"), before);
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QVERIFY(QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    answer("Save", [this] { window()->close(); });
    QTRY_VERIFY(window() == nullptr);
    QVERIFY(all_styles::kept(m_settings.get()).isItalic);
    QCOMPARE(text_themes::load("chrono-light.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditor::okAndApply()
{
    QCOMPARE(window()->okButton()->text(), QString("OK"));
    QCOMPARE(window()->applyButton()->text(), QString("Apply"));
    QVERIFY(!window()->okButton()->isDefault());
    // Without changes OK only closes.
    window()->okButton()->click();
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(read(folder() + "themes/chrono-light.xml"), QByteArray("none"));
    m_preferences->openThemeEditor();
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->applyButton()->click();
    QVERIFY(window()->isVisible());
    QCOMPARE(text_themes::load("chrono-light.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    choose(page()->textColor(), Qt::blue);
    // A file that can't be written: the window stays, with the changes.
    const auto locked = QFile::ReadOwner | QFile::ExeOwner;
    QVERIFY(QFile::setPermissions(folder() + "themes", locked));
    if (!QFile(folder() + "themes/probe").open(QIODevice::WriteOnly)) {
        answer("OK", [this] { window()->okButton()->click(); });
        QVERIFY(window()->isVisible());
        QVERIFY(window()->hasChanges());
    }
    QVERIFY(QFile::setPermissions(folder() + "themes", locked | QFile::WriteOwner));
    window()->okButton()->click();
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(text_themes::load("chrono-light.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::blue));
}

void TestThemeEditor::offTakesTheColorOfNormalText()
{
    choose(keywords);
    page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), styled(SCI_STYLEGETFORE, STYLE_DEFAULT));
    QVERIFY(!page()->textColor()->button()->isEnabled());
    // On again, it starts from the color it showed grey: the tick alone changes nothing on screen.
    const QColor grey = *page()->textColor()->button()->shown();
    page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), styled(SCI_STYLEGETFORE, STYLE_DEFAULT));
    QCOMPARE(*page()->textColor()->button()->shown(), grey);
    QVERIFY(page()->textColor()->button()->isEnabled());
    choose("Normal text");
    QVERIFY(page()->textColor()->box()->isHidden());  // always on
    QVERIFY(page()->textColor()->button()->isEnabled());
    window()->showLanguage({});
    choose("Caret");
    QVERIFY(page()->textColor()->button()->isVisibleTo(page()));
    // It has no other color and no font.
    for (const QWidget *each : std::initializer_list<QWidget *>{page()->backgroundColor(), page()->fontList(), page()->sizeBox(), page()->boldBox()})
        QVERIFY(!each->isVisibleTo(page()));
    choose(page()->textColor(), Qt::red);
    QCOMPARE(static_cast<int>(area()->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET)) & 0xFFFFFF, red);
}

// In the tab that is open already, marked before its color changes.
void TestThemeEditor::bracesAndMarksShowAtOnce()
{
    window()->showLanguage({});
    choose("Matching braces");
    choose(page()->textColor(), Qt::red);
    QCOMPARE(styled(SCI_STYLEGETFORE, STYLE_BRACELIGHT), red);
    choose("Braces without a match");
    choose(page()->backgroundColor(), Qt::red);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_BRACEBAD), red);
    page()->backgroundColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_BRACEBAD), styled(SCI_STYLEGETBACK, STYLE_DEFAULT));

    ScintillaEditBase *text = area();
    text->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("one two three four five six"));
    const text_marks::Palette before = m_window->markCommands()->palette();
    for (int kind = 1; kind <= text_marks::kinds; ++kind)
        text_marks::add(text, kind, {4 * (kind - 1), 4 * (kind - 1) + 3}, before);
    const std::vector<std::pair<int, const char *>> parts{{1, "Mark 1"}, {2, "Mark 2"}, {3, "Mark 3"}, {4, "Mark 4"}, {5, "Mark 5"}, {text_marks::ofFind, "Marked search results"}};
    int green = 100;
    for (const auto &[kind, part] : parts) {
        choose(part);
        const QColor color(200, ++green, 30);
        choose(page()->backgroundColor(), color);
        const text_marks::Shown shown = text_marks::shownAt(text, 4 * (kind - 1) + 1);
        QVERIFY2(shown.color == (color.red() | (color.green() << 8) | (color.blue() << 16)), part);
    }
}

void TestThemeEditor::everyColorHasABox()
{
    window()->showLanguage({});
    for (int item = 0; item < page()->partList()->count(); ++item) {
        const QString part = page()->partList()->itemText(item);
        if (!page()->partList()->itemData(item).isValid())
            continue;
        choose(part);
        for (ColorChoice *each : {page()->textColor(), page()->backgroundColor(), page()->edgeColor(), page()->insideColor()}) {
            if (each->isVisibleTo(page()))
                QVERIFY2(each->box()->isHidden() == (heading() == "Normal text"), qPrintable(part));
        }
    }
}

void TestThemeEditor::aColorThatIsOffShowsWhatIsThere()
{
    window()->showLanguage({});
    choose("Margin of the bookmarks");
    ColorChoice *background = page()->backgroundColor();
    const QColor own = *background->button()->shown();
    const auto canvas = [this] { return *text_themes::load("chrono-light.xml").global("Default Style")->writtenBackground; };
    background->box()->click();
    QVERIFY(!background->button()->isEnabled());
    QCOMPARE(*background->button()->shown(), canvas());
    QCOMPARE(background->button()->text(), canvas().name().toUpper());
    QCOMPARE(styled(SCI_GETMARGINBACKN, 1), styled(SCI_STYLEGETBACK, STYLE_DEFAULT));
    // What is behind it changes, and the margin keeps that of the program's own theme for that text.
    const QColor darkRed(0x40, 0, 0);
    choose("Normal text");
    choose(background, darkRed);
    choose("Margin of the bookmarks");
    const QColor margin = part_colors::marginBackground("Bookmark margin", darkRed, text_themes::load("chrono-light.xml").normalText());
    QVERIFY(margin != darkRed);
    QCOMPARE(*background->button()->shown(), margin);
    QCOMPARE(styled(SCI_GETMARGINBACKN, 1), margin.red() | margin.green() << 8 | margin.blue() << 16);
    // The color of its own stayed in the file.
    window()->applyButton()->click();
    const ThemeStyle saved = *text_themes::load("chrono-light.xml").global("Bookmark margin");
    QCOMPARE(*saved.writtenBackground, own);
    QVERIFY(!saved.background.has_value());
    reopen();
    choose("Margin of the bookmarks");
    QVERIFY(!page()->backgroundColor()->isOn());
    page()->backgroundColor()->box()->click();
    QCOMPARE(*page()->backgroundColor()->button()->shown(), own);
}

void TestThemeEditor::theMarginOfTheSignsToFoldHasOneColor()
{
    const auto saved = [this] {
        window()->applyButton()->click();
        return *text_themes::load("classic-light.xml").global("Fold margin");
    };
    m_window->textStyler()->setModeThemes({"classic-light.xml", text_themes::darkDefault});  // a theme with two colors there
    reopen();
    window()->showLanguage({});
    choose("Margin of the signs to fold");
    ColorChoice *background = page()->backgroundColor();
    QVERIFY(background->isVisibleTo(page()) && !page()->textColor()->isVisibleTo(page()));
    QVERIFY(background->isOn());
    // This theme has two colors: they stay, also when the box is switched off and on.
    QCOMPARE(*background->button()->shown(), QColor(0xE9, 0xE9, 0xE9));
    background->box()->click();
    QCOMPARE(*background->button()->shown(), QColor(Qt::white));  // what is behind it
    ThemeStyle style = saved();
    QVERIFY(!style.foreground && !style.background);
    reopen();
    window()->showLanguage({});
    choose("Margin of the signs to fold");
    QVERIFY(!page()->backgroundColor()->isOn());
    // On again, it starts from the color it showed grey, for both.
    page()->backgroundColor()->box()->click();
    QCOMPARE(*page()->backgroundColor()->button()->shown(), QColor(Qt::white));
    style = saved();
    QCOMPARE(*style.foreground, QColor(Qt::white));
    QCOMPARE(*style.background, QColor(Qt::white));
    // Another color is for both.
    choose(page()->backgroundColor(), Qt::red);
    style = saved();
    QCOMPARE(*style.foreground, QColor(Qt::red));
    QCOMPARE(*style.background, QColor(Qt::red));
}

void TestThemeEditor::theColorWindow()
{
    choose(keywords);
    QTimer::singleShot(0, this, [] {
        auto *dialog = qobject_cast<QColorDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog != nullptr);
        QCOMPARE(dialog->windowTitle(), QString("Text color"));
        QCOMPARE(dialog->currentColor(), QColor(Qt::blue));
        dialog->setCurrentColor(Qt::red);
        dialog->reject();
    });
    page()->textColor()->button()->click();
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::theFontAndSizeHaveTickBoxesThatChangeNothingOnScreen()
{
    const QByteArray original = read(":/data/themes/chrono-light.xml");
    write(folder() + "themes/Mine.xml", original);
    reopen();
    edit("Mine.xml");
    // The theme decides the font, as the theme designer sees it.
    TextFont decided = m_window->textStyler()->textFont();
    decided.themesDecide = true;
    m_window->textStyler()->setTextFont(decided);
    // The labels are those of Settings.
    QCOMPARE(page()->fontList()->parentWidget()->findChild<QLabel *>()->text(), QString("Font family:"));
    QCOMPARE(page()->sizeBox()->parentWidget()->findChild<QLabel *>()->text(), QString("Font size:"));
    // Normal text has no tick boxes: its font and size are always its own.
    window()->showLanguage({});
    choose("Normal text");
    QVERIFY(page()->ownFontBox()->isHidden() && page()->ownSizeBox()->isHidden());
    QVERIFY(page()->fontList()->isEnabled() && page()->sizeBox()->isEnabled());
    // Unticked, a part shows grey what normal text has, the value it gets when ticked.
    window()->showLanguage("cpp");
    choose(keywords);
    QSpinBox *size = page()->sizeBox();
    QVERIFY(!page()->ownFontBox()->isHidden() && !page()->ownFontBox()->isChecked() && !page()->ownSizeBox()->isChecked());
    QVERIFY(!page()->fontList()->isEnabled() && !size->isEnabled());
    QVERIFY(page()->fontList()->currentText().startsWith("Courier New"));
    QCOMPARE(size->value(), 10);
    QCOMPARE(size->minimum(), PrintSettings::leastSize);
    QCOMPARE(size->maximum(), PrintSettings::mostSize);
    QVERIFY(size->specialValueText().isEmpty());
    QCOMPARE(page()->fontList()->findText("Same as normal text"), -1);
    // Ticking alone changes nothing on screen.
    const int shownSize = styled(SCI_STYLEGETSIZE, cppWord);
    page()->ownFontBox()->click();
    page()->ownSizeBox()->click();
    QVERIFY(page()->fontList()->isEnabled() && size->isEnabled());
    QVERIFY(page()->fontList()->currentText().startsWith("Courier New"));
    QCOMPARE(size->value(), 10);
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), shownSize);
    // Ticked writes the value, even one equal to that of normal text, and reading it back it stays ticked.
    window()->applyButton()->click();
    QVERIFY(read(folder() + "themes/Mine.xml").contains("styleID=\"5\" fgColor=\"0000FF\" bgColor=\"FFFFFF\" fontName=\"Courier New\" fontStyle=\"0\" fontSize=\"10\""));
    reopen();
    edit("Mine.xml");
    window()->showLanguage("cpp");
    choose(keywords);
    QVERIFY(page()->ownFontBox()->isChecked() && page()->ownSizeBox()->isChecked());
    // A size of its own counts at once.
    size = page()->sizeBox();  // that of the window opened again
    size->selectAll();
    QTest::keyClicks(size, "36");
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 36);
    // Unticked writes the empty value: the theme is again exactly as it came.
    page()->ownFontBox()->click();
    page()->ownSizeBox()->click();
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), styled(SCI_STYLEGETSIZE, STYLE_DEFAULT));
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "themes/Mine.xml"), original);
}

void TestThemeEditor::aFontThatIsMissing()
{
    write(folder() + "themes/Mine.xml", read(":/data/themes/chrono-light.xml").replace("fontName=\"Courier New\"", "fontName=\"No Such Font\""));
    reopen();
    edit("Mine.xml");
    choose("Normal text");
    QCOMPARE(page()->fontList()->currentText(), QString("No Such Font (not on this computer)"));
    QCOMPARE(page()->fontList()->findText("Same as normal text"), -1);
    page()->boldBox()->click();
    window()->applyButton()->click();
    QVERIFY(read(folder() + "themes/Mine.xml").contains("fontName=\"No Such Font\" fontStyle=\"1\""));
}

void TestThemeEditor::theTabsShowTheEditedTheme()
{
    const int inUse = styled(SCI_STYLEGETBACK, STYLE_DEFAULT);
    QCOMPARE(window()->themeList()->currentText(), QString("Chrono Light (in use now)"));
    edit("Monokai.xml");
    const int edited = styled(SCI_STYLEGETBACK, STYLE_DEFAULT);
    QVERIFY(edited != inUse);
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("chrono-light.xml"));
    // Another theme in use, and dark: the tabs go on with the one that is edited, and the page Theme says so.
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ColorsPage *>();
    QVERIFY(!themes->editorNote()->isHidden());
    m_window->textStyler()->setModeThemes({"Zenburn.xml", "Bespin.xml"});
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), edited);
    QCOMPARE(window()->themeList()->itemText(window()->themeList()->findData("Zenburn.xml")), QString("Zenburn (in use now)"));
    QCOMPARE(window()->themeList()->currentText(), QString("Monokai"));
    m_window->textStyler()->showDark(true);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), edited);
    window()->close();
    QTRY_VERIFY(window() == nullptr);
    QVERIFY(themes->editorNote()->isHidden());
    const QColor bespin = *text_themes::load("Bespin.xml").global("Default Style")->background;
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), bespin.red() | bespin.green() << 8 | bespin.blue() << 16);
}

void TestThemeEditor::anotherThemeToEdit()
{
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    answer("Cancel", [this] { edit("Monokai.xml"); });
    QCOMPARE(window()->themeList()->currentText(), QString("Chrono Light (in use now)"));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    answer("Discard", [this] { edit("Monokai.xml"); });
    QCOMPARE(window()->themeList()->currentText(), QString("Monokai"));
    QCOMPARE(heading(), keywords);  // the same part, of this theme
    QVERIFY(page()->textColor()->color() != QColor(Qt::red));
    QCOMPARE(read(folder() + "themes/chrono-light.xml"), QByteArray("none"));
    choose(page()->textColor(), Qt::red);
    answer("Save", [this] { edit("chrono-light.xml"); });
    QCOMPARE(text_themes::load("Monokai.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::restoreDefaults()
{
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QVERIFY(window()->restoreDefaultsButton()->isEnabled());
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "themes/chrono-light.xml");
    const QString text = answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    QVERIFY(text.contains("Chrono Light"));
    QVERIFY(text.contains("keywords and extensions"));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
    QCOMPARE(read(folder() + "themes/chrono-light.xml"), own);  // until Save
    answer("Discard", [this] { window()->close(); });
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    m_preferences->openThemeEditor();
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "themes/chrono-light.xml"), QByteArray("none"));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
}

void TestThemeEditor::aThemeOfTheUserHasNoDefault()
{
    write(folder() + "themes/Mine.xml", read(":/data/themes/Monokai.xml"));
    reopen();
    edit("Mine.xml");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
    window()->applyButton()->click();
    QVERIFY(read(folder() + "themes/Mine.xml") != read(":/data/themes/Monokai.xml"));
}

void TestThemeEditor::aDamagedFileIsNotWrittenOver()
{
    const QByteArray damaged = read(":/data/themes/chrono-light.xml").left(90000);
    write(folder() + "themes/chrono-light.xml", damaged);
    reopen();
    QVERIFY(!page()->damagedNote()->isHidden());
    QCOMPARE(page()->damagedNote()->text(), "This theme file is damaged: " + folder() + "themes/chrono-light.xml");
    for (const QWidget *each : std::initializer_list<QWidget *>{page()->textColor()->button(), page()->backgroundColor()->button(), page()->fontList(),
                                                              page()->sizeBox(), page()->boldBox(), window()->applyButton()})
        QVERIFY(!each->isEnabled());
    QVERIFY(page()->fontList()->isVisibleTo(page()));
    QVERIFY(page()->textColor()->isVisibleTo(page()));
    window()->showLanguage({});
    QVERIFY(!page()->allStylesBoxes()[0]->isEnabled());
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    QVERIFY(page()->damagedNote()->isHidden());
    QVERIFY(page()->fontList()->isEnabled());
    QCOMPARE(read(folder() + "themes/chrono-light.xml"), damaged);
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "themes/chrono-light.xml"), QByteArray("none"));
}

void TestThemeEditor::oneValueForAllStyles()
{
    const int lineNumbers = styled(SCI_STYLEGETFORE, STYLE_LINENUMBER);
    const int numbersSize = styled(SCI_STYLEGETSIZE, STYLE_LINENUMBER);
    window()->showLanguage({});
    choose("One value for all styles");
    choose(page()->backgroundColor(), Qt::red);
    QVERIFY(styled(SCI_STYLEGETBACK, cppWord) != red);  // its tick box is off
    page()->allStylesBoxes()[1]->setChecked(true);
    QCOMPARE(styled(SCI_STYLEGETBACK, cppWord), red);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), red);
    QVERIFY(page()->backgroundColor()->button()->isEnabled());  // its own value can be changed
    page()->sizeBox()->setValue(22);
    page()->allStylesBoxes()[3]->setChecked(true);
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 22);
    QCOMPARE(styled(SCI_STYLEGETFORE, STYLE_LINENUMBER), lineNumbers);
    QCOMPARE(styled(SCI_STYLEGETSIZE, STYLE_LINENUMBER), numbersSize);
    // On the page of a language these are grey, and it says why.
    window()->showLanguage("cpp");
    choose(keywords);
    QVERIFY(!page()->backgroundColor()->button()->isEnabled());
    QVERIFY(!page()->sizeBox()->isEnabled());
    QVERIFY(page()->textColor()->button()->isEnabled());
    QCOMPARE(page()->partNote()->text(), QString("What is grey is the same for all styles, see \"All languages\"."));
    QVERIFY(!page()->partNote()->isHidden());
    QVERIFY(!all_styles::kept(m_settings.get()).hasSize);
    window()->applyButton()->click();
    QVERIFY(all_styles::kept(m_settings.get()).hasSize);
    QVERIFY(!all_styles::kept(m_settings.get()).isBold);
    // Cancel takes a tick box back too.
    window()->showLanguage({});
    page()->allStylesBoxes()[3]->setChecked(false);
    answer("Discard", [this] { window()->close(); });
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 22);
}

void TestThemeEditor::theColorsOfNormalTextTakeOthersAlong()
{
    const auto back = [this](int style) { return styled(SCI_STYLEGETBACK, style); };
    constexpr int number = 4;
    constexpr int preprocessor = 9;
    constexpr int yellow = 0x00FFFF;
    constexpr int white = 0xFFFFFF;
    QCOMPARE(back(STYLE_DEFAULT), white);
    QCOMPARE(back(preprocessor), white);
    const int lineNumbers = back(STYLE_LINENUMBER);
    choose("Numbers");
    choose(page()->backgroundColor(), Qt::yellow);
    choose("Normal text");
    choose(page()->backgroundColor(), Qt::yellow);
    QCOMPARE(back(cppWord), yellow);
    QCOMPARE(back(preprocessor), yellow);
    QCOMPARE(back(STYLE_LINENUMBER), lineNumbers);
    // One that gets its own color, and back: the others as they were, the two with their own color too.
    choose(keywords);
    choose(page()->backgroundColor(), Qt::red);
    choose("Normal text");
    choose(page()->backgroundColor(), Qt::white);
    QCOMPARE(back(preprocessor), white);
    QCOMPARE(back(cppWord), red);
    QCOMPARE(back(number), white);  // was white at the start, and yellow as the normal text just now
    // The styles of every language.
    window()->showLanguage("python");
    choose("Normal text");
    choose(page()->backgroundColor(), Qt::yellow);
    window()->applyButton()->click();
    QCOMPARE(text_themes::load("chrono-light.xml").lexer("html")->styles[0].background, QColor(Qt::yellow));
    // From here a style with another color keeps it.
    QCOMPARE(text_themes::load("chrono-light.xml").lexer("cpp")->styles[2].background, QColor(Qt::red));
}

QTEST_MAIN(TestThemeEditor)
#include "test_theme_editor.moc"
