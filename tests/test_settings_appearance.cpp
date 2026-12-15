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

#include "appearance_section.h"
#include "application_setup.h"
#include "documents/document_tabs.h"
#include "documents/text_styler.h"
#include "documents/text_theme.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "shared/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_appearance.cpp 0.0.33

// --- Version history ----------------------------------------------------
// v0.0.33: Localization stands right under General
// v0.0.32: Initial release

using chrono_text::AppearanceSection;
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
    void theListsHoldEveryTheme();
    void aChoiceColoursEveryTabAtOnceAndRevertPutsItBack();
    void theChoiceForTheOtherModeWaitsForThatMode();
    void restoreDefaultsChoosesTheDefaultThemes();
    void theThemesAreKeptForTheNextStart();
    void aThemeFileThatIsGoneOrBrokenGivesTheDefault();
    void aThemeLeavesNothingBehindInTheNext();

private:
    void startProgram();
    void endProgram();
    QString ownThemes() const;
    void writeTheme(const QString &name, const QByteArray &text) const;
    AppearanceSection *section() const { return qobject_cast<AppearanceSection *>(m_preferences->window()->section(2)); }
    Scintilla::sptr_t background() const { return m_window->textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT); }
    void choose(QComboBox *list, const QString &name) const;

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
    QCOMPARE(m_preferences->window()->section(1)->title(), QString("Localization"));
    QCOMPARE(m_preferences->window()->section(2)->title(), QString("Appearance"));
    QCOMPARE(m_preferences->window()->section(3)->title(), QString("Keyboard shortcuts"));
    QCOMPARE(section()->groupCount(), 2);
    QCOMPARE(section()->groupHeading(0)->text(), QString("Editor colors in light mode"));
    QCOMPARE(section()->groupHeading(1)->text(), QString("Editor colors in dark mode"));
}

void TestSettingsAppearance::theListsHoldEveryTheme()
{
    QCOMPARE(section()->lightList()->count(), 23);
    QCOMPARE(section()->darkList()->count(), 23);
    QCOMPARE(section()->lightList()->itemText(0), QString("Default"));
    QCOMPARE(section()->lightList()->currentText(), QString("Default"));
    QCOMPARE(section()->darkList()->currentText(), QString("DarkModeDefault"));
    QVERIFY(section()->lightList()->findText("Solarized-light") > 0);
    // The user's own, also one that replaces a shipped one, once.
    writeTheme("My own.xml", "<x/>");
    writeTheme("Zenburn.xml", "<x/>");
    const QStringList names = text_themes::names();
    QCOMPARE(names.size(), 24);
    QVERIFY(names.contains("My own.xml"));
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
    QCOMPARE(section()->lightList()->currentText(), QString("Default"));
    QVERIFY(!section()->hasChanges());
}

void TestSettingsAppearance::theChoiceForTheOtherModeWaitsForThatMode()
{
    choose(section()->darkList(), "Obsidian");
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
    m_window->textStyler()->showDark(true);
    QCOMPARE(background(), colour(0x29, 0x31, 0x34));
    m_window->textStyler()->showDark(false);
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
}

void TestSettingsAppearance::restoreDefaultsChoosesTheDefaultThemes()
{
    choose(section()->lightList(), "Zenburn");
    choose(section()->darkList(), "Zenburn");
    section()->save();
    section()->restoreDefaults();
    QCOMPARE(section()->lightList()->currentText(), QString("Default"));
    QCOMPARE(section()->darkList()->currentText(), QString("DarkModeDefault"));
    QCOMPARE(background(), colour(0xFF, 0xFF, 0xFF));
    QVERIFY(section()->hasChanges());
}

void TestSettingsAppearance::theThemesAreKeptForTheNextStart()
{
    choose(section()->lightList(), "Obsidian");
    choose(section()->darkList(), "Zenburn");
    m_preferences->window()->applyButton()->click();
    startProgram();
    QCOMPARE(background(), colour(0x29, 0x31, 0x34));
    QCOMPARE(section()->lightList()->currentText(), QString("Obsidian"));
    QCOMPARE(section()->darkList()->currentText(), QString("Zenburn"));
    QVERIFY(!section()->hasChanges());
}

void TestSettingsAppearance::aThemeFileThatIsGoneOrBrokenGivesTheDefault()
{
    m_settings->setValue("editor/light-mode-colors", "gone.xml");
    m_settings->setValue("editor/dark-mode-colors", "broken.xml");
    writeTheme("broken.xml", "<NotATheme");
    startProgram();
    QCOMPARE(section()->lightList()->currentText(), QString("Default"));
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
    writeTheme("Small.xml", "<T><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"102030\" bgColor=\"A0B0C0\"/></GlobalStyles></T>");
    ScintillaEditBase *area = m_window->textArea();
    m_window->textStyler()->setTheme("Small.xml");
    const auto caret = area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET);
    const auto line = area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK);
    const auto size = area->send(SCI_STYLEGETSIZE, STYLE_DEFAULT);
    QCOMPARE(background(), colour(0xA0, 0xB0, 0xC0));
    m_window->textStyler()->setTheme("Obsidian.xml");
    QVERIFY(area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK) != line);
    m_window->textStyler()->setTheme("Small.xml");
    QCOMPARE(area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET), caret);
    QCOMPARE(area->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK), line);
    QCOMPARE(area->send(SCI_STYLEGETSIZE, STYLE_DEFAULT), size);
}

QTEST_MAIN(TestSettingsAppearance)
#include "test_settings_appearance.moc"
