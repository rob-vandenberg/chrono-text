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
#include "documents/text_editing.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings_pages/indentation_page.h"
#include "settings_pages/typing_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_editing.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.162: Comment: the window is called Preferences
// v1.0.133: Uses the Chrono C++ library
// v0.2.117: Localization stands between Search and Languages
// v0.2.80: Fold commands works
// v0.2.79: Auto-Completion works
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: The date and time that are inserted
// v0.2.73: Find in Files
// v0.1.60: The page Edit theme is gone
// v0.1.57: The sub-sections Styles and File types
// v0.1.54: The section Window
// v0.1.45: The section Search
// v0.1.44: The name Auto-Completion; the matched pairs
// v0.1.43: Initial release

using namespace chrono_text;

// The pages of Preferences › Editing: their settings, what is kept of them, and what is grey.
class TestSettingsEditing : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void thePagesStandUnderEditing();
    void everyTickBoxWorksInEveryTab();
    void onlySignsCanBeExtraWordCharacters();
    void theGeneralIndentation();
    void theListPerLanguage();
    void aLanguageGoesBackToTheGeneralValues();
    void theRulesAreKeptDiscardedAndRestored();
    void keptValuesThatMakeNoSenseAreTheDefaults();
    void greySettingsChangeAndKeepNothing();
    void theFieldsOfAGroupStartAtTheSamePlace();

private:
    void startProgram();
    void endProgram();
    TypingPage *typing() const { return qobject_cast<TypingPage *>(m_preferences->window()->section(8)); }
    IndentationPage *indentation() const { return qobject_cast<IndentationPage *>(m_preferences->window()->section(9)); }
    Scintilla::sptr_t ask(unsigned int message) const { return m_window->textArea()->send(message); }
    void chooseLanguage(const QString &key) const
    {
        QListWidget *list = indentation()->languageList();
        for (int row = 0; row < list->count(); ++row) {
            if (list->item(row)->data(Qt::UserRole).toString() == key) {
                list->setCurrentRow(row);
                return;
            }
        }
        QFAIL(qPrintable(key));
    }
    QString chosen() const { return indentation()->languageList()->currentItem()->text(); }
    void setLanguage(const QString &key) const { m_window->documentTabs()->current()->setLanguage(key); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestSettingsEditing::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestSettingsEditing::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestSettingsEditing::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestSettingsEditing::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    m_preferences->open();
}

void TestSettingsEditing::endProgram()
{
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    setProgramScale(100);
}

void TestSettingsEditing::thePagesStandUnderEditing()
{
    const QStringList titles{"Editing", "Typing and selecting", "Indentation", "Auto-Completion", "Compare", "Window"};
    for (int page = 0; page < titles.size(); ++page)
        QCOMPARE(m_preferences->window()->section(7 + page)->title(), titles[page]);
    m_preferences->window()->setCurrentSection(7);  // has no page of its own
    QCOMPARE(m_preferences->window()->currentSection(), 8);
    const auto headings = [this](int section) {
        QStringList all;
        for (int group = 0; group < m_preferences->window()->section(section)->groupCount(); ++group)
            all << m_preferences->window()->section(section)->groupHeading(group)->text();
        return all;
    };
    QCOMPARE(headings(8), QStringList({"Several carets", "Caret and scrolling", "Selecting and copying", "Words", "Control characters",
                                       "Select between two characters", "Fold commands", "Inserted date and time"}));
    QCOMPARE(headings(9), QStringList({"Automatic indent", "Tabs", "Per language"}));
    QCOMPARE(headings(10), QStringList({"While typing", "Close automatically"}));
    for (const QCheckBox *box : {typing()->ctrlClickBox(), typing()->columnCaretsBox(), typing()->pastLastLineBox(), typing()->wholeLineBox(), typing()->dragBox()})
        QVERIFY(box->isChecked());
    for (const QCheckBox *box : {typing()->pastLineEndBox(), typing()->rightClickBox()})
        QVERIFY(!box->isChecked());
}

void TestSettingsEditing::everyTickBoxWorksInEveryTab()
{
    m_window->actionFor(Command::New)->trigger();
    typing()->pastLineEndBox()->click();
    typing()->pastLastLineBox()->click();
    typing()->dragBox()->click();
    typing()->ctrlClickBox()->click();
    typing()->columnCaretsBox()->click();
    typing()->wholeLineBox()->click();
    typing()->rightClickBox()->click();
    typing()->wordField()->setText("-");
    m_window->actionFor(Command::New)->trigger();
    QCOMPARE(m_window->documentTabs()->count(), 3);
    for (Document *document : m_window->documentTabs()->documents()) {
        m_window->documentTabs()->setCurrent(document);
        QCOMPARE(ask(SCI_GETVIRTUALSPACEOPTIONS), SCVS_RECTANGULARSELECTION | SCVS_USERACCESSIBLE);
        QCOMPARE(ask(SCI_GETENDATLASTLINE), 1);
        QCOMPARE(ask(SCI_GETDRAGDROPENABLED), 0);
    }
    QVERIFY(m_window->textEditing()->typing() == TypingRules({false, false, true, false, false, true, false, "-"}));
}

