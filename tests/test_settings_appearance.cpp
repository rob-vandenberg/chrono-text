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

#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings_pages/caret_page.h"
#include "settings_pages/theme_choice_page.h"
#include "settings_pages/margins_page.h"
#include "chrono/sections_window/c_scale_slider.h"
#include "chrono/sections_window/pages/c_general_section.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSlider>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTranslator>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_appearance.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.3.177: The two default themes name Cascadia Mono
// v1.2.174: The font is free on Windows too
// v1.2.172: Also runs on Windows
// v1.2.160: Files with clear names and places
// v1.2.158: The title of the group with the font
// v1.2.155: The themes are JSON files, and each mode has its own list
// v1.0.139: Localization is called Regional Formats
// v1.0.137: The standard text area scaling is +1
// v1.0.133: Uses the Chrono C++ library; Localization is section 24, after the Multi-instance page
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.122: Text area scaling has the same slider as User-interface scaling
// v0.2.121: Text area scaling: one level for every tab, the zoom commands, the next start, Export and Import
// v0.2.117: Localization stands between Search and Languages
// v0.2.101: The color of selected text is chosen in the Theme Editor
// v0.2.94: Mark all occurrences works
// v0.2.87: The other view works
// v0.2.81: Distraction free works
// v0.2.80: Word wrap, the signs to fold and Special characters work
// v0.2.73: Find in Files
// v0.2.71: The page Highlighting works
// v0.2.70: The margin marks work
// v0.1.60: The page Edit theme is gone
// v0.1.59: The clearer names in Settings
// v0.1.57: The sub-sections Styles and File types
// v0.1.43: Restore Defaults on a grey page
// v0.0.42: The fields of a group start at the same place
// v0.0.40: The sub-sections of Appearance and what they change in the text area
// v0.0.33: Localization stands right under General
// v0.0.32: Initial release

using chrono_text::CaretLook;
using chrono_text::CaretPage;
using chrono_text::ThemeChoicePage;
using chrono_text::MarginsPage;
namespace text_scaling = chrono_text::text_scaling;
namespace text_themes = chrono_text::text_themes;

namespace {

// Scintilla's blue-green-red.
Scintilla::sptr_t colour(int red, int green, int blue)
{
    return red | (green << 8) | (blue << 16);
}

} // namespace

class TestSettingsAppearance : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theSectionsStandInTheirOrder();
    void theTitleOfTheFontFollowsTheLanguageAndIsFound();
    void theListsHoldEveryTheme();
    void aChoiceColoursEveryTabAtOnceAndRevertPutsItBack();
    void theChoiceForTheOtherModeWaitsForThatMode();
    void restoreDefaultsChoosesTheDefaultThemes();
    void theThemesAreKeptForTheNextStart();
    void aThemeFileThatIsGoneOrBrokenGivesTheDefault();
    void aThemeLeavesNothingBehindInTheNext();
    void selectedTextCanHaveItsOwnColor();
    void theCaretFollowsItsSettings();
    void theCurrentLineFollowsItsSettings();
    void theFrameOfTheCurrentLineIsDrawnWithItsWidth();
    void theOldChoiceOfTheCurrentLineIsKept();
    void theLineNumbersAreAsWideAsTheyNeed();
    void theVerticalEdgeFollowsItsColumns();
    void theSpaceAroundTheText();
    void everyTabAndEveryNewTabHasTheLook();
    void theLookIsKeptDiscardedAndRestored();
    void keptValuesOutOfTheirLimitsAreTheDefaults();
    void greySettingsChangeAndKeepNothing();
    void theWheelScrollsThePage();
    void theFieldsOfAGroupStartAtTheSamePlace();
    void theScalingIsOneLevelForEveryTab();
    void theZoomCommandsMoveTheLevel();
    void theLevelIsKeptForTheNextStartAndGoesWithExportAndImport();

private:
    void startProgram();
    void endProgram();
    QString ownThemes() const;
    void writeTheme(const QString &name, const QByteArray &text) const;
    ThemeChoicePage *section() const { return qobject_cast<ThemeChoicePage *>(m_preferences->window()->section(2)); }
    Scintilla::sptr_t background() const { return m_window->textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT); }
    void choose(QComboBox *list, const QString &name) const;
    CaretPage *caretPage() const { return qobject_cast<CaretPage *>(m_preferences->window()->section(3)); }
    MarginsPage *marginsPage() const { return qobject_cast<MarginsPage *>(m_preferences->window()->section(4)); }
    Scintilla::sptr_t ask(unsigned int message, Scintilla::uptr_t number = 0) const { return m_window->textArea()->send(message, number); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<chrono_text::Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<chrono_text::Preferences> m_preferences;
};

