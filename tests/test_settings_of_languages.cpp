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
#include "documents/encoding_detection.h"
#include "documents/file_commands.h"
#include "documents/text_styler.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/theme.h"
#include "documents/language_menu.h"
#include "documents/languages.h"
#include "settings_pages/languages_page.h"
#include "settings_pages/opening_page.h"
#include "shared/sections_window/c_search_field.h"
#include "shared/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>
#include <SciLexer.h>

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QLabel>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <deque>
#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_of_languages.cpp 0.1.60

// --- Version history ----------------------------------------------------
// v0.1.60: The page Edit theme is gone
// v0.1.57: The sub-sections Styles and File types
// v0.1.56: Initial release

using namespace chrono_text;

class TestSettingsOfLanguages : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void thePagesStandAfterSearch();
    void allOfPrintingIsGrey();
    void aLanguageSwitchedOffLeavesTheMenuOnly();
    void aLetterWithoutLanguagesDisappears();
    void oneListWithoutLetters();
    void allAndNone();
    void theKeyOfALanguageSwitchedOffWorks();
    void theListWorksWithTheKeyboard();
    void theSearchShowsTheLanguage();
    void theBackslashInSql();
    void everythingIsKeptForTheNextStart();
    void discardAndRestoreDefaults();
    void aReloadKeepsItsPlace_data();
    void aReloadKeepsItsPlace();
    void aReloadOfAShorterText();