void TestSettingsEditing::onlySignsCanBeExtraWordCharacters()
{
    typing()->wordField()->setFocus();
    QTest::keyClicks(typing()->wordField(), "-$ .");
    QCOMPARE(typing()->wordField()->text(), QString("-$."));
}

void TestSettingsEditing::theGeneralIndentation()
{
    const IndentationPage::Controls &general = indentation()->general();
    QCOMPARE(general.kind->checkedId(), 0);
    QCOMPARE(general.size->value(), 4);
    QVERIFY(!general.backspace->isChecked());
    QCOMPARE(general.size->minimum(), 1);
    QCOMPARE(general.size->maximum(), 99);
    general.kind->button(1)->click();
    general.size->setValue(3);
    general.backspace->click();
    QCOMPARE(ask(SCI_GETUSETABS), 0);
    QCOMPARE(ask(SCI_GETTABWIDTH), 3);
    QCOMPARE(ask(SCI_GETBACKSPACEUNINDENTS), 1);
    // A language that uses the general values shows them, grey.
    QCOMPARE(chosen(), QString("None (Normal Text)"));
    QVERIFY(indentation()->generalValuesBox()->isChecked());
    QCOMPARE(indentation()->ofLanguage().size->value(), 3);
    QVERIFY(!indentation()->ofLanguage().size->isEnabled());
    QVERIFY(!indentation()->ofLanguage().backspace->isEnabled());
    QVERIFY(!indentation()->ofLanguage().kind->button(0)->isEnabled());
}

void TestSettingsEditing::theListPerLanguage()
{
    chooseLanguage("python");
    QCOMPARE(chosen(), QString("Python (spaces, 4)"));
    QVERIFY(!indentation()->generalValuesBox()->isChecked());
    QCOMPARE(indentation()->ofLanguage().kind->checkedId(), 1);
    chooseLanguage("yaml");
    QCOMPARE(chosen(), QString("YAML (spaces, 4)"));
    chooseLanguage("cpp");
    QCOMPARE(chosen(), QString("C++"));
    indentation()->generalValuesBox()->click();
    QCOMPARE(chosen(), QString("C++ (tab, 4)"));  // starts as the general values
    QVERIFY(indentation()->ofLanguage().size->isEnabled());
    indentation()->ofLanguage().size->setValue(8);
    QCOMPARE(chosen(), QString("C++ (tab, 8)"));
    QCOMPARE(ask(SCI_GETTABWIDTH), 4);
    setLanguage("cpp");
    QCOMPARE(ask(SCI_GETTABWIDTH), 8);
    chooseLanguage("python");  // choosing another language changes nothing
    QCOMPARE(ask(SCI_GETTABWIDTH), 8);
    QCOMPARE(indentation()->ofLanguage().size->value(), 4);
    QCOMPARE(m_window->textEditing()->indentation().own.size(), std::size_t(3));
}

void TestSettingsEditing::aLanguageGoesBackToTheGeneralValues()
{
    setLanguage("python");
    chooseLanguage("python");
    indentation()->general().size->setValue(6);
    QCOMPARE(ask(SCI_GETTABWIDTH), 4);
    indentation()->generalValuesBox()->click();
    QCOMPARE(chosen(), QString("Python"));
    QCOMPARE(ask(SCI_GETTABWIDTH), 6);
    QCOMPARE(ask(SCI_GETUSETABS), 1);
    QCOMPARE(indentation()->ofLanguage().size->value(), 6);
    m_preferences->window()->apply();
    startProgram();  // it stays so
    setLanguage("python");
    QCOMPARE(ask(SCI_GETTABWIDTH), 6);
    chooseLanguage("python");
    indentation()->generalValuesBox()->click();  // its own values are the program's again
    QCOMPARE(chosen(), QString("Python (spaces, 4)"));
}