void TestSettingsAppearance::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);  // never the user's own themes
    setUpApplication();
}

void TestSettingsAppearance::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(QDir().mkpath(ownThemes()));
    startProgram();
}

void TestSettingsAppearance::cleanup()
{
    endProgram();
    QDir(ownThemes()).removeRecursively();
    m_folder.reset();
}

QString TestSettingsAppearance::ownThemes() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/chrono-text/themes";
}

void TestSettingsAppearance::writeTheme(const QString &name, const QByteArray &text) const
{
    QFile file(ownThemes() + '/' + name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text);
}

void TestSettingsAppearance::theScalingIsOneLevelForEveryTab()
{
    const auto zooms = [this] {
        QList<Scintilla::sptr_t> each;
        for (const chrono_text::Document *document : m_window->documentTabs()->documents())
            each.append(document->textArea()->send(SCI_GETZOOM));
        return each;
    };
    CScaleSlider *scaling = section()->scalingSlider();
    // The same slider as User-interface scaling, on the page General.
    auto *general = m_preferences->window()->findChild<CGeneralSection *>();
    QVERIFY(general != nullptr);
    QVERIFY(qobject_cast<CScaleSlider *>(general->scaleSlider()->parentWidget()) != nullptr);
    QCOMPARE(general->scaleSlider()->metaObject(), scaling->slider()->metaObject());
    QCOMPARE(scaling->slider()->tickPosition(), QSlider::TicksAbove);
    QCOMPARE(scaling->slider()->minimum(), -9);
    QCOMPARE(scaling->slider()->maximum(), 9);
    QCOMPARE(scaling->valueLabel()->text(), QString("+1 points"));
    m_window->actionFor(Command::New)->trigger();
    scaling->slider()->setValue(2);
    QCOMPARE(scaling->valueLabel()->text(), QString("+2 points"));
    QCOMPARE(zooms(), (QList<Scintilla::sptr_t>{2, 2}));
    QVERIFY(section()->hasChanges());
    scaling->slider()->setValue(-3);
    QCOMPARE(scaling->valueLabel()->text(), QString::fromUtf8("\u22123 points"));
    QCOMPARE(zooms(), (QList<Scintilla::sptr_t>{-3, -3}));
    section()->revert();
    QCOMPARE(scaling->slider()->value(), 1);
    QCOMPARE(zooms(), (QList<Scintilla::sptr_t>{1, 1}));
    QVERIFY(!section()->hasChanges());
    scaling->slider()->setValue(2);
    section()->save();
    QCOMPARE(text_scaling::kept(*m_settings), 2);
    // A new tab has it at once.
    m_window->actionFor(Command::New)->trigger();
    QCOMPARE(zooms(), (QList<Scintilla::sptr_t>{2, 2, 2}));
    section()->restoreDefaults();
    QCOMPARE(scaling->slider()->value(), 1);
    QCOMPARE(zooms(), (QList<Scintilla::sptr_t>{1, 1, 1}));
}

void TestSettingsAppearance::theZoomCommandsMoveTheLevel()
{
    CScaleSlider *scaling = section()->scalingSlider();
    m_window->actionFor(Command::New)->trigger();
    ScintillaEditBase *other = m_window->documentTabs()->documents().front()->textArea();
    for (int step = 0; step < 12; ++step)
        m_window->actionFor(Command::ZoomIn)->trigger();
    QCOMPARE(m_window->textArea()->send(SCI_GETZOOM), Scintilla::sptr_t(9));
    QCOMPARE(other->send(SCI_GETZOOM), Scintilla::sptr_t(9));
    QCOMPARE(scaling->slider()->value(), 9);
    QCOMPARE(text_scaling::kept(*m_settings), 9);
    QVERIFY(!section()->hasChanges());
    m_window->actionFor(Command::ZoomOut)->trigger();
    QCOMPARE(scaling->slider()->value(), 8);
    m_window->actionFor(Command::RestoreDefaultZoom)->trigger();
    QCOMPARE(scaling->slider()->value(), 1);
    QCOMPARE(other->send(SCI_GETZOOM), Scintilla::sptr_t(1));
    for (int step = 0; step < 12; ++step)
        m_window->actionFor(Command::ZoomOut)->trigger();
    QCOMPARE(scaling->slider()->value(), -9);
    // A text area that zooms itself, as with Ctrl and the mouse wheel.
    other->send(SCI_ZOOMIN);
    QCOMPARE(m_window->textArea()->send(SCI_GETZOOM), Scintilla::sptr_t(-8));
    QCOMPARE(scaling->slider()->value(), -8);
    QCOMPARE(text_scaling::kept(*m_settings), -8);
}

