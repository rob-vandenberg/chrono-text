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

#include "files_on_disk/shown_path.h"
#include "settings/settings_folder.h"
#include "chrono/dialog/c_window_blocker.h"
#include "theme_editor_fixture.h"
#include "user_languages/language_key.h"
#include "editor_themes/layered_theme.h"
#include "editor_themes/part_colors.h"
#include "documents/text_font.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_json.h"
#include "editor_themes/theme_parts.h"
#include "printing/print_settings.h"
#include "settings_pages/color_choice.h"

#include <QLabel>
#include <QSpinBox>

// --- Version ------------------------------------------------------------
// test_theme_editor.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Themes for other programs leave the languages of the user out
// v1.3.186: Every part of the text area can differ per language; borders
// v1.3.179: Normal text has tick boxes for its font and size
// v1.3.177: The two default themes name Cascadia Mono
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.2.162: Where a color comes from stands to the right of it
// v1.2.160: Files with clear names and places
// v1.2.156: A theme file is compared without the version of the program
// v1.2.155: The themes with layers: only the changes are in the file, what is off comes from the layer above, and the file for other programs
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

    void onlyTheChangesAreInTheFile();
    void aThemeForOtherProgramsLooksTheSame();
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
    void aBorderIsAFrame();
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
    void normalTextGoesOnWhereABoxIsOff();
};

void TestThemeEditor::onlyTheChangesAreInTheFile()
{
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->showLanguage({});
    choose("Comments");
    choose(page()->textColor(), Qt::green);
    window()->applyButton()->click();
    const std::optional<LayeredTheme> own = theme_json::read(read(folder() + "themes/chrono-light.json"));
    QVERIFY(own.has_value());
    QCOMPARE(own->changedTheme, QString("chrono-light.json"));
    QVERIFY(own->general.empty());
    QCOMPARE(own->standard.size(), std::size_t(1));
    QCOMPARE(own->standard.at(StandardColor::Comments).text, std::optional(QColor(Qt::green)));
    QCOMPARE(own->languages.size(), std::size_t(1));
    QCOMPARE(own->languages.at("cpp").parts.size(), std::size_t(1));
    QCOMPARE(own->languages.at("cpp").parts.at(cppWord).text, std::optional(QColor(Qt::red)));
    // Every language shows the standard color, where the theme has none of its own.
    QCOMPARE(text_themes::load("chrono-light.json").lexer("python")->styles[1].foreground, std::optional(QColor(Qt::green)));
    // Back as it came: the file goes.
    choose(page()->textColor(), *theme_files::shipped("chrono-light.json")->standard.at(StandardColor::Comments).text);
    window()->showLanguage("cpp");
    choose(keywords);
    const LayeredTheme shipped = *theme_files::shipped("chrono-light.json");
    if (shipped.languages.contains("cpp") && shipped.languages.at("cpp").parts.contains(cppWord) && shipped.languages.at("cpp").parts.at(cppWord).text)
        choose(page()->textColor(), *shipped.languages.at("cpp").parts.at(cppWord).text);
    else
        page()->textColor()->box()->click();
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
}

