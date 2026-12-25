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

#include "chrono/dialog/c_window_blocker.h"
#include "editor_themes/theme_json.h"
#include "theme_editor_fixture.h"

#include "documents/line_spacing.h"
#include "documents/text_font.h"
#include "menu_table.h"
#include "printing/print_settings.h"
#include "printing/print_styles.h"
#include "settings/installed_fonts.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QLabel>
#include <QSpinBox>

#include <array>
#include <utility>


// --- Version ------------------------------------------------------------
// test_text_font.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language
// v1.3.179: Normal text can leave its font, size and line spacing to Preferences
// v1.3.177: The two default themes name Cascadia Mono
// v1.2.174: The tests of the font run on Windows too
// v1.2.172: Also runs on Windows
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.2.156: Our own modal in place of Qt's
// v1.2.155: The themes are JSON files
// v1.0.149: The Theme Editor greys the font of a part until it is ticked; its labels are those of Settings
// v1.0.148: Line spacing: every step changes the line, the zoom scales it, Settings greys what the theme sets
// v1.0.147: The font sizes are number fields: up raises the size, at once; a size outside 4 to 72 is the nearest
// v1.0.133: Uses the Chrono C++ library
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.119: Tests for the fixed widths of the font lists and the new list of sizes
// v0.2.117: The theme of the last test is made without warnings
// v0.2.116: Cascadia Mono at first, steps of 5, the font group works at once
// v0.2.115: Initial release

// The size list of the Theme Editor, the line height, and Font family, Font size and Line height in Preferences › Text area › Theme.

class TestTextFont : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void init() { start(); }
    void cleanup() { finish(); }

    void upRaisesTheSizeAndItShowsAtOnce();
    void theLineSpacingShowsAtNormalTextOnly();
    void theLineSpacingIsAppliedSavedAndRead();
    void theZoomScalesTheLineSpacing();
    void aLineSpacingOutOfItsLimitsIsNone();
    void theGroupStartsWithItsFirstValues();
    void themesThatDecideKeepTheirOwnFont();
    void aThemeWithoutAFontTakesThatOfSettings();
    void withoutThemesEveryPartHasTheFontOfSettings();
    void theThemeEditorGreysWhatSettingsDecides();
    void paperHasTheFontOfTheScreen();
    void theValuesAreKeptExportedAndRestored();
    void theFontGroupWorksAtOnceAndCancelBringsItBack();
    void aFontOfTheThemeThatIsMissingIsThatOfSettings();
    void theFontListsHaveFixedWidths();
    void aSizeOutsideTheLimitsIsTheNearest();
    void settingsGreysWhatTheThemeSets();
    void normalTextLeavesToPreferencesWhatIsUnticked();
    void whatIsUntickedStaysSo();
    void theLineNumbersFollowNormalText();

private:
    ThemeChoicePage *settingsPage();
    void applySettings();
    int size(int style) const { return styled(SCI_STYLEGETSIZE, style); }
    QByteArray font(int style) const;
    void key(QWidget *widget, Qt::Key key) const { QTest::keyClick(widget, key); }
};