void TestSettingsAppearance::theLevelIsKeptForTheNextStartAndGoesWithExportAndImport()
{
    m_window->actionFor(Command::ZoomIn)->trigger();
    m_window->actionFor(Command::ZoomIn)->trigger();
    startProgram();
    QCOMPARE(m_window->textArea()->send(SCI_GETZOOM), Scintilla::sptr_t(3));
    QCOMPARE(section()->scalingSlider()->slider()->value(), 3);
    QSettings exported(m_folder->filePath("exported.conf"), QSettings::IniFormat);
    section()->write(exported);
    QCOMPARE(text_scaling::kept(exported), 3);
    QSettings imported(m_folder->filePath("imported.conf"), QSettings::IniFormat);
    text_scaling::keep(imported, -4);
    section()->load(imported);
    QCOMPARE(m_window->textArea()->send(SCI_GETZOOM), Scintilla::sptr_t(-4));
    QVERIFY(section()->hasChanges());
    // A level beyond the limits, or no number, is the standard level, +1.
    for (const QVariant &wrong : {QVariant(12), QVariant("big")}) {
        imported.setValue("text-area/scaling", wrong);
        section()->load(imported);
        QCOMPARE(section()->scalingSlider()->slider()->value(), 1);
    }
}

void TestSettingsAppearance::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_settings->setValue("appearance/theme", "light");
    m_appearance = std::make_unique<chrono_text::Appearance>(*m_settings, chrono_text::Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<chrono_text::Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    m_preferences->open();
}

void TestSettingsAppearance::endProgram()
{
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
}

void TestSettingsAppearance::choose(QComboBox *list, const QString &name) const
{
    const int index = list->findText(name);
    QVERIFY2(index >= 0, qPrintable(name));
    list->setCurrentIndex(index);
    emit list->activated(index);
}

void TestSettingsAppearance::theSectionsStandInTheirOrder()
{
    QCOMPARE(m_preferences->window()->section(0)->title(), QString("General"));
    QCOMPARE(m_preferences->window()->section(1)->title(), QString("Text area"));
    QCOMPARE(m_preferences->window()->section(25)->title(), QString("Regional Formats"));
    const QStringList pages{"Theme", "Caret and lines", "Margins", "Highlighting", "Special characters", "Editing"};
    for (int page = 0; page < pages.size(); ++page)
        QCOMPARE(m_preferences->window()->section(2 + page)->title(), pages[page]);
    // Appearance itself has no page.
    m_preferences->window()->setCurrentSection(1);
    QCOMPARE(m_preferences->window()->currentSection(), 2);
    QCOMPARE(section()->groupCount(), 6);
    QCOMPARE(section()->groupHeading(0)->text(), QString("Theme in light mode"));
    QCOMPARE(section()->groupHeading(1)->text(), QString("Theme in dark mode"));
    QCOMPARE(section()->groupHeading(2)->text(), QString("Theme in high-contrast light"));
    QCOMPARE(section()->groupHeading(3)->text(), QString("Theme in high-contrast dark"));
    QCOMPARE(section()->groupHeading(4)->text(), QString("Text area font"));
    QCOMPARE(section()->groupHeading(5)->text(), QString("Text area scaling"));
}

void TestSettingsAppearance::theTitleOfTheFontFollowsTheLanguageAndIsFound()
{
    class OneTitle : public QTranslator
    {
    public:
        bool isEmpty() const override { return false; }
        QString translate(const char *context, const char *source, const char *, int) const override
        {
            return qstrcmp(context, "Settings") == 0 && qstrcmp(source, "Text area font") == 0 ? QString("Lettertype") : QString();
        }
    };
    m_preferences->window()->searchField()->setText("Text area font");
    QCOMPARE(m_preferences->window()->currentSection(), 2);
    QCOMPARE(section()->groupHeading(4)->text().remove(QRegularExpression("<[^>]*>")), QString("Text area font"));
    m_preferences->window()->searchField()->clear();
    OneTitle oneTitle;
    QVERIFY(QCoreApplication::installTranslator(&oneTitle));
    QCoreApplication::processEvents();
    QCOMPARE(section()->groupHeading(4)->text(), QString("Lettertype"));
    QCoreApplication::removeTranslator(&oneTitle);
    QCoreApplication::processEvents();
    QCOMPARE(section()->groupHeading(4)->text(), QString("Text area font"));
}