void TestThemeEditor::aThemeForOtherProgramsLooksTheSame()
{
    for (const QString &name : text_themes::names()) {
        const LayeredTheme theme = *theme_files::shipped(name);
        const TextTheme here = layered_theme::complete(theme);
        const TextTheme there = *text_themes::parse(theme_export::text(theme));
        QCOMPARE(there.normalText(), here.normalText());
        QCOMPARE(there.normalBackground(), here.normalBackground());
        for (const LexerTheme &lexer : here.lexers) {
            if (lexer.name == user_language_key::anyOne) {  // the languages of the user are in no theme for another program
                QVERIFY(there.lexer(lexer.name) == nullptr);
                continue;
            }
            if (derived_styles::has(lexer.name)) {
                QCOMPARE(there.lexer(lexer.name) != nullptr && !there.lexer(lexer.name)->isDerived, theme.languages.contains(lexer.name));
                continue;
            }
            const theme_parts::Language *language = theme_parts::language(lexer.name);
            const LexerTheme *other = there.lexer(lexer.name);
            QVERIFY2(other != nullptr && other->styles.size() == lexer.styles.size(), qPrintable(name + ": " + lexer.name));
            for (std::size_t index = 0; index < lexer.styles.size(); ++index) {
                const ThemeStyle &one = lexer.styles[index];
                const ThemeStyle &two = other->styles[index];
                const int colors = language->part(one.id)->colors;
                const QByteArray place = QString("%1: %2 %3").arg(name, lexer.name).arg(one.id).toUtf8();
                // Another program knows no layers: every color is there.
                QVERIFY2(two.foreground.has_value() == ((colors & part_colors::Text) != 0) && two.background.has_value() == ((colors & part_colors::Background) != 0), place);
                QVERIFY2(!two.foreground || *two.foreground == one.foreground.value_or(here.normalText()), place);
                QVERIFY2(!two.background || *two.background == one.background.value_or(here.normalBackground()), place);
                QCOMPARE(two.fontStyle, one.fontStyle);
            }
        }
        QVERIFY(!theme_export::text(theme).contains("name=\"Comments\""));  // the standard colors are in the languages
    }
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
    const TextTheme theme = text_themes::load("chrono-light.json");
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
    window()->showLanguage({});
    choose("Bookmark sign");
    page()->edgeColor()->box()->click();
    QVERIFY(window()->hasChanges());
    page()->edgeColor()->box()->click();
    QVERIFY(!window()->hasChanges());  // the part is gone again
    page()->edgeColor()->box()->click();
    choose(page()->edgeColor(), Qt::red);
    window()->applyButton()->click();
    const LayeredTheme own = *theme_json::read(read(folder() + "themes/chrono-light.json"));
    QVERIFY(own.languages.empty() && own.standard.empty());
    QCOMPARE(own.general.size(), std::size_t(1));
    QCOMPARE(own.general.at("Bookmark sign").text, std::optional(QColor(Qt::red)));
    QVERIFY(!own.general.at("Bookmark sign").background.has_value());  // only what the user chose
    const TextTheme saved = text_themes::load("chrono-light.json");
    QCOMPARE(own_parts::text(saved, own_parts::bookmarkSign), QColor(Qt::red));
    QCOMPARE(own_parts::background(saved, own_parts::bookmarkSign), QColor(0x4A, 0x90, 0xD9));
    QCOMPARE(own_parts::text(saved, own_parts::hiddenArrows), saved.textOf("Fold"));
    // A saved one switched off looks as before it was there.
    page()->edgeColor()->box()->click();
    QCOMPARE(*page()->edgeColor()->button()->shown(), QColor(0x1F, 0x5F, 0x9F));
    window()->applyButton()->click();
    QCOMPARE(own_parts::text(text_themes::load("chrono-light.json"), own_parts::bookmarkSign), QColor(0x1F, 0x5F, 0x9F));
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::savingMakesACopy()
{
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "themes/chrono-light.json");
    QCOMPARE(text_themes::load("chrono-light.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QCOMPARE(heading(), keywords);
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    // Also after the next start.
    cleanup();
    init();
    write(folder() + "themes/chrono-light.json", own);
    window()->closeWithoutAsking();
    m_window.reset();
    m_preferences.release();  // went with its window
    open();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
}

void TestThemeEditor::whatAnotherProgramChangedStays()
{
    const auto put = [this](const QColor &operators) {
        LayeredTheme changes;
        changes.changedTheme = "chrono-light.json";
        changes.languages["cpp"].parts[10].text = operators;
        write(folder() + "themes/chrono-light.json", theme_json::write(changes));
    };
    put(Qt::yellow);
    reopen();
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    put(Qt::magenta);
    window()->applyButton()->click();
    QCOMPARE(theme_json::read(read(folder() + "themes/chrono-light.json"))->languages.at("cpp").parts.at(10).text, std::optional(QColor(Qt::magenta)));
    QCOMPARE(text_themes::load("chrono-light.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditor::aFailedWriteLosesNothing()
{
    const QByteArray before = read(":/data/editor-themes/chrono-light.json") + "\n";
    write(folder() + "themes/chrono-light.json", before);
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::ExeOwner));
    QVERIFY(QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::ExeOwner));
    if (QFile(folder() + "themes/probe").open(QIODevice::WriteOnly))
        QSKIP("this user can write everywhere");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    m_window->textStyler()->setAllStyles({.isItalic = true});
    const QString text = answer("OK", [this] { window()->applyButton()->click(); });
    QVERIFY(text.contains(folder() + "themes/chrono-light.json"));
    QVERIFY(!all_styles::kept(m_settings.get()).isItalic);
    QVERIFY(window()->applyButton()->isEnabled());
    QCOMPARE(read(folder() + "themes/chrono-light.json"), before);
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QVERIFY(QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    answer("Save", [this] { window()->close(); });
    QTRY_VERIFY(window() == nullptr);
    QVERIFY(all_styles::kept(m_settings.get()).isItalic);
    QCOMPARE(text_themes::load("chrono-light.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditor::okAndApply()
{
    QCOMPARE(window()->okButton()->text(), QString("OK"));
    QCOMPARE(window()->applyButton()->text(), QString("Apply"));
    QVERIFY(!window()->okButton()->isDefault());
    // Without changes OK only closes.
    window()->okButton()->click();
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
    m_preferences->openThemeEditor();
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->applyButton()->click();
    QVERIFY(window()->isVisible());
    QCOMPARE(text_themes::load("chrono-light.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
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
    QCOMPARE(text_themes::load("chrono-light.json").lexer("cpp")->styles[2].foreground, QColor(Qt::blue));
}

void TestThemeEditor::offTakesTheColorOfNormalText()
{
    choose(keywords);
    // Off in this theme: the color of the keywords of all languages.
    const int before = styled(SCI_STYLEGETFORE, cppWord);
    QVERIFY(!page()->textColor()->isOn() && !page()->textColor()->button()->isEnabled());
    const QColor grey = *page()->textColor()->button()->shown();
    QCOMPARE(grey, *theme_files::shipped("chrono-light.json")->standard.at(StandardColor::Keywords).text);
    // To the right of its own color button, never below it.
    const auto source = [this](const ColorChoice *of, const QString &line) {
        const QLabel *note = of->note();
        return note->text() == line && note->isVisibleTo(page()) && note->mapTo(of, QPoint()).x() >= of->button()->geometry().right()
            && qAbs(note->geometry().center().y() - of->button()->geometry().center().y()) <= 1;
    };
    QVERIFY(source(page()->textColor(), "From Keywords in All languages") && source(page()->backgroundColor(), "From Normal text in All languages"));
    // Ticked, it starts from that color: the tick alone changes nothing on screen.
    page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), before);
    QCOMPARE(*page()->textColor()->button()->shown(), grey);
    QVERIFY(page()->textColor()->button()->isEnabled());
    QVERIFY(!page()->textColor()->note()->isVisibleTo(page()) && source(page()->backgroundColor(), "From Normal text in All languages"));
    // Off and on again, it has the color that was chosen before.
    choose(page()->textColor(), Qt::red);
    page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), before);
    QCOMPARE(*page()->textColor()->button()->shown(), grey);
    page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    page()->textColor()->box()->click();
    // The keywords of all languages, off too: those of the program.
    window()->showLanguage({});
    choose(keywords);
    QVERIFY(page()->textColor()->isOn());
    page()->textColor()->box()->click();
    window()->showLanguage("cpp");
    QVERIFY(source(page()->textColor(), "From the standard colors of Chrono Text") && source(page()->backgroundColor(), "From Normal text in All languages"));
    // Normal text has its boxes too.
    window()->showLanguage({});
    choose("Normal text");
    QVERIFY(!page()->textColor()->box()->isHidden() && page()->textColor()->isOn());
    page()->backgroundColor()->box()->click();
    QCOMPARE(*page()->backgroundColor()->button()->shown(), *layered_theme::root(false).general.at("Default Style").background);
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

void TestThemeEditor::aBorderIsAFrame()
{
    window()->showLanguage({});
    QStringList with;
    for (int item = 0; item < page()->partList()->count(); ++item) {
        page()->partList()->setCurrentIndex(item);
        emit page()->partList()->activated(item);
        if (page()->borderColor()->isVisibleTo(page()))
            with += page()->partList()->currentText();
    }
    QVERIFY2(with.size() == 12, qPrintable(with.join(", ")));
    ScintillaEditBase *text = area();
    text->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("one two"));
    text_marks::add(text, 1, {0, 3}, m_window->markCommands()->palette());
    choose("Mark 1");
    QVERIFY(!page()->borderColor()->isOn());
    const auto background = text_marks::shownAt(text, 1).color;
    choose(page()->borderColor(), QColor(200, 100, 30));
    QCOMPARE(text_marks::shownAt(text, 1).border.value_or(-1), 200 | (100 << 8) | (30 << 16));
    QVERIFY(text_marks::shownAt(text, 1).color == background);
    // A frame alone.
    page()->backgroundColor()->box()->click();
    QVERIFY(!page()->backgroundColor()->isOn() && page()->borderColor()->isOn());
    QVERIFY(text_marks::shownAt(text, 1).border.has_value());
    page()->borderColor()->box()->click();
    QVERIFY(!text_marks::shownAt(text, 1).border);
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
                QVERIFY2(!each->box()->isHidden(), qPrintable(part));
        }
    }
}

void TestThemeEditor::aColorThatIsOffShowsWhatIsThere()
{
    window()->showLanguage({});
    choose("Margin of the bookmarks");
    ColorChoice *background = page()->backgroundColor();
    const auto canvas = [this] { return *text_themes::load("chrono-light.json").global("Default Style")->writtenBackground; };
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
    const QColor margin = part_colors::marginBackground("Bookmark margin", darkRed, text_themes::load("chrono-light.json").normalText());
    QVERIFY(margin != darkRed);
    QCOMPARE(*background->button()->shown(), margin);
    QCOMPARE(styled(SCI_GETMARGINBACKN, 1), margin.red() | margin.green() << 8 | margin.blue() << 16);
    // A color that is off isn't in the file.
    window()->applyButton()->click();
    QCOMPARE(theme_json::read(read(folder() + "themes/chrono-light.json"))->general.at("Bookmark margin").takenAway, int(PartValues::Background));
    reopen();
    choose("Margin of the bookmarks");
    QVERIFY(!page()->backgroundColor()->isOn());
    page()->backgroundColor()->box()->click();
    QCOMPARE(*page()->backgroundColor()->button()->shown(), margin);
}

void TestThemeEditor::theMarginOfTheSignsToFoldHasOneColor()
{
    const auto saved = [this] {
        window()->applyButton()->click();
        return theme_files::read(folder() + "themes/classic-light.json")->general["Fold margin"];
    };
    m_window->textStyler()->setModeThemes({"classic-light.json", text_themes::darkDefault});  // a theme with two colors there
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
    PartValues style = saved();
    QVERIFY(!style.text && !style.background);
    reopen();
    window()->showLanguage({});
    choose("Margin of the signs to fold");
    QVERIFY(!page()->backgroundColor()->isOn());
    // On again, it starts from the color it showed grey, for both.
    page()->backgroundColor()->box()->click();
    QCOMPARE(*page()->backgroundColor()->button()->shown(), QColor(Qt::white));
    style = saved();
    QCOMPARE(*style.text, QColor(Qt::white));
    QCOMPARE(*style.background, QColor(Qt::white));
    // Another color is for both.
    choose(page()->backgroundColor(), Qt::red);
    style = saved();
    QCOMPARE(*style.text, QColor(Qt::red));
    QCOMPARE(*style.background, QColor(Qt::red));
}

void TestThemeEditor::theColorWindow()
{
    window()->showLanguage({});
    choose(keywords);
    QTimer::singleShot(0, this, [] {
        auto *dialog = qobject_cast<QColorDialog *>(CWindowBlocker::current());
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
    const QByteArray original = read(":/data/editor-themes/chrono-light.json");
    const auto word = [this] { return theme_json::read(read(folder() + "themes/Mine.json"))->languages["cpp"].parts[cppWord]; };
    write(folder() + "themes/Mine.json", original);
    reopen();
    edit("Mine.json");
    // The theme decides the font, as the theme designer sees it.
    TextFont decided = m_window->textStyler()->textFont();
    decided.themesDecide = true;
    m_window->textStyler()->setTextFont(decided);
    // The labels are those of Settings.
    QCOMPARE(page()->fontList()->parentWidget()->findChild<QLabel *>()->text(), QString("Font family:"));
    QCOMPARE(page()->sizeBox()->parentWidget()->findChild<QLabel *>()->text(), QString("Font size:"));
    // What normal text has in the theme file is ticked.
    window()->showLanguage({});
    choose("Normal text");
    QVERIFY(!page()->ownFontBox()->isHidden() && !page()->ownSizeBox()->isHidden());
    QVERIFY(page()->ownFontBox()->isChecked() && page()->ownSizeBox()->isChecked());
    QVERIFY(page()->fontList()->isEnabled() && page()->sizeBox()->isEnabled());
    // Unticked, a part shows grey what normal text has, the value it gets when ticked.
    window()->showLanguage("cpp");
    choose(keywords);
    QSpinBox *size = page()->sizeBox();
    QVERIFY(!page()->ownFontBox()->isHidden() && !page()->ownFontBox()->isChecked() && !page()->ownSizeBox()->isChecked());
    QVERIFY(!page()->fontList()->isEnabled() && !size->isEnabled());
    QVERIFY(page()->fontList()->currentText().startsWith("Cascadia Mono"));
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
    QVERIFY(page()->fontList()->currentText().startsWith("Cascadia Mono"));
    QCOMPARE(size->value(), 10);
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), shownSize);
    // Ticked writes the value, even one equal to that of normal text, and reading it back it stays ticked.
    window()->applyButton()->click();
    QCOMPARE(word().font, std::optional(QString("Cascadia Mono")));
    QCOMPARE(word().size, std::optional(10));
    reopen();
    edit("Mine.json");
    window()->showLanguage("cpp");
    choose(keywords);
    QVERIFY(page()->ownFontBox()->isChecked() && page()->ownSizeBox()->isChecked());
    // A size of its own counts at once.
    size = page()->sizeBox();  // that of the window opened again
    size->selectAll();
    QTest::keyClicks(size, "36");
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 36);
    // Unticked, they are not in the file: the theme is again exactly as it came.
    page()->ownFontBox()->click();
    page()->ownSizeBox()->click();
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), styled(SCI_STYLEGETSIZE, STYLE_DEFAULT));
    window()->applyButton()->click();
    QCOMPARE(withoutVersion(read(folder() + "themes/Mine.json")), withoutVersion(original));
}