ThemeChoicePage *TestTextFont::settingsPage()
{
    if (m_preferences->window() == nullptr || !m_preferences->window()->isVisible())
        m_preferences->open();
    return m_preferences->window()->findChild<ThemeChoicePage *>();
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

void TestTextFont::upRaisesTheSizeAndItShowsAtOnce()
{
    window()->showLanguage({});
    QSpinBox *sizes = page()->sizeBox();
    QCOMPARE(sizes->value(), 10);
    QCOMPARE(sizes->minimum(), PrintSettings::leastSize);
    QCOMPARE(sizes->maximum(), PrintSettings::mostSize);
    QVERIFY(sizes->specialValueText().isEmpty());  // normal text has a size of its own
    key(sizes, Qt::Key_Up);
    QCOMPARE(sizes->value(), 11);
    QCOMPARE(size(STYLE_DEFAULT), 11);
    key(sizes, Qt::Key_Down);
    key(sizes, Qt::Key_Down);
    QCOMPARE(sizes->value(), 9);
    QCOMPARE(size(STYLE_DEFAULT), 9);
    // A typed size counts at once.
    sizes->selectAll();
    QTest::keyClicks(sizes, "17");
    QCOMPARE(size(STYLE_DEFAULT), 17);
}

void TestTextFont::theLineSpacingShowsAtNormalTextOnly()
{
    window()->showLanguage({});
    QVERIFY(page()->lineSpacingBox()->isVisibleTo(page()));
    QCOMPARE(page()->lineSpacingBox()->value(), line_spacing::least);
    QCOMPARE(page()->lineSpacingBox()->singleStep(), line_spacing::step);
    QCOMPARE(page()->lineSpacingBox()->minimum(), line_spacing::least);
    QCOMPARE(page()->lineSpacingBox()->maximum(), line_spacing::most);
    QVERIFY(page()->lineSpacingBox()->suffix().isEmpty());
    choose("Bookmark sign");
    QVERIFY(!page()->lineSpacingBox()->isVisibleTo(page()));
    window()->showLanguage("cpp");
    QVERIFY(!page()->lineSpacingBox()->isVisibleTo(page()));
}

void TestTextFont::theLineSpacingIsAppliedSavedAndRead()
{
    window()->showLanguage({});
    area()->send(SCI_SETZOOM, 0);  // the value is the number of pixels at the normal zoom
    page()->ownLineSpacingBox()->click();
    const int text = static_cast<int>(area()->send(SCI_TEXTHEIGHT));
    // Every step changes the line: by one pixel at the normal zoom.
    for (int pixels = line_spacing::least; pixels <= line_spacing::most; pixels += line_spacing::step) {
        page()->lineSpacingBox()->setValue(pixels);
        QCOMPARE(static_cast<int>(area()->send(SCI_TEXTHEIGHT)), text + pixels);
    }
    page()->lineSpacingBox()->setValue(5);
    QCOMPARE(area()->send(SCI_GETEXTRAASCENT), 2);
    QCOMPARE(area()->send(SCI_GETEXTRADESCENT), 3);  // an odd pixel below
    // Typed as it is.
    page()->lineSpacingBox()->setValue(4);
    window()->applyButton()->click();
    const QByteArray saved = read(folder() + "themes/chrono-light.json");
    QCOMPARE(theme_json::read(saved)->general.at("Default Style").lineSpacing, std::optional(4));
    QCOMPARE(text_themes::load("chrono-light.json").lineSpacing(), 4);
    reopen();
    window()->showLanguage({});
    QCOMPARE(page()->lineSpacingBox()->value(), 4);
    QCOMPARE(static_cast<int>(area()->send(SCI_TEXTHEIGHT)), text + 4);
    // Cancel brings it back.
    page()->lineSpacingBox()->setValue(line_spacing::most);
    QCOMPARE(static_cast<int>(area()->send(SCI_TEXTHEIGHT)), text + line_spacing::most);
    answer("Discard", [this] { QTest::keyClick(window(), Qt::Key_Escape); });
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(static_cast<int>(area()->send(SCI_TEXTHEIGHT)), text + 4);
}

void TestTextFont::theZoomScalesTheLineSpacing()
{
    window()->showLanguage({});
    area()->send(SCI_SETZOOM, 0);
    page()->ownLineSpacingBox()->click();
    page()->lineSpacingBox()->setValue(4);
    const auto added = [this] { return static_cast<int>(area()->send(SCI_GETEXTRAASCENT) + area()->send(SCI_GETEXTRADESCENT)); };
    QCOMPARE(added(), 4);
    // Normal text has 10 points: twice as large, twice the room; and back.
    area()->send(SCI_SETZOOM, 10);
    QCOMPARE(added(), 8);
    area()->send(SCI_SETZOOM, 5);
    QCOMPARE(added(), 6);
    area()->send(SCI_SETZOOM, -5);
    QCOMPARE(added(), 2);
    area()->send(SCI_SETZOOM, 0);
    QCOMPARE(added(), 4);
}

void TestTextFont::aLineSpacingOutOfItsLimitsIsNone()
{
    const auto read = [](const QByteArray &value) {
        const QByteArray text = "<NotepadPlus><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"000000\" bgColor=\"FFFFFF\""
                                + value + " /></GlobalStyles></NotepadPlus>";
        const std::optional<TextTheme> theme = text_themes::parse(text);
        return theme ? theme->global("Default Style")->lineSpacing : std::optional<int>(-1);
    };
    QCOMPARE(read(""), std::optional<int>());
    QCOMPARE(read(" lineSpacing=\"-1\""), std::optional<int>());
    QCOMPARE(read(" lineSpacing=\"21\""), std::optional<int>());
    QCOMPARE(read(" lineSpacing=\"x\""), std::optional<int>());
    QCOMPARE(read(" lineSpacing=\"0\""), std::optional<int>(line_spacing::least));
    QCOMPARE(read(" lineSpacing=\"20\""), std::optional<int>(line_spacing::most));
    // The line height of before is not read.
    QCOMPARE(read(" lineHeight=\"150\""), std::optional<int>());
}

void TestTextFont::theGroupStartsWithItsFirstValues()
{
    ThemeChoicePage *page = settingsPage();
    QCOMPARE(page->familyList()->currentText(), QString("Cascadia Mono"));
    QCOMPARE(page->sizeBox()->value(), 10);
    QCOMPARE(page->sizeBox()->minimum(), PrintSettings::leastSize);
    QCOMPARE(page->sizeBox()->maximum(), PrintSettings::mostSize);
    QVERIFY(page->sizeBox()->specialValueText().isEmpty());  // no "Same as normal text" here
    QCOMPARE(page->lineSpacingBox()->value(), line_spacing::least);
    QCOMPARE(page->lineSpacingBox()->singleStep(), line_spacing::step);
    QCOMPARE(page->lineSpacingBox()->minimum(), line_spacing::least);
    QCOMPARE(page->lineSpacingBox()->maximum(), line_spacing::most);
    QVERIFY(page->themesDecideBox()->isChecked());
    QCOMPARE(page->familyList()->findText("Noto Sans 950u"), -1);
    // Up raises the size, as in the Theme Editor; the default theme sets a size, so only without themes.
    page->themesDecideBox()->setChecked(false);
    key(page->sizeBox(), Qt::Key_Up);
    QCOMPARE(page->sizeBox()->value(), 11);
    QVERIFY(page->hasChanges());
}

void TestTextFont::themesThatDecideKeepTheirOwnFont()
{
    window()->closeWithoutAsking();
    const QByteArray before = font(STYLE_DEFAULT);
    ThemeChoicePage *page = settingsPage();
    page->familyList()->setCurrentIndex(page->familyList()->findText("Cascadia Mono"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    page->lineSpacingBox()->setValue(4);
    applySettings();
    // The default theme has Cascadia Mono at 10 points and no line spacing: only that comes from Settings.
    QCOMPARE(font(STYLE_DEFAULT), before);
    QCOMPARE(size(STYLE_DEFAULT), 10);
    QVERIFY(area()->send(SCI_GETEXTRADESCENT) > 0);
}

void TestTextFont::aThemeWithoutAFontTakesThatOfSettings()
{
    window()->closeWithoutAsking();
    QByteArray theme = read(":/data/editor-themes/chrono-light.json");
    theme.replace("\"font\": \"Cascadia Mono\", \"size\": 10, ", "");
    write(folder() + "themes/Plain.json", theme);
    m_window->textStyler()->readThemesAgain();
    ThemeChoicePage *page = settingsPage();
    const int plain = page->lightList()->findData("Plain.json");
    QVERIFY(plain >= 0);
    page->lightList()->setCurrentIndex(plain);
    emit page->lightList()->activated(plain);
    QCOMPARE(font(STYLE_DEFAULT), QByteArray("Cascadia Mono"));
    QCOMPARE(size(STYLE_DEFAULT), 10);
    page->familyList()->setCurrentIndex(page->familyList()->findText("Cascadia Code"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    key(page->sizeBox(), Qt::Key_Up);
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
    ThemeChoicePage *page = settingsPage();
    page->themesDecideBox()->setChecked(false);
    page->familyList()->setCurrentIndex(page->familyList()->findText("Cascadia Mono"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    page->sizeBox()->selectAll();
    QTest::keyClicks(page->sizeBox(), "14");
    page->lineSpacingBox()->setValue(3);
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
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));  // the theme file isn't changed
}

void TestTextFont::theThemeEditorGreysWhatSettingsDecides()
{
    ThemeChoicePage *settings = settingsPage();
    settings->themesDecideBox()->setChecked(false);
    applySettings();
    window()->showLanguage({});
    for (QWidget *field : std::initializer_list<QWidget *>{page()->fontList(), page()->sizeBox(), page()->lineSpacingBox()})
        QVERIFY(!field->isEnabled());
    QVERIFY(page()->boldBox()->isEnabled());
    // They show what is in use, not the values of the theme.
    QCOMPARE(page()->fontList()->currentText(), QString("Cascadia Mono"));
    window()->showLanguage("cpp");
    QCOMPARE(page()->fontList()->currentText(), QString("Cascadia Mono"));
    QCOMPARE(page()->sizeBox()->value(), 10);
    QVERIFY(!page()->fontList()->isEnabled());
    QVERIFY(!page()->sizeBox()->isEnabled());
    QVERIFY(page()->boldBox()->isEnabled());
    settings->themesDecideBox()->setChecked(true);
    applySettings();
    QVERIFY(page()->ownFontBox()->isEnabled());  // a part of a language without a font of its own: grey until ticked
    window()->showLanguage({});
    QVERIFY(page()->fontList()->isEnabled() && page()->sizeBox()->isEnabled() && page()->ownLineSpacingBox()->isEnabled());
    // The labels of the Theme Editor are those of Settings.
    for (const auto &[field, mine] : {std::pair<QWidget *, QWidget *>(settings->familyList(), page()->fontList()), std::pair<QWidget *, QWidget *>(settings->sizeBox(), page()->sizeBox()),
                                      std::pair<QWidget *, QWidget *>(settings->lineSpacingBox(), page()->lineSpacingBox())})
        QCOMPARE(mine->parentWidget()->findChild<QLabel *>()->text(), field->parentWidget()->findChild<QLabel *>()->text());
}

void TestTextFont::paperHasTheFontOfTheScreen()
{
    window()->closeWithoutAsking();
    constexpr int resolution = 72;  // a point is a dot
    QCOMPARE(PrintStyles(area(), PrintSettings::Colors::AsOnScreen, resolution).format(cppWord).font().family(), QString::fromUtf8(font(cppWord)));
    ThemeChoicePage *page = settingsPage();
    page->familyList()->setCurrentIndex(page->familyList()->findText("Cascadia Mono"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    page->themesDecideBox()->setChecked(false);
    key(page->sizeBox(), Qt::Key_Up);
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
    ThemeChoicePage *page = settingsPage();
    page->lineSpacingBox()->setValue(7);
    page->themesDecideBox()->setChecked(false);
    key(page->sizeBox(), Qt::Key_Up);
    applySettings();
    QCOMPARE(m_settings->value("editor/line-spacing").toInt(), 7);
    QCOMPARE(m_settings->value("editor/font-size").toInt(), 11);
    QCOMPARE(m_settings->value("editor/font-family").toString(), QString("Cascadia Mono"));
    QCOMPARE(m_settings->value("editor/themes-choose-font").toBool(), false);
    // Export and import.
    QSettings exported(m_folder->filePath("exported.ini"), QSettings::IniFormat);
    page->write(exported);
    QCOMPARE(exported.value("editor/line-spacing").toInt(), 7);
    exported.setValue("editor/font-size", 16);
    page->load(exported);
    QCOMPARE(page->sizeBox()->value(), 16);
    QVERIFY(!page->themesDecideBox()->isChecked());
    // With themes, the field shows the size the default theme sets.
    exported.setValue("editor/themes-choose-font", true);
    page->load(exported);
    QCOMPARE(page->sizeBox()->value(), 10);
    QVERIFY(!page->sizeBox()->isEnabled());
    QVERIFY(page->themesDecideBox()->isChecked());
    QVERIFY(page->hasChanges());
    // Values out of their limits, and a factory reset, are the first values.
    QSettings wrong(m_folder->filePath("wrong.ini"), QSettings::IniFormat);
    wrong.setValue("editor/font-size", 0);
    wrong.setValue("editor/line-spacing", line_spacing::most + 1);
    wrong.setValue("editor/font-family", "");
    QCOMPARE(text_font::kept(&wrong), TextFont());
    QSettings empty(m_folder->filePath("empty.ini"), QSettings::IniFormat);
    QCOMPARE(text_font::kept(&empty), TextFont());
    // The line height of before is not read.
    QSettings before(m_folder->filePath("before.ini"), QSettings::IniFormat);
    before.setValue("editor/line-height", 150);
    QCOMPARE(text_font::kept(&before).lineSpacing, line_spacing::least);
    page->restoreDefaults();
    QCOMPARE(page->lineSpacingBox()->value(), line_spacing::least);
    QCOMPARE(page->sizeBox()->value(), 10);
    QVERIFY(page->themesDecideBox()->isChecked());
}

void TestTextFont::theFontGroupWorksAtOnceAndCancelBringsItBack()
{
    window()->closeWithoutAsking();
    const QByteArray before = font(cppWord);
    const auto extra = area()->send(SCI_GETEXTRADESCENT);
    ThemeChoicePage *page = settingsPage();
    page->familyList()->setCurrentIndex(page->familyList()->findText("Source Code Pro"));
    emit page->familyList()->activated(page->familyList()->currentIndex());
    page->themesDecideBox()->setChecked(false);
    key(page->sizeBox(), Qt::Key_Up);
    page->lineSpacingBox()->setValue(6);
    // In the tabs at once, before Apply or OK.
    QCOMPARE(font(cppWord), QByteArray("Source Code Pro"));
    QCOMPARE(size(cppWord), 11);
    QVERIFY(area()->send(SCI_GETEXTRADESCENT) > extra);
    QVERIFY(page->hasChanges());
    // The question whether to discard the changes.
    QTimer::singleShot(0, m_preferences->window(), [] {
        QWidget *question = CWindowBlocker::current();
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
    write(folder() + "themes/Missing.json", read(":/data/editor-themes/chrono-light.json").replace("\"font\": \"Cascadia Mono\"", "\"font\": \"No Such Font\""));
    m_window->textStyler()->readThemesAgain();
    ThemeChoicePage *page = settingsPage();
    const int missing = page->lightList()->findData("Missing.json");
    QVERIFY(missing >= 0);
    page->lightList()->setCurrentIndex(missing);
    emit page->lightList()->activated(missing);
    QCOMPARE(font(STYLE_DEFAULT), QByteArray("Cascadia Mono"));
    QVERIFY(page->familyList()->isEnabled());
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

void TestTextFont::theFontListsHaveFixedWidths()
{
    const auto check = [](QComboBox *fonts) {
        fonts->window()->show();
        QVERIFY(QTest::qWaitForWindowExposed(fonts->window()));
        QCOMPARE(fonts->width(), scaledSize(180));
        fonts->showPopup();
        QTRY_VERIFY(fonts->view()->isVisible());
        QCOMPARE(fonts->view()->width(), scaledSize(300));
        fonts->hidePopup();
    };
    window()->showLanguage({});
    check(page()->fontList());
    window()->closeWithoutAsking();
    check(settingsPage()->familyList());
}

void TestTextFont::aSizeOutsideTheLimitsIsTheNearest()
{
    // Settings: one below and one above.
    QSettings below(m_folder->filePath("below.ini"), QSettings::IniFormat);
    below.setValue("editor/font-size", 2);
    QCOMPARE(text_font::kept(&below).size, PrintSettings::leastSize);
    QSettings above(m_folder->filePath("above.ini"), QSettings::IniFormat);
    above.setValue("editor/font-size", 90);
    QCOMPARE(text_font::kept(&above).size, PrintSettings::mostSize);
    // A theme: the text and the field show the same size; the theme file stays as it is.
    window()->closeWithoutAsking();
    const std::array<std::pair<const char *, int>, 2> sizes{std::pair{"2", PrintSettings::leastSize}, std::pair{"90", PrintSettings::mostSize}};
    for (const auto &[written, used] : sizes) {
        QByteArray theme = read(":/data/editor-themes/chrono-light.json");
        theme.replace("\"font\": \"Cascadia Mono\", \"size\": 10, ", QByteArray("\"font\": \"Cascadia Mono\", \"size\": ") + written + ", ");
        write(folder() + "themes/Size" + written + ".json", theme);
    }
    m_window->textStyler()->readThemesAgain();
    for (const auto &[written, used] : sizes) {
        const QString name = QStringLiteral("Size%1.json").arg(written);
        ThemeChoicePage *settings = settingsPage();
        const int index = settings->lightList()->findData(name);
        QVERIFY(index >= 0);
        settings->lightList()->setCurrentIndex(index);
        emit settings->lightList()->activated(index);
        QCOMPARE(size(STYLE_DEFAULT), used);
        applySettings();
        QVERIFY(read(folder() + "themes/" + name).contains(QByteArray("\"size\": ") + written));
    }
    for (const auto &[written, used] : sizes) {
        edit(QStringLiteral("Size%1.json").arg(written));
        window()->showLanguage({});
        QCOMPARE(page()->sizeBox()->value(), used);
    }
}

void TestTextFont::settingsGreysWhatTheThemeSets()
{
    window()->closeWithoutAsking();
    const QByteArray normal = "\"font\": \"Cascadia Mono\", \"size\": 10, ";
    QByteArray own = read(":/data/editor-themes/chrono-light.json");
    own.replace(normal, "\"font\": \"Source Code Pro\", \"size\": 12, \"lineSpacing\": 3, ");
    write(folder() + "themes/Own.json", own);
    QByteArray plain = read(":/data/editor-themes/chrono-light.json");
    plain.replace(normal, "");
    write(folder() + "themes/Plain.json", plain);
    m_window->textStyler()->readThemesAgain();
    area()->send(SCI_SETZOOM, 0);
    ThemeChoicePage *page = settingsPage();
    const auto isFree = [page](bool family, bool size, bool spacing) {
        return page->familyList()->isEnabled() == family && page->sizeBox()->isEnabled() == size && page->lineSpacingBox()->isEnabled() == spacing;
    };
    const auto shows = [page](const QString &family, int size, int spacing) {
        return page->familyList()->currentText() == family && page->sizeBox()->value() == size && page->lineSpacingBox()->value() == spacing;
    };
    const auto added = [this] { return static_cast<int>(area()->send(SCI_GETEXTRAASCENT) + area()->send(SCI_GETEXTRADESCENT)); };
    const auto useTheme = [page](const QString &name) {
        const int index = page->lightList()->findData(name);
        QVERIFY(index >= 0);
        page->lightList()->setCurrentIndex(index);
        emit page->lightList()->activated(index);
    };
    // The default theme sets its font and its size.
    QVERIFY(isFree(false, false, true));
    QVERIFY(shows("Cascadia Mono", 10, line_spacing::least));
    page->lineSpacingBox()->setValue(2);
    QCOMPARE(added(), 2);
    // A theme that sets all three: grey with its values, at once.
    useTheme("Own.json");
    QVERIFY(isFree(false, false, false));
    QVERIFY(shows("Source Code Pro", 12, 3));
    QCOMPARE(font(STYLE_DEFAULT), QByteArray("Source Code Pro"));
    QCOMPARE(size(STYLE_DEFAULT), 12);
    QCOMPARE(added(), 3);
    // Unticked, all three are free with Settings' values; ticked again, grey again.
    page->themesDecideBox()->setChecked(false);
    QVERIFY(isFree(true, true, true));
    QVERIFY(shows("Cascadia Mono", 10, 2));
    QCOMPARE(added(), 2);
    page->themesDecideBox()->setChecked(true);
    QVERIFY(isFree(false, false, false));
    QVERIFY(shows("Source Code Pro", 12, 3));
    // A theme that sets none of them: all free.
    useTheme("Plain.json");
    QVERIFY(isFree(true, true, true));
    QVERIFY(shows("Cascadia Mono", 10, 2));
    QCOMPARE(added(), 2);
}

void TestTextFont::normalTextLeavesToPreferencesWhatIsUnticked()
{
    constexpr int number = 4;  // SCE_C_NUMBER
    TextFont font;
    font.family = "Source Code Pro";
    font.size = 14;
    font.lineSpacing = 3;
    m_window->textStyler()->setTextFont(font);
    area()->send(SCI_SETZOOM, 0);
    const auto added = [this] { return static_cast<int>(area()->send(SCI_GETEXTRAASCENT) + area()->send(SCI_GETEXTRADESCENT)); };
    const auto shows = [this](const QString &family, int points, int pixels) {
        return page()->fontList()->currentText() == family && page()->sizeBox()->value() == points && page()->lineSpacingBox()->value() == pixels;
    };
    // Another part with a size of its own, that must not follow.
    choose("Numbers");
    page()->ownSizeBox()->click();
    // The theme has a font and a size, and no line spacing.
    window()->showLanguage({});
    choose("Normal text");
    QVERIFY(page()->ownFontBox()->isChecked() && page()->ownSizeBox()->isChecked() && !page()->ownLineSpacingBox()->isChecked());
    QVERIFY(page()->fontList()->isEnabled() && page()->sizeBox()->isEnabled() && !page()->lineSpacingBox()->isEnabled());
    QVERIFY(shows("Cascadia Mono", 10, 3));
    QCOMPARE(added(), 3);
    // Ticked, it starts from what was shown grey.
    page()->ownLineSpacingBox()->click();
    QVERIFY(page()->lineSpacingBox()->isEnabled());
    QVERIFY(shows("Cascadia Mono", 10, 3));
    QCOMPARE(added(), 3);
    page()->lineSpacingBox()->setValue(7);
    QCOMPARE(added(), 7);
    // Unticked, each has the value of Preferences, and so have the parts that follow normal text.
    page()->ownLineSpacingBox()->click();
    QCOMPARE(added(), 3);
    page()->ownFontBox()->click();
    QVERIFY(!page()->fontList()->isEnabled() && page()->sizeBox()->isEnabled());
    QVERIFY(shows("Source Code Pro", 10, 3));
    page()->ownSizeBox()->click();
    QVERIFY(!page()->sizeBox()->isEnabled());
    QVERIFY(shows("Source Code Pro", 14, 3));
    for (const int style : {STYLE_DEFAULT, cppWord, STYLE_LINENUMBER}) {
        QCOMPARE(this->font(style), QByteArray("Source Code Pro"));
        QCOMPARE(size(style), 14);
    }
    QCOMPARE(size(number), 10);
    // Another value in Preferences shows at once, in the grey field too.
    font.size = 16;
    m_window->textStyler()->setTextFont(font);
    QCOMPARE(page()->sizeBox()->value(), 16);
    QCOMPARE(size(cppWord), 16);
    // Normal text of one language: its boxes are off at first, and count for it alone.
    window()->showLanguage("cpp");
    choose("Normal text");
    QVERIFY(!page()->ownFontBox()->isHidden() && !page()->ownSizeBox()->isHidden());
    QVERIFY(!page()->ownLineSpacingBox()->isVisibleTo(page()));
    QVERIFY(!page()->ownFontBox()->isChecked() && !page()->ownSizeBox()->isChecked());
    page()->ownSizeBox()->click();
    QVERIFY(page()->sizeBox()->isEnabled());
    QCOMPARE(page()->sizeBox()->value(), 16);
    window()->showLanguage("python");
    choose("Normal text");
    QVERIFY(!page()->ownSizeBox()->isChecked() && !page()->ownFontBox()->isChecked());
    window()->showLanguage({});
    choose("Normal text");
    QVERIFY(!page()->ownSizeBox()->isChecked());
    // Also when Preferences has the same value as the theme had: nothing changes in the text, but the field is grey.
    page()->ownSizeBox()->click();
    QCOMPARE(page()->sizeBox()->value(), font.size);
    page()->ownSizeBox()->click();
    QVERIFY(!page()->ownSizeBox()->isChecked() && !page()->sizeBox()->isEnabled());
}

void TestTextFont::whatIsUntickedStaysSo()
{
    window()->showLanguage({});
    page()->ownFontBox()->click();
    page()->ownSizeBox()->click();
    window()->applyButton()->click();
    // The copy of a shipped theme says that they are off.
    const PartValues saved = theme_json::read(read(folder() + "themes/chrono-light.json"))->general.at("Default Style");
    QVERIFY(!saved.font && !saved.size && !saved.lineSpacing);
    QCOMPARE(saved.takenAway, static_cast<int>(PartValues::Font) | PartValues::Size);
    reopen();
    window()->showLanguage({});
    QVERIFY(!page()->ownFontBox()->isChecked() && !page()->ownSizeBox()->isChecked());
    QVERIFY(!page()->fontList()->isEnabled() && !page()->sizeBox()->isEnabled());
    // Preferences decides now.
    ThemeChoicePage *settings = settingsPage();
    QVERIFY(settings->familyList()->isEnabled() && settings->sizeBox()->isEnabled());
    settings->sizeBox()->setValue(15);
    QCOMPARE(size(cppWord), 15);
    QCOMPARE(page()->sizeBox()->value(), 15);
    // An update of the shipped theme brings another font and size: they stay off.
    LayeredTheme updated = *theme_json::read(read(":/data/editor-themes/chrono-light.json"));
    updated.general["Default Style"].font = "Roboto Mono";
    updated.general["Default Style"].size = 12;
    updated.general["Default Style"].text = QColor(Qt::blue);
    const PartValues normal = layered_theme::withChanges(updated, *theme_json::read(read(folder() + "themes/chrono-light.json"))).general.at("Default Style");
    QVERIFY(!normal.font && !normal.size);
    QCOMPARE(normal.text, std::optional(QColor(Qt::blue)));
}

void TestTextFont::theLineNumbersFollowNormalText()
{
    // "One value for all styles" never replaces the font and size of the line numbers, also not when normal text has those of Preferences.
    window()->showLanguage({});
    page()->ownFontBox()->click();
    page()->ownSizeBox()->click();
    choose("One value for all styles");
    page()->sizeBox()->setValue(22);
    page()->allStylesBoxes()[3]->setChecked(true);
    QCOMPARE(size(cppWord), 22);
    QCOMPARE(size(STYLE_LINENUMBER), 10);
}

QTEST_MAIN(TestTextFont)
#include "test_text_font.moc"