void TestSettingsAppearance::theListsHoldEveryTheme()
{
    // Each mode has the themes made for it.
    QCOMPARE(section()->lightList()->count(), 7);
    QCOMPARE(section()->darkList()->count(), 20);
    // High contrast has the dark ones, its own first.
    QCOMPARE(section()->highContrastDarkList()->count(), 20);
    QCOMPARE(section()->highContrastDarkList()->itemText(0), QString("Chrono High Contrast"));
    QCOMPARE(section()->highContrastDarkList()->currentText(), QString("Chrono High Contrast"));
    QVERIFY(section()->highContrastDarkList()->findText("Obsidian") > 0);
    QVERIFY(section()->highContrastDarkList()->findText("Solarized-light") < 0);
    QCOMPARE(section()->highContrastLightList()->count(), 7);
    QCOMPARE(section()->highContrastLightList()->itemText(0), QString("Chrono High Contrast Light"));
    QCOMPARE(section()->highContrastLightList()->currentText(), QString("Chrono High Contrast Light"));
    QVERIFY(section()->highContrastLightList()->findText("Obsidian") < 0);
    QCOMPARE(section()->lightList()->itemText(0), QString("Chrono Light"));
    QCOMPARE(section()->lightList()->currentText(), QString("Chrono Light"));
    QCOMPARE(section()->darkList()->currentText(), QString("Chrono Dark"));
    QVERIFY(section()->lightList()->findText("Solarized-light") > 0);
    // The user's own, also one that replaces a shipped one, once.
    writeTheme("My own.json", "{}");
    writeTheme("Zenburn.json", "{}");
    const QStringList names = text_themes::names();
    QCOMPARE(names.size(), 28);
    QVERIFY(names.contains("My own.json"));
}

void TestSettingsAppearance::aChoiceColoursEveryTabAtOnceAndRevertPutsItBack()
{
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
    m_window->actionFor(Command::New)->trigger();
    choose(section()->lightList(), "Solarized-light");
    const auto chosen = background();
    QVERIFY(chosen != colour(0xFF, 0xFF, 0xFF));
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents().front());
    QCOMPARE(background(), chosen);
    QVERIFY(section()->hasChanges());
    QVERIFY(m_preferences->window()->applyButton()->isEnabled());
    section()->revert();
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
    QCOMPARE(section()->lightList()->currentText(), QString("Chrono Light"));
    QVERIFY(!section()->hasChanges());
}

void TestSettingsAppearance::theChoiceForTheOtherModeWaitsForThatMode()
{
    choose(section()->darkList(), "Obsidian");
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
    m_window->textStyler()->showDark(true);
    QCOMPARE(background(), colour(0x29, 0x31, 0x34));
    // High contrast has a choice of its own.
    m_window->textStyler()->showMode(chrono_text::TextMode::HighContrastDark);
    QCOMPARE(background(), colour(0, 0, 0));
    choose(section()->highContrastDarkList(), "Obsidian");
    QCOMPARE(background(), colour(0x29, 0x31, 0x34));
    section()->save();
    QCOMPARE(m_settings->value("editor/high-contrast-dark-colors").toString(), QString("Obsidian.json"));
    choose(section()->highContrastDarkList(), "Zenburn");
    section()->revert();
    QCOMPARE(section()->highContrastDarkList()->currentText(), QString("Obsidian"));
    section()->restoreDefaults();
    QCOMPARE(background(), colour(0, 0, 0));
    m_window->textStyler()->showDark(false);
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
}

void TestSettingsAppearance::restoreDefaultsChoosesTheDefaultThemes()
{
    choose(section()->lightList(), "khaki");
    choose(section()->darkList(), "Zenburn");
    section()->save();
    section()->restoreDefaults();
    QCOMPARE(section()->lightList()->currentText(), QString("Chrono Light"));
    QCOMPARE(section()->darkList()->currentText(), QString("Chrono Dark"));
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
    QVERIFY(section()->hasChanges());
}