void TestThemeEditor::aFontThatIsMissing()
{
    write(folder() + "themes/Mine.json", read(":/data/editor-themes/chrono-light.json").replace("\"font\": \"Cascadia Mono\"", "\"font\": \"No Such Font\""));
    reopen();
    edit("Mine.json");
    window()->showLanguage({});
    choose("Normal text");
    QCOMPARE(page()->fontList()->currentText(), QString("No Such Font (not on this computer)"));
    QCOMPARE(page()->fontList()->findText("Same as normal text"), -1);
    page()->boldBox()->click();
    window()->applyButton()->click();
    const PartValues normal = theme_json::read(read(folder() + "themes/Mine.json"))->general.at("Default Style");
    QCOMPARE(normal.font, std::optional(QString("No Such Font")));
    QCOMPARE(normal.style, std::optional(1));
}

void TestThemeEditor::theTabsShowTheEditedTheme()
{
    const int inUse = styled(SCI_STYLEGETBACK, STYLE_DEFAULT);
    QCOMPARE(window()->themeList()->currentText(), QString("Chrono Light (in use now)"));
    edit("Monokai.json");
    const int edited = styled(SCI_STYLEGETBACK, STYLE_DEFAULT);
    QVERIFY(edited != inUse);
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("chrono-light.json"));
    // Another theme in use, and dark: the tabs go on with the one that is edited, and the page Theme says so.
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ThemeChoicePage *>();
    QVERIFY(!themes->editorNote()->isHidden());
    m_window->textStyler()->setModeThemes({"Zenburn.json", "Bespin.json"});
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), edited);
    QCOMPARE(window()->themeList()->itemText(window()->themeList()->findData("Zenburn.json")), QString("Zenburn (in use now)"));
    QCOMPARE(window()->themeList()->currentText(), QString("Monokai"));
    m_window->textStyler()->showDark(true);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), edited);
    window()->close();
    QTRY_VERIFY(window() == nullptr);
    QVERIFY(themes->editorNote()->isHidden());
    const QColor bespin = *text_themes::load("Bespin.json").global("Default Style")->background;
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), bespin.red() | bespin.green() << 8 | bespin.blue() << 16);
}