void TestSettingsEditing::theRulesAreKeptDiscardedAndRestored()
{
    const auto changeAll = [this] {
        typing()->wholeLineBox()->click();
        typing()->wordField()->setText("-");
        indentation()->general().size->setValue(2);
        chooseLanguage("yaml");
        indentation()->ofLanguage().size->setValue(2);
    };
    const Indentation defaults = defaultIndentation();
    QCOMPARE(defaults.own.size(), std::size_t(2));
    QPushButton *apply = m_preferences->window()->applyButton();
    QVERIFY(!apply->isEnabled());
    changeAll();
    QVERIFY(apply->isEnabled());
    const TypingRules rules = m_window->textEditing()->typing();
    const Indentation changed = m_window->textEditing()->indentation();
    typing()->revert();  // Discard
    indentation()->revert();
    QVERIFY(m_window->textEditing()->typing() == TypingRules());
    QVERIFY(m_window->textEditing()->indentation() == defaults);
    QCOMPARE(chosen(), QString("YAML (spaces, 4)"));
    QVERIFY(!apply->isEnabled());
    changeAll();
    apply->click();
    QVERIFY(!apply->isEnabled());
    startProgram();
    QVERIFY(m_window->textEditing()->typing() == rules);
    QVERIFY(m_window->textEditing()->indentation() == changed);
    QCOMPARE(ask(SCI_GETTABWIDTH), 2);
    QVERIFY(!m_preferences->window()->hasChanges());
    indentation()->restoreDefaults();  // the open page only
    QVERIFY(m_window->textEditing()->indentation() == defaults);
    QVERIFY(m_window->textEditing()->typing() == rules);
    QVERIFY(m_preferences->window()->hasChanges());
}

void TestSettingsEditing::keptValuesThatMakeNoSenseAreTheDefaults()
{
    m_settings->setValue("editor/indent", "spaces,500,true");
    m_settings->setValue("editor/indent-per-language", QStringList({"cpp=tab,8,false", "python", "=tab,3,false", "yaml=spaces,none,false"}));
    startProgram();
    const Indentation kept = m_window->textEditing()->indentation();
    QVERIFY(kept.general == Indent());
    QCOMPARE(kept.own.size(), std::size_t(1));
    QCOMPARE(kept.of("cpp").size, 8);
}

void TestSettingsEditing::greySettingsChangeAndKeepNothing()
{
    const auto greyBoxes = [this](int page) {
        const auto buttons = m_preferences->window()->section(page)->findChildren<QAbstractButton *>();
        return std::count_if(buttons.begin(), buttons.end(), [](const QAbstractButton *button) { return !button->isEnabled(); });
    };
    QCOMPARE(greyBoxes(8), 0);
    QCOMPARE(greyBoxes(9), 3);  // the values of a language that uses the general ones
    QCOMPARE(greyBoxes(10), 0);
    CSettingsSection *completion = m_preferences->window()->section(10);
    QList<const QLineEdit *> pairs;
    for (const QLineEdit *field : completion->findChildren<QLineEdit *>()) {
        if (qobject_cast<QSpinBox *>(field->parentWidget()) == nullptr)
            pairs << field;
    }
    QCOMPARE(pairs.size(), 6);
    for (const QLineEdit *field : pairs) {
        QVERIFY(field->text().isEmpty());
        QCOMPARE(field->maxLength(), 1);
    }
    QVERIFY(!completion->hasChanges());
    QPushButton *restore = m_preferences->window()->restoreDefaultsButton();
    for (const auto &[page, isUsable] : {std::pair(9, true), std::pair(10, true), std::pair(11, true), std::pair(13, true)}) {
        m_preferences->window()->setCurrentSection(page);
        QCOMPARE(restore->isEnabled(), isUsable);
    }
    typing()->dragBox()->click();
    m_preferences->window()->apply();
}

void TestSettingsEditing::theFieldsOfAGroupStartAtTheSamePlace()
{
    const auto left = [](const QWidget *field, const QWidget *page) { return field->mapTo(page, QPoint()).x(); };
    for (const int scale : {100, 150, 200}) {
        m_appearance->setScale(scale);
        m_preferences->window()->setCurrentSection(9);
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        for (const IndentationPage::Controls &controls : {indentation()->general(), indentation()->ofLanguage()})
            QCOMPARE(left(controls.kind->button(0), indentation()), left(controls.size, indentation()));
        // The matched pairs: each column under its heading.
        m_preferences->window()->setCurrentSection(10);
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        const QWidget *page = m_preferences->window()->section(10);
        QList<int> columns;
        for (const char *heading : {"Open", "Close"}) {
            for (const QLabel *label : page->findChildren<QLabel *>()) {
                if (label->text() == heading)
                    columns << left(label, page);
            }
        }
        QCOMPARE(columns.size(), 2);
        int index = 0;
        for (const QLineEdit *field : page->findChildren<QLineEdit *>()) {
            if (qobject_cast<QSpinBox *>(field->parentWidget()) == nullptr)
                QCOMPARE(left(field, page), columns[index++ % 2]);
        }
    }
}

QTEST_MAIN(TestSettingsEditing)
#include "test_settings_editing.moc"