void TestSettingsAppearance::theThemesAreKeptForTheNextStart()
{
    choose(section()->lightList(), "Solarized-light");
    const auto chosen = background();
    choose(section()->darkList(), "Zenburn");
    m_preferences->window()->applyButton()->click();
    startProgram();
    QCOMPARE(background(), chosen);
    QCOMPARE(section()->lightList()->currentText(), QString("Solarized-light"));
    QCOMPARE(section()->darkList()->currentText(), QString("Zenburn"));
    QVERIFY(!section()->hasChanges());
}

void TestSettingsAppearance::aThemeFileThatIsGoneOrBrokenGivesTheDefault()
{
    m_settings->setValue("editor/light-mode-colors", "gone.json");
    m_settings->setValue("editor/dark-mode-colors", "broken.json");
    writeTheme("broken.json", "{\"editor-theme\"");
    startProgram();
    QCOMPARE(section()->lightList()->currentText(), QString("Chrono Light"));
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
    m_window->textStyler()->showDark(true);
    const auto dark = background();
    m_window->textStyler()->setTheme(text_themes::darkDefault);
    QCOMPARE(dark, background());
    QVERIFY(dark != colour(0xFF, 0xFF, 0xFF));
}

void TestSettingsAppearance::aThemeLeavesNothingBehindInTheNext()
{
    // A theme of the user's own that names only two colours.
    writeTheme("Small.json", "{\"editor-theme\": {\"theme\": \"light\", \"general\": {\"Normal text\": {\"text\": \"#102030\", \"background\": \"#A0B0C0\"}}}}");
    ScintillaEditBase *area = m_window->textArea();
    m_window->textStyler()->setTheme("Small.json");
    const auto caret = area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET);
    const auto line = area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK);
    const auto size = area->send(SCI_STYLEGETSIZE, STYLE_DEFAULT);
    QCOMPARE(background(), colour(0xA0, 0xB0, 0xC0));
    m_window->textStyler()->setTheme("Obsidian.json");
    QVERIFY(area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK) != line);
    m_window->textStyler()->setTheme("Small.json");
    QCOMPARE(area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET), caret);
    QCOMPARE(area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK), line);
    QCOMPARE(area->send(SCI_STYLEGETSIZE, STYLE_DEFAULT), size);
}

void TestSettingsAppearance::selectedTextCanHaveItsOwnColor()
{
    const auto isOwn = [this] { return ask(SCI_GETELEMENTISSET, SC_ELEMENT_SELECTION_TEXT) != 0; };
    QVERIFY(!isOwn());
    const auto choose = [this](bool isOn) {
        chrono_text::TextLook look = m_window->textStyler()->look();
        look.hasOwnSelectionColor = isOn;
        m_window->textStyler()->setLook(look);
    };
    choose(true);
    QVERIFY(isOwn());
    QCOMPARE(ask(SCI_GETELEMENTCOLOUR, SC_ELEMENT_SELECTION_TEXT) & 0xFFFFFF, colour(0, 0, 0));
    m_window->textStyler()->showDark(true);  // a theme keeps the look
    QVERIFY(isOwn());
    choose(false);
    QVERIFY(!isOwn());
}

void TestSettingsAppearance::theCaretFollowsItsSettings()
{
    QCOMPARE(ask(SCI_GETCARETWIDTH), 1);
    QCOMPARE(ask(SCI_GETCARETPERIOD), 600);
    for (const int width : {0, 2, 3}) {
        caretPage()->shapeList()->setCurrentIndex(width);
        QCOMPARE(ask(SCI_GETCARETWIDTH), width);
        QCOMPARE(ask(SCI_GETCARETSTYLE), CARETSTYLE_LINE);
    }
    caretPage()->shapeList()->setCurrentIndex(CaretLook::Block);
    QCOMPARE(ask(SCI_GETCARETSTYLE), CARETSTYLE_BLOCK);
    caretPage()->shapeList()->setCurrentIndex(CaretLook::BlockAfter);
    QCOMPARE(ask(SCI_GETCARETSTYLE), CARETSTYLE_BLOCK | CARETSTYLE_BLOCK_AFTER);
    caretPage()->blinkRateBox()->setValue(250);
    QCOMPARE(ask(SCI_GETCARETPERIOD), 250);
    caretPage()->blinkBox()->click();
    QCOMPARE(ask(SCI_GETCARETPERIOD), 0);
    QVERIFY(!caretPage()->blinkRateBox()->isEnabled());
    caretPage()->blinkBox()->click();
    QCOMPARE(ask(SCI_GETCARETPERIOD), 250);
}