void TestThemeEditor::anotherThemeToEdit()
{
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    answer("Cancel", [this] { edit("Monokai.json"); });
    QCOMPARE(window()->themeList()->currentText(), QString("Chrono Light (in use now)"));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    answer("Discard", [this] { edit("Monokai.json"); });
    QCOMPARE(window()->themeList()->currentText(), QString("Monokai"));
    QCOMPARE(heading(), keywords);  // the same part, of this theme
    QVERIFY(page()->textColor()->color() != QColor(Qt::red));
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
    choose(page()->textColor(), Qt::red);
    answer("Save", [this] { edit("chrono-light.json"); });
    QCOMPARE(text_themes::load("Monokai.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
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
    const QByteArray own = read(folder() + "themes/chrono-light.json");
    const QString text = answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    QVERIFY(text.contains("Chrono Light"));
    QVERIFY(text.contains("keywords and extensions"));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
    QCOMPARE(read(folder() + "themes/chrono-light.json"), own);  // until Save
    answer("Discard", [this] { window()->close(); });
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    m_preferences->openThemeEditor();
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
}

void TestThemeEditor::aThemeOfTheUserHasNoDefault()
{
    write(folder() + "themes/Mine.json", read(":/data/editor-themes/Monokai.json"));
    reopen();
    edit("Mine.json");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
    window()->applyButton()->click();
    QVERIFY(read(folder() + "themes/Mine.json") != read(":/data/editor-themes/Monokai.json"));
}

void TestThemeEditor::aDamagedFileIsNotWrittenOver()
{
    const QByteArray damaged = read(":/data/editor-themes/chrono-light.json").left(5000);
    write(folder() + "themes/chrono-light.json", damaged);
    reopen();
    QVERIFY(!page()->damagedNote()->isHidden());
    QCOMPARE(page()->damagedNote()->text(), "This theme file is damaged: " + shownPath(settings_folder::folder() + "themes/chrono-light.json"));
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
    QCOMPARE(read(folder() + "themes/chrono-light.json"), damaged);
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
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
    // A color that is off there gives every style that of normal text.
    page()->allStylesBoxes()[0]->setChecked(true);
    if (page()->textColor()->isOn())
        page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), styled(SCI_STYLEGETFORE, STYLE_DEFAULT));
    QCOMPARE(styled(SCI_STYLEGETFORE, STYLE_DEFAULT), 0);
    window()->showLanguage("cpp");
    choose("Comments");
    QVERIFY(!page()->textColor()->isOn());
    QCOMPARE(page()->textColor()->button()->text(), QString("#000000"));  // the grey button too
    window()->showLanguage({});
    choose("One value for all styles");
    page()->allStylesBoxes()[0]->setChecked(false);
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
    QVERIFY(page()->textColor()->box()->isEnabled());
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

void TestThemeEditor::normalTextGoesOnWhereABoxIsOff()
{
    const auto back = [this](int style) { return styled(SCI_STYLEGETBACK, style); };
    constexpr int number = 4;
    constexpr int preprocessor = 9;
    constexpr int yellow = 0x00FFFF;
    constexpr int white = 0xFFFFFF;
    QCOMPARE(back(STYLE_DEFAULT), white);
    QCOMPARE(back(preprocessor), white);
    // Ticked, with the color that normal text has now.
    choose("Numbers");
    page()->backgroundColor()->box()->click();
    choose(keywords);
    choose(page()->backgroundColor(), Qt::red);
    window()->showLanguage({});
    choose("Normal text");
    choose(page()->backgroundColor(), Qt::yellow);
    QCOMPARE(back(preprocessor), yellow);  // its box is off
    QCOMPARE(back(number), white);
    QCOMPARE(back(cppWord), red);
    window()->applyButton()->click();
    // In every language, and nothing else came into the file.
    QCOMPARE(text_themes::load("chrono-light.json").lexer("python")->styles[0].background.value_or(Qt::yellow), QColor(Qt::yellow));
    const LayeredTheme own = *theme_json::read(read(folder() + "themes/chrono-light.json"));
    QCOMPARE(own.general.size(), std::size_t(1));
    QCOMPARE(own.languages.size(), std::size_t(1));
    QCOMPARE(own.languages.at("cpp").parts.size(), std::size_t(2));
    choose(page()->backgroundColor(), Qt::white);
    QCOMPARE(back(preprocessor), white);
    QCOMPARE(back(cppWord), red);
}

QTEST_MAIN(TestThemeEditor)
#include "test_theme_editor.moc"