private:
    void startProgram();
    void endProgram();
    LanguagesPage *page()
    {
        m_preferences->open();
        return m_preferences->window()->findChild<LanguagesPage *>();
    }
    void applySettings() { m_preferences->window()->applyButton()->click(); }
    QMenu *menu() const { return m_window->languageMenuItems()->menu(); }
    static QStringList texts(const QMenu *menu);
    static QListWidgetItem *item(const LanguagesPage *page, const QString &language);
    FileCommands *files() const { return m_window->fileCommands(); }
    QString path(const QString &name) const { return m_folder->filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestSettingsOfLanguages::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestSettingsOfLanguages::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestSettingsOfLanguages::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestSettingsOfLanguages::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(path("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), path("backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    files()->setAsker([](QWidget *, const Question &) { return Answer::Yes; });
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
}

void TestSettingsOfLanguages::endProgram()
{
    if (m_preferences != nullptr && m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    setProgramScale(100);
}

QStringList TestSettingsOfLanguages::texts(const QMenu *menu)
{
    QStringList texts;
    for (const QAction *action : menu->actions())
        texts << (action->isSeparator() ? QString("|") : action->text());
    return texts;
}

QListWidgetItem *TestSettingsOfLanguages::item(const LanguagesPage *page, const QString &language)
{
    for (int row = 0; row < page->languageList()->count(); ++row) {
        if (page->languageList()->item(row)->data(Qt::UserRole).toString() == language)
            return page->languageList()->item(row);
    }
    return nullptr;
}

void TestSettingsOfLanguages::write(const QString &name, const QByteArray &bytes) const
{
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}

void TestSettingsOfLanguages::thePagesStandAfterSearch()
{
    const LanguagesPage *languages = page();
    const CSettingsWindow *window = m_preferences->window();
    QCOMPARE(window->section(23)->title(), QString("Search"));
    QCOMPARE(window->section(24)->title(), QString("Languages"));
    QCOMPARE(window->section(25)->title(), QString("Printing"));
    QCOMPARE(window->section(26)->title(), QString("Keyboard shortcuts"));
    QCOMPARE(languages->languageList()->count(), static_cast<int>(languages::all().size()));
    for (int row = 0; row < languages->languageList()->count(); ++row)
        QCOMPARE(languages->languageList()->item(row)->checkState(), Qt::Checked);
    QVERIFY(!languages->languageList()->item(0)->flags().testFlag(Qt::ItemIsEnabled));  // Normal Text stays
    QVERIFY(languages->compactBox()->isChecked());
    QVERIFY(languages->backslashBox()->isChecked());
}

void TestSettingsOfLanguages::allOfPrintingIsGrey()
{
    m_preferences->open();
    const CSettingsSection *printing = m_preferences->window()->section(25);
    QVERIFY(!printing->canRestoreDefaults());
    for (const QWidget *control : printing->findChildren<QWidget *>()) {
        if (control->focusPolicy() != Qt::NoFocus && control->window() == m_preferences->window())  // not the open list of a dropdown
            QVERIFY(!control->isEnabledTo(printing));
    }
    QStringList headings;
    for (int group = 0; group < printing->groupCount(); ++group)
        headings << printing->groupHeading(group)->text();
    QCOMPARE(headings, QStringList({"Pages", "Colors", "Margins", "Header", "Footer", "Variables for the header and the footer"}));
}

void TestSettingsOfLanguages::aLanguageSwitchedOffLeavesTheMenuOnly()
{
    QAction *python = m_window->languageMenuItems()->action("python");
    auto *letter = menu()->actions()[17]->menu();
    QCOMPARE(letter->title(), QString("P"));
    QVERIFY(letter->actions().contains(python));
    const QStringList before = texts(letter);
    item(page(), "python")->setCheckState(Qt::Unchecked);
    QVERIFY(!letter->actions().contains(python));
    QCOMPARE(letter->actions().size(), before.size() - 1);
    // A file is still recognised and coloured.
    write("a.py", "def f(): pass");
    const Document *document = files()->openPath(path("a.py"));
    QCOMPARE(document->language(), QString("python"));
    document->textArea()->send(SCI_COLOURISE, 0, -1);
    QCOMPARE(document->textArea()->send(SCI_GETSTYLEAT, 0), SCE_P_WORD);
    item(page(), "python")->setCheckState(Qt::Checked);
    QCOMPARE(texts(letter), before);
}

void TestSettingsOfLanguages::aLetterWithoutLanguagesDisappears()
{
    const QStringList before = texts(menu());
    LanguagesPage *languages = page();
    for (const char *language : {"visualprolog", "vb", "vhdl"})
        item(languages, language)->setCheckState(Qt::Unchecked);
    QCOMPARE(texts(menu()), before);
    item(languages, "verilog")->setCheckState(Qt::Unchecked);
    item(languages, "yaml")->setCheckState(Qt::Unchecked);
    QStringList after = before;
    after.removeOne("V");
    after.removeOne("YAML");
    QCOMPARE(texts(menu()), after);
    languages->restoreDefaults();
    QCOMPARE(texts(menu()), before);
}

void TestSettingsOfLanguages::oneListWithoutLetters()
{
    const QStringList compact = texts(menu());
    LanguagesPage *languages = page();
    item(languages, "actionscript")->setCheckState(Qt::Unchecked);
    languages->compactBox()->setChecked(false);
    const QStringList all = texts(menu());
    QCOMPARE(all.size(), static_cast<qsizetype>(languages::all().size()) - 1 + 4);  // two lines and the User Defined Languages
    QCOMPARE(all.mid(0, 5), QStringList({"None (Normal Text)", "|", "Ada", "ASN.1", "ASP"}));
    QCOMPARE(all.mid(all.size() - 5), QStringList({"XML", "YAML", "|", "User Defined Language", "User-Defined"}));
    // The marks stay right, and the items work.
    m_window->languageMenuItems()->action("sql")->trigger();
    QCOMPARE(m_window->documentTabs()->current()->language(), QString("sql"));
    QVERIFY(m_window->languageMenuItems()->action("sql")->isChecked());
    // Higher than the screen: one column that scrolls, down to the last item.
    menu()->popup(QPoint(0, 0));
    QTRY_VERIFY(menu()->isVisible());
    QVERIFY(menu()->height() <= menu()->screen()->geometry().height());
    QCOMPARE(menu()->actionGeometry(menu()->actions().constFirst()).left(), menu()->actionGeometry(m_window->languageMenuItems()->action("yaml")).left());
    QTest::keyClick(menu(), Qt::Key_End);
    QAction *last = menu()->actions()[menu()->actions().size() - 2];  // the last one that can be chosen
    QTRY_VERIFY(menu()->rect().contains(menu()->actionGeometry(last)));
    menu()->close();
    languages->restoreDefaults();
    QCOMPARE(texts(menu()), compact);
}

void TestSettingsOfLanguages::allAndNone()
{
    LanguagesPage *languages = page();
    const QStringList before = texts(menu());
    languages->noneButton()->click();
    QCOMPARE(texts(menu()), QStringList({"None (Normal Text)", "|", "|", "User Defined Language", "User-Defined"}));
    QCOMPARE(languages->languageList()->item(0)->checkState(), Qt::Checked);
    languages->allButton()->click();
    QCOMPARE(texts(menu()), before);
    QVERIFY(!languages->hasChanges());
}

void TestSettingsOfLanguages::theKeyOfALanguageSwitchedOffWorks()
{
    m_window->languageMenuItems()->action("sql")->setShortcut(QKeySequence("Ctrl+Alt+Q"));
    item(page(), "sql")->setCheckState(Qt::Unchecked);
    m_preferences->window()->closeWithoutAsking();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    QTest::keyClick(m_window->textArea(), Qt::Key_Q, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(m_window->documentTabs()->current()->language(), QString("sql"));
}

void TestSettingsOfLanguages::theListWorksWithTheKeyboard()
{
    LanguagesPage *languages = page();
    QListWidget *list = languages->languageList();
    m_preferences->window()->setCurrentSection(24);
    QCOMPARE(list->currentRow(), 1);
    QTest::keyClick(list, Qt::Key_Space);
    QCOMPARE(list->item(1)->checkState(), Qt::Unchecked);
    QTest::keyClicks(list, "pyth");  // goes to the language that starts so
    QCOMPARE(list->currentItem()->text(), QString("Python"));
    QTest::qWait(QApplication::keyboardInputInterval() + 100);
    QTest::keyClick(list, Qt::Key_Space);
    QCOMPARE(m_window->languageSettings().hidden, QStringList({"actionscript", "python"}));
}

void TestSettingsOfLanguages::theSearchShowsTheLanguage()
{
    LanguagesPage *languages = page();
    m_preferences->window()->setCurrentSection(24);
    QCoreApplication::processEvents();
    const QListWidget *list = languages->languageList();
    const QListWidgetItem *yaml = item(languages, "yaml");
    QVERIFY(!list->viewport()->rect().contains(list->visualItemRect(yaml)));
    QTest::keyClicks(m_preferences->window()->searchField(), "yaml");
    m_preferences->window()->setCurrentSection(24);
    QVERIFY(list->viewport()->rect().contains(list->visualItemRect(yaml)));
}

void TestSettingsOfLanguages::theBackslashInSql()
{
    write("a.sql", "select 'a\\' from b");
    const ScintillaEditBase *area = files()->openPath(path("a.sql"))->textArea();
    const auto styleOfFrom = [area] {
        area->send(SCI_COLOURISE, 0, -1);
        return area->send(SCI_GETSTYLEAT, 13);
    };
    QCOMPARE(styleOfFrom(), SCE_SQL_CHARACTER);  // the string goes on
    page()->backslashBox()->setChecked(false);
    QCOMPARE(styleOfFrom(), SCE_SQL_WORD);
    m_appearance->setTheme(Theme::Dark);
    m_window->textStyler()->showDark(true);
    QCOMPARE(styleOfFrom(), SCE_SQL_WORD);
}

void TestSettingsOfLanguages::everythingIsKeptForTheNextStart()
{
    LanguagesPage *languages = page();
    item(languages, "xml")->setCheckState(Qt::Unchecked);
    item(languages, "c")->setCheckState(Qt::Unchecked);
    languages->compactBox()->setChecked(false);
    languages->backslashBox()->setChecked(false);
    applySettings();
    startProgram();
    QCOMPARE(m_window->languageSettings().hidden, QStringList({"c", "xml"}));
    QVERIFY(!texts(menu()).contains("XML"));
    QVERIFY(texts(menu()).contains("C++"));
    languages = page();
    QCOMPARE(item(languages, "xml")->checkState(), Qt::Unchecked);
    QVERIFY(!languages->compactBox()->isChecked() && !languages->backslashBox()->isChecked() && !languages->hasChanges());
    // What a person can break by hand in the settings file.
    m_settings->setValue("languages/hidden", QStringList({"normal", "nonsense", "ada"}));
    startProgram();
    QCOMPARE(m_window->languageSettings().hidden, QStringList({"ada"}));
}

void TestSettingsOfLanguages::discardAndRestoreDefaults()
{
    LanguagesPage *languages = page();
    item(languages, "xml")->setCheckState(Qt::Unchecked);
    languages->compactBox()->setChecked(false);
    QVERIFY(m_preferences->window()->hasChanges());
    languages->revert();
    QVERIFY(m_window->languageSettings() == LanguageSettings());
    QCOMPARE(item(languages, "xml")->checkState(), Qt::Checked);
    QVERIFY(!m_preferences->window()->hasChanges());
    languages->noneButton()->click();
    languages->backslashBox()->setChecked(false);
    languages->restoreDefaults();
    QVERIFY(m_window->languageSettings() == LanguageSettings());
}

void TestSettingsOfLanguages::aReloadKeepsItsPlace_data()
{
    QTest::addColumn<int>("way");
    QTest::newRow("after Yes") << 0;
    QTest::newRow("without asking") << 1;
    QTest::newRow("Reload from Disk") << 2;
}

void TestSettingsOfLanguages::aReloadKeepsItsPlace()
{
    QFETCH(int, way);
    QByteArray text;
    for (int line = 0; line < 300; ++line)
        text += "line " + QByteArray::number(line) + "\n";
    write("log.txt", text);
    const Document *document = files()->openPath(path("log.txt"));
    const ScintillaEditBase *area = document->textArea();
    QCoreApplication::processEvents();
    area->send(SCI_SETSEL, area->send(SCI_POSITIONFROMLINE, 120) + 2, area->send(SCI_POSITIONFROMLINE, 120) + 4);
    area->send(SCI_SETFIRSTVISIBLELINE, 110);
    if (way == 1) {
        FileSettings settings;
        settings.reloadsWithoutAsking = true;
        files()->setSettings(settings);
    }
    write("log.txt", "a longer first " + text + "more\n");
    way == 2 ? files()->reloadFromDisk(m_window->documentTabs()->current()) : files()->checkCurrentOnDisk();
    QTRY_COMPARE(area->send(SCI_GETFIRSTVISIBLELINE), 110);
    QCOMPARE(area->send(SCI_LINEFROMPOSITION, area->send(SCI_GETCURRENTPOS)), 120);
    QCOMPARE(area->send(SCI_GETCOLUMN, area->send(SCI_GETCURRENTPOS)), 4);
    QCOMPARE(area->send(SCI_GETCOLUMN, area->send(SCI_GETANCHOR)), 2);
    QVERIFY(!document->isUnsaved());
}

void TestSettingsOfLanguages::aReloadOfAShorterText()
{
    write("log.txt", QByteArray("a long line\n").repeated(200));
    const ScintillaEditBase *area = files()->openPath(path("log.txt"))->textArea();
    QCoreApplication::processEvents();
    area->send(SCI_GOTOPOS, area->send(SCI_POSITIONFROMLINE, 150) + 8);
    write("log.txt", "one\ntwo");
    files()->checkCurrentOnDisk();
    QCoreApplication::processEvents();
    QCOMPARE(area->send(SCI_GETCURRENTPOS), 7);
    QCOMPARE(area->send(SCI_GETFIRSTVISIBLELINE), 0);
    // "Go to the last line" wins.
    FileSettings settings;
    settings.goesToLastLine = true;
    files()->setSettings(settings);
    write("log.txt", QByteArray("a long line\n").repeated(200) + "end");
    files()->checkCurrentOnDisk();
    QTest::qWait(50);
    QCOMPARE(area->send(SCI_LINEFROMPOSITION, area->send(SCI_GETCURRENTPOS)), 200);
    QVERIFY(area->send(SCI_GETFIRSTVISIBLELINE) + area->send(SCI_LINESONSCREEN) >= 200);
}

QTEST_MAIN(TestSettingsOfLanguages)
#include "test_settings_of_languages.moc"