void TestSettingsAppearance::theCurrentLineFollowsItsSettings()
{
    QCOMPARE(ask(SCI_GETCARETLINEVISIBLE), 1);
    QVERIFY(caretPage()->lineBox()->isChecked());
    // A theme without a frame: there is nothing that has this width.
    QVERIFY(!caretPage()->frameWidthBox()->isEnabled());
    m_window->textStyler()->showMode(chrono_text::TextMode::HighContrastDark);
    QVERIFY(caretPage()->frameWidthBox()->isEnabled());
    caretPage()->lineBox()->click();
    QVERIFY(!caretPage()->frameWidthBox()->isEnabled());
    QCOMPARE(ask(SCI_GETCARETLINEVISIBLE), 0);
    m_window->textStyler()->showDark(true);  // also with another theme
    QCOMPARE(ask(SCI_GETCARETLINEVISIBLE), 0);
    caretPage()->lineBox()->click();
    QCOMPARE(ask(SCI_GETCARETLINEVISIBLE), 1);
    QVERIFY(!caretPage()->frameWidthBox()->isEnabled());
}

void TestSettingsAppearance::theFrameOfTheCurrentLineIsDrawnWithItsWidth()
{
    m_window->textStyler()->showMode(chrono_text::TextMode::HighContrastDark);
    ScintillaEditBase *area = m_window->textArea();
    area->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("one\ntwo\nthree"));
    area->send(SCI_GOTOLINE, 1);
    area->send(SCI_SETCARETLINEVISIBLEALWAYS, 1);
    const QColor frame = *m_window->textStyler()->theme().borderOf("Current line background colour");
    const auto rowsInFrame = [&] {
        const QImage picture = area->viewport()->grab().toImage();
        const int height = ask(SCI_TEXTHEIGHT, 1);
        int rows = 0;
        while (rows < height && picture.pixelColor(picture.width() / 2, int((height + rows) * picture.devicePixelRatio())) == frame)
            ++rows;
        return rows;
    };
    QCOMPARE(rowsInFrame(), 1);
    caretPage()->frameWidthBox()->setValue(3);
    QCOMPARE(rowsInFrame(), 3);
    caretPage()->lineBox()->click();
    QCOMPARE(rowsInFrame(), 0);
}

void TestSettingsAppearance::theOldChoiceOfTheCurrentLineIsKept()
{
    for (const auto &[old, isOn] : {std::pair(0, false), std::pair(1, true), std::pair(2, true)}) {
        QSettings settings(QDir(m_settings->fileName() + ".old").path(), QSettings::IniFormat);
        settings.setValue("editor/current-line", old);
        QCOMPARE(chrono_text::keptTextLook(&settings).caret.highlightsLine, isOn);
    }
}

void TestSettingsAppearance::theLineNumbersAreAsWideAsTheyNeed()
{
    ScintillaEditBase *area = m_window->textArea();
    const auto widthFor = [area](int digits) {
        return digits * area->send(SCI_TEXTWIDTH, STYLE_LINENUMBER, reinterpret_cast<Scintilla::sptr_t>("8")) + 8;
    };
    const auto width = [this] { return ask(SCI_GETMARGINWIDTHN, 0); };
    QCOMPARE(width(), widthFor(3));
    marginsPage()->widthChoice()->button(1)->click();
    QCOMPARE(width(), widthFor(4));
    const QByteArray lines(123456, '\n');
    area->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(lines.constData()));
    QCOMPARE(width(), widthFor(6));
    marginsPage()->widthChoice()->button(0)->click();
    QCOMPARE(width(), widthFor(3));
    area->send(SCI_SETFIRSTVISIBLELINE, 12000);
    area->repaint();
    QCOMPARE(width(), widthFor(5));
    area->send(SCI_SETZOOM, 10);  // the digits grow with the text
    QCOMPARE(width(), widthFor(5));
    area->send(SCI_SETZOOM, 0);
    marginsPage()->lineNumbersBox()->click();
    QCOMPARE(width(), 0);
    QVERIFY(!marginsPage()->widthChoice()->button(0)->isEnabled());
    area->send(SCI_SETFIRSTVISIBLELINE, 0);
    area->repaint();
    QCOMPARE(width(), 0);
    marginsPage()->lineNumbersBox()->click();
    QCOMPARE(width(), widthFor(3));
}

void TestSettingsAppearance::theVerticalEdgeFollowsItsColumns()
{
    QCOMPARE(ask(SCI_GETEDGEMODE), EDGE_NONE);
    QVERIFY(!marginsPage()->beyondEdgeBox()->isEnabled());
    QTest::keyClicks(marginsPage()->edgeField(), "80x -120 80 0");  // only digits and spaces can be typed
    QCOMPARE(marginsPage()->edgeField()->text(), QString("80 120 80 0"));
    QCOMPARE(ask(SCI_GETEDGEMODE), EDGE_MULTILINE);
    QCOMPARE(ask(SCI_GETMULTIEDGECOLUMN, 0), 80);
    QCOMPARE(ask(SCI_GETMULTIEDGECOLUMN, 1), 120);
    QCOMPARE(ask(SCI_GETMULTIEDGECOLUMN, 2), -1);
    marginsPage()->beyondEdgeBox()->click();
    QCOMPARE(ask(SCI_GETEDGEMODE), EDGE_BACKGROUND);
    QCOMPARE(ask(SCI_GETEDGECOLUMN), 80);
    QCOMPARE(ask(SCI_GETEDGECOLOUR), colour(0xD3, 0xD3, 0xD3));  // Chrono Light's
    marginsPage()->edgeField()->clear();
    QCOMPARE(ask(SCI_GETEDGEMODE), EDGE_NONE);
}

void TestSettingsAppearance::theSpaceAroundTheText()
{
    QWidget *area = m_window->textArea();
    QCOMPARE(area->pos(), QPoint(2, 2));
    QCOMPARE(ask(SCI_GETMARGINLEFT), 0);
    marginsPage()->leftBox()->setValue(12);
    marginsPage()->rightBox()->setValue(7);
    marginsPage()->borderBox()->setValue(20);
    QCOMPARE(ask(SCI_GETMARGINLEFT), 12);
    QCOMPARE(ask(SCI_GETMARGINRIGHT), 7);
    QTRY_COMPARE(area->pos(), QPoint(20, 20));
    QCOMPARE(area->width(), area->parentWidget()->width() - 40);
}

void TestSettingsAppearance::everyTabAndEveryNewTabHasTheLook()
{
    m_window->actionFor(Command::New)->trigger();
    marginsPage()->edgeField()->setText("50");
    caretPage()->blinkRateBox()->setValue(1000);
    m_window->actionFor(Command::New)->trigger();
    QCOMPARE(m_window->documentTabs()->count(), 3);
    for (chrono_text::Document *document : m_window->documentTabs()->documents()) {
        m_window->documentTabs()->setCurrent(document);
        QCOMPARE(ask(SCI_GETMULTIEDGECOLUMN, 0), 50);
        QCOMPARE(ask(SCI_GETCARETPERIOD), 1000);
    }
}

void TestSettingsAppearance::theLookIsKeptDiscardedAndRestored()
{
    const auto changeAll = [this] {
        caretPage()->shapeList()->setCurrentIndex(CaretLook::Block);
        caretPage()->lineBox()->click();
        caretPage()->frameWidthBox()->setValue(3);
        marginsPage()->lineNumbersBox()->click();
        marginsPage()->edgeField()->setText("72");
        marginsPage()->borderBox()->setValue(0);
    };
    const chrono_text::TextLook defaults;
    QPushButton *apply = m_preferences->window()->applyButton();
    QVERIFY(!apply->isEnabled());
    changeAll();
    QVERIFY(apply->isEnabled());
    const chrono_text::TextLook changed = m_window->textStyler()->look();
    for (int page = 3; page <= 5; ++page)  // Discard
        m_preferences->window()->section(page)->revert();
    QVERIFY(m_window->textStyler()->look() == defaults);
    QVERIFY(!apply->isEnabled());
    changeAll();
    apply->click();
    QVERIFY(!apply->isEnabled());
    startProgram();
    QVERIFY(m_window->textStyler()->look() == changed);
    QCOMPARE(ask(SCI_GETMARGINWIDTHN, 0), 0);
    QCOMPARE(m_window->textStyler()->look().caret.frameWidth, 3);
    QCOMPARE(marginsPage()->edgeField()->text(), QString("72"));
    QVERIFY(!m_preferences->window()->hasChanges());
    caretPage()->restoreDefaults();  // the open page only
    QVERIFY(m_window->textStyler()->look().caret == defaults.caret);
    QVERIFY(m_window->textStyler()->look().margins == changed.margins);
    QVERIFY(m_preferences->window()->hasChanges());
}

void TestSettingsAppearance::keptValuesOutOfTheirLimitsAreTheDefaults()
{
    m_settings->setValue("editor/caret-shape", 99);
    m_settings->setValue("editor/caret-blink-rate", "quick");
    m_settings->setValue("editor/current-line", -1);
    m_settings->setValue("editor/border", 5000);
    m_settings->setValue("editor/edge-columns", "80 many 99999999999");
    startProgram();
    const chrono_text::TextLook look = m_window->textStyler()->look();
    QVERIFY(look.caret == CaretLook());
    QCOMPARE(look.margins.border, 2);
    QCOMPARE(ask(SCI_GETMULTIEDGECOLUMN, 0), 80);
    QCOMPARE(ask(SCI_GETMULTIEDGECOLUMN, 1), -1);
}

void TestSettingsAppearance::greySettingsChangeAndKeepNothing()
{
    const auto greyBoxes = [this](int page) {
        QStringList grey;
        for (const QAbstractButton *button : m_preferences->window()->section(page)->findChildren<QAbstractButton *>()) {
            if (!button->isEnabled())
                grey << button->text();
        }
        return grey;
    };
    QCOMPARE(greyBoxes(2), QStringList("Only monospaced"));  // the default theme sets the font
    QCOMPARE(greyBoxes(3), QStringList());
    QCOMPARE(greyBoxes(4).size(), 1);   // the background beyond an edge there is not
    QCOMPARE(greyBoxes(5), QStringList());
    QCOMPARE(greyBoxes(6), QStringList());
    m_preferences->window()->setCurrentSection(4);
    QVERIFY(m_preferences->window()->restoreDefaultsButton()->isEnabled());
    marginsPage()->borderBox()->setValue(0);
    m_preferences->window()->applyButton()->click();
}

void TestSettingsAppearance::theWheelScrollsThePage()
{
    m_preferences->window()->setCurrentSection(4);
    QSpinBox *border = marginsPage()->borderBox();
    const auto turn = [border] {
        const QPointF middle(border->rect().center());
        QWheelEvent wheel(middle, border->mapToGlobal(middle), {}, QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(border, &wheel);
    };
    QVERIFY(!border->hasFocus());
    turn();
    QCOMPARE(border->value(), 2);
}

void TestSettingsAppearance::theFieldsOfAGroupStartAtTheSamePlace()
{
    // A language with a long word for one of the labels.
    class LongWord : public QTranslator
    {
    public:
        bool isEmpty() const override { return false; }
        QString translate(const char *context, const char *source, const char *, int) const override
        {
            return qstrcmp(context, "Settings") == 0 && qstrcmp(source, "Right:") == 0 ? QString("Rechterzijkantruimte:") : QString();
        }
    };
    const auto left = [](const QWidget *field, const QWidget *page) { return field->mapTo(page, QPoint()).x(); };
    const auto check = [this, &left] {
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        const MarginsPage *margins = marginsPage();
        QCOMPARE(left(margins->rightBox(), margins), left(margins->leftBox(), margins));
        QCOMPARE(left(margins->borderBox(), margins), left(margins->leftBox(), margins));
        QCOMPARE(margins->rightBox()->width(), margins->leftBox()->width());
        QCOMPARE(margins->borderBox()->width(), margins->leftBox()->width());
    };
    m_preferences->window()->setCurrentSection(4);
    for (const int scale : {100, 150, 200}) {
        m_appearance->setScale(scale);
        check();
    }
    m_appearance->setScale(100);
    check();
    const int before = left(marginsPage()->leftBox(), marginsPage());
    LongWord longWord;
    QVERIFY(QCoreApplication::installTranslator(&longWord));
    check();
    QVERIFY(left(marginsPage()->leftBox(), marginsPage()) > before + 50);
    QCoreApplication::removeTranslator(&longWord);
    check();
    QCOMPARE(left(marginsPage()->leftBox(), marginsPage()), before);
    m_preferences->window()->setCurrentSection(3);
    QCoreApplication::processEvents();
    QCOMPARE(left(caretPage()->shapeList(), caretPage()), left(caretPage()->blinkRateBox(), caretPage()));
}

QTEST_MAIN(TestSettingsAppearance)
#include "test_settings_appearance.moc"
