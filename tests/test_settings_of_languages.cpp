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
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "documents/language_menu.h"
#include "documents/languages.h"
#include "documents/text_styler.h"
#include "settings_pages/language_fields.h"
#include "settings_pages/languages_page.h"
#include "settings_pages/opening_page.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"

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
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <deque>
#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_of_languages.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.171: The section is called Programming Languages
// v1.2.156: Our own modal in place of Qt's
// v1.2.155: The themes are JSON files
// v1.0.140: The section numbers of the sections added in 0.3.128
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.117: Localization stands between Search and Languages
// v0.2.116: Your own extensions count at once
// v0.2.96: The shortcuts have a window of their own
// v0.2.91: Printing works
// v0.1.65: Markdown, Dart, Zig and F#
// v0.1.64: An extension with a dot inside
// v0.1.63: The user's own keywords and extensions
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
    void allOfPrintingWorks();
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
    void theFieldsOfALanguage();
    void theMouseOnTheTickBox();
    void everyKindHasAName();
    void ownKeywordsColorAtOnce();
    void capitalsDoNotMatter();
    void ownExtensions();
    void cancelTakesOwnExtensionsBack();
    void theSameOwnExtension();
    void whatTheUserTypes();
    void restoreDefaultsAsksForTheWords();
    void theSearchFindsTheFields();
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
    static void choose(LanguagesPage *page, const QString &language);
    static int styleAt(const Document *document, int position);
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
    QCOMPARE(window->section(24)->title(), QString("Search"));
    QCOMPARE(window->section(25)->title(), QString("Regional Formats"));
    QCOMPARE(window->section(26)->title(), QString("Programming Languages"));
    QCOMPARE(window->section(27)->title(), QString("Printing"));
    QCOMPARE(window->sectionCount(), 28);
    QCOMPARE(languages->languageList()->count(), static_cast<int>(languages::all().size()));
    for (int row = 1; row < languages->languageList()->count(); ++row)
        QCOMPARE(languages->languageList()->item(row)->checkState(), Qt::Checked);
    QVERIFY(!languages->languageList()->item(0)->data(Qt::CheckStateRole).isValid());  // Normal Text stays: nothing to switch
    QVERIFY(languages->compactBox()->isChecked());
    QVERIFY(languages->backslashBox()->isChecked());
}

void TestSettingsOfLanguages::allOfPrintingWorks()
{
    m_preferences->open();
    const CSettingsSection *printing = m_preferences->window()->section(27);
    QVERIFY(printing->canRestoreDefaults());
    for (const QWidget *control : printing->findChildren<QWidget *>()) {
        if (control->focusPolicy() != Qt::NoFocus && control->window() == m_preferences->window())  // not the open list of a dropdown
            QVERIFY(control->isEnabledTo(printing));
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
    QCOMPARE(all.mid(all.size() - 6), QStringList({"XML", "YAML", "Zig", "|", "User Defined Language", "User-Defined"}));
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
    m_preferences->window()->setCurrentSection(26);
    QCOMPARE(list->currentRow(), 0);  // of the current tab
    list->setCurrentRow(1);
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
    m_preferences->window()->setCurrentSection(26);
    QCoreApplication::processEvents();
    const QListWidget *list = languages->languageList();
    const QListWidgetItem *yaml = item(languages, "yaml");
    QVERIFY(!list->viewport()->rect().contains(list->visualItemRect(yaml)));
    QTest::keyClicks(m_preferences->window()->searchField(), "yaml");
    m_preferences->window()->setCurrentSection(26);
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

void TestSettingsOfLanguages::choose(LanguagesPage *page, const QString &language)
{
    page->languageList()->setCurrentItem(item(page, language));
}

int TestSettingsOfLanguages::styleAt(const Document *document, int position)
{
    document->textArea()->send(SCI_COLOURISE, 0, -1);
    return static_cast<int>(document->textArea()->send(SCI_GETSTYLEAT, static_cast<Scintilla::uptr_t>(position)));
}

void TestSettingsOfLanguages::theFieldsOfALanguage()
{
    write("a.cpp", "int a;");
    files()->openPath(path("a.cpp"));
    // It opens at the language of the current tab.
    LanguagesPage *languages = page();
    m_preferences->window()->setCurrentSection(26);
    const LanguageFields *fields = languages->fields();
    QCOMPARE(languages->languageList()->currentItem()->text(), QString("C++"));
    QCOMPARE(languages->groupHeading(1)->text(), QString("C++"));
    QVERIFY(fields->extensionsField()->text().split(' ').contains("cpp"));
    QVERIFY(fields->extensionsField()->isReadOnly());
    QCOMPARE(fields->kindList()->currentText(), QString("Keywords"));
    QVERIFY(fields->keywordsField()->toPlainText().split(' ').contains("while"));
    QVERIFY(fields->keywordsField()->isReadOnly());
    QVERIFY(fields->ownKeywordsField()->toPlainText().isEmpty());
    fields->kindList()->setCurrentIndex(1);
    QVERIFY(fields->keywordsField()->toPlainText().split(' ').contains("int"));
    // Only the list scrolls, also in the smallest window.
    m_preferences->window()->resize(m_preferences->window()->minimumSize());
    QTest::qWait(50);
    QWidget *shown = languages->parentWidget();
    QVERIFY2(languages->height() <= shown->height(), qPrintable(QString("%1 in %2").arg(languages->height()).arg(shown->height())));
    // The list is at the left; the page as a whole needs no scrolling.
    QVERIFY(fields->mapTo(languages, QPoint()).x() > languages->languageList()->mapTo(languages, QPoint()).x() + languages->languageList()->width());
    // A language without lists of words has no fields for them.
    choose(languages, "diff");
    QCOMPARE(languages->groupHeading(1)->text(), QString("Diff"));
    QVERIFY(fields->ownExtensionsField()->isVisible());
    for (const QWidget *each : std::initializer_list<const QWidget *>{fields->kindList(), fields->keywordsField(), fields->ownKeywordsField()})
        QVERIFY(!each->isVisible());
    choose(languages, "normal");
    QCOMPARE(languages->groupHeading(1)->text(), QString("None (Normal Text)"));
    QVERIFY(!fields->kindList()->isVisible());
    choose(languages, "python");
    QVERIFY(fields->kindList()->isVisible());
    QVERIFY(!languages->hasChanges());
}

void TestSettingsOfLanguages::theMouseOnTheTickBox()
{
    LanguagesPage *languages = page();
    m_preferences->window()->setCurrentSection(26);
    LanguageList *list = languages->languageList();
    QListWidgetItem *ada = item(languages, "ada");
    const QPoint box = list->tickBox(ada).center();
    // The box switches and chooses nothing; the name chooses and switches nothing.
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, box);
    QCOMPARE(ada->checkState(), Qt::Unchecked);
    QCOMPARE(list->currentRow(), 0);
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, box);
    QCOMPARE(ada->checkState(), Qt::Checked);
    const QRect row = list->visualItemRect(ada);
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, QPoint(list->tickBox(ada).right() + 12, row.center().y()));
    QCOMPARE(ada->checkState(), Qt::Checked);
    QCOMPARE(list->currentItem(), ada);
    QCOMPARE(languages->groupHeading(1)->text(), ada->text());
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(0)).center());
    QCOMPARE(list->currentRow(), 0);
}

void TestSettingsOfLanguages::everyKindHasAName()
{
    LanguagesPage *languages = page();
    const QComboBox *kinds = languages->fields()->kindList();
    for (const LanguageInfo &language : languages::all()) {
        choose(languages, language.name);
        QSet<QString> names;
        for (int index = 0; index < kinds->count(); ++index) {
            QVERIFY2(!kinds->itemData(index).toStringList().isEmpty(), qPrintable(language.name));
            QVERIFY2(!names.contains(kinds->itemText(index)), qPrintable(language.name + ' ' + kinds->itemText(index)));
            names.insert(kinds->itemText(index));
        }
        // Its words can be added to; only languages whose lists color nothing have none.
        if (kinds->count() == 0)
            QVERIFY2(languages::keywords(language.name, "instre1").isEmpty() || own_words::listsOf(language.name).isEmpty(), qPrintable(language.name));
    }
    // What one part of the text has in several lists stands together.
    choose(languages, "postscript");
    QCOMPARE(kinds->count(), 1);
    QVERIFY(languages->fields()->keywordsField()->toPlainText().size() > 2500);
}

void TestSettingsOfLanguages::ownKeywordsColorAtOnce()
{
    write("a.cpp", "zork = 1;");
    write("a.html", "<zork>");
    write("a.php", "<zork>");
    const Document *page1 = files()->openPath(path("a.html"));
    const Document *page2 = files()->openPath(path("a.php"));
    const Document *document = files()->openPath(path("a.cpp"));
    QCOMPARE(styleAt(document, 0), SCE_C_IDENTIFIER);
    LanguagesPage *languages = page();
    languages->fields()->ownKeywordsField()->setPlainText("blorp\nzork");
    QCOMPARE(styleAt(document, 0), SCE_C_WORD);
    QVERIFY(languages->hasChanges());
    // Another kind has words of its own.
    languages->fields()->kindList()->setCurrentIndex(1);
    QVERIFY(languages->fields()->ownKeywordsField()->toPlainText().isEmpty());
    languages->fields()->ownKeywordsField()->setPlainText("zork");
    languages->fields()->kindList()->setCurrentIndex(0);
    QCOMPARE(languages->fields()->ownKeywordsField()->toPlainText(), QString("blorp\nzork"));
    languages->fields()->ownKeywordsField()->clear();
    QCOMPARE(styleAt(document, 0), SCE_C_WORD2);
    languages->revert();
    QCOMPARE(styleAt(document, 0), SCE_C_IDENTIFIER);
    QVERIFY(!languages->hasChanges());
    // The tags of HTML are those of PHP too.
    QCOMPARE(styleAt(page2, 1), SCE_H_TAGUNKNOWN);
    choose(languages, "html");
    languages->fields()->ownKeywordsField()->setPlainText("zork");
    QCOMPARE(styleAt(page1, 1), SCE_H_TAG);
    QCOMPARE(styleAt(page2, 1), SCE_H_TAG);
    // They come back at the next start, with every theme.
    applySettings();
    startProgram();
    QCOMPARE(styleAt(files()->openPath(path("a.html")), 1), SCE_H_TAG);
    m_window->textStyler()->setModeThemes({"Monokai.json", "Monokai.json"});
    QCOMPARE(styleAt(files()->openPath(path("a.html")), 1), SCE_H_TAG);
    languages = page();
    choose(languages, "html");
    QCOMPARE(languages->fields()->ownKeywordsField()->toPlainText(), QString("zork"));
    languages->fields()->ownKeywordsField()->clear();
    applySettings();
    startProgram();
    QVERIFY(m_window->languageSettings() == LanguageSettings());
}

void TestSettingsOfLanguages::capitalsDoNotMatter()
{
    write("a.sql", "Zork zork ZORK");
    write("a.py", "Zork zork");
    const Document *sql = files()->openPath(path("a.sql"));
    const Document *python = files()->openPath(path("a.py"));
    LanguagesPage *languages = page();
    choose(languages, "sql");
    languages->fields()->ownKeywordsField()->setPlainText("ZORK");
    for (const int place : {0, 5, 10})
        QCOMPARE(styleAt(sql, place), SCE_SQL_WORD);
    choose(languages, "python");
    languages->fields()->ownKeywordsField()->setPlainText("Zork");
    QCOMPARE(styleAt(python, 0), SCE_P_WORD);
    QCOMPARE(styleAt(python, 5), SCE_P_IDENTIFIER);
}

void TestSettingsOfLanguages::cancelTakesOwnExtensionsBack()
{
    write("a.zork", "x = 1");
    Document *document = files()->openPath(path("a.zork"));
    LanguagesPage *languages = page();
    choose(languages, "python");
    languages->fields()->ownExtensionsField()->setFocus();
    QTest::keyClicks(languages->fields()->ownExtensionsField(), "zork");
    QCOMPARE(document->language(), QString("python"));
    QVERIFY(languages::extensionsOf("python").contains("zork"));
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
    QCOMPARE(document->language(), QString("normal"));
    QVERIFY(!languages::extensionsOf("python").contains("zork"));
    QVERIFY(!m_settings->contains("languages/own-extensions"));
}

void TestSettingsOfLanguages::ownExtensions()
{
    write("a.zork", "x = 1");
    write("b.zork", "x = 1");
    write("c.py", "x = 1");
    Document *document = files()->openPath(path("a.zork"));
    Document *chosen = files()->openPath(path("b.zork"));
    Document *other = files()->openPath(path("c.py"));
    chosen->setLanguage("ruby", true);
    QCOMPARE(document->language(), QString("normal"));
    LanguagesPage *languages = page();
    choose(languages, "python");
    languages->fields()->ownExtensionsField()->setFocus();
    QTest::keyClicks(languages->fields()->ownExtensionsField(), "*.ZORK");
    // They count at once, and not for a tab whose language the user chose.
    QCOMPARE(document->language(), QString("python"));
    applySettings();
    QCOMPARE(document->language(), QString("python"));
    QCOMPARE(chosen->language(), QString("ruby"));
    QCOMPARE(other->language(), QString("python"));
    QVERIFY(languages::extensionsOf("python").contains("zork"));  // also in Open and Save As
    startProgram();
    QCOMPARE(files()->openPath(path("a.zork"))->language(), QString("python"));
    // It goes before the extension of another language.
    languages = page();
    choose(languages, "cpp");
    QTest::keyClicks(languages->fields()->ownExtensionsField(), "py");
    applySettings();
    QCOMPARE(files()->openPath(path("c.py"))->language(), QString("cpp"));
    languages->fields()->ownExtensionsField()->clear();
    QTest::keyClicks(languages->fields()->ownExtensionsField(), " ");
    applySettings();
    QCOMPARE(files()->openPath(path("c.py"))->language(), QString("python"));
    // What a person can break by hand in the settings file.
    m_settings->setValue("languages/own-extensions", QStringList({"zork", "zork nonsense", "a.b python", "blorp ruby"}));
    startProgram();
    QCOMPARE(own_words::extensionsInUse(), own_words::Extensions({{"blorp", "ruby"}}));
}

void TestSettingsOfLanguages::theSameOwnExtension()
{
    LanguagesPage *languages = page();
    m_preferences->window()->setCurrentSection(26);
    const LanguageFields *fields = languages->fields();
    choose(languages, "python");
    QTest::keyClicks(fields->ownExtensionsField(), "blorp zork");
    QVERIFY(fields->sameExtensionNote()->isHidden());
    choose(languages, "cpp");
    QTest::keyClicks(fields->ownExtensionsField(), "zork");
    QCOMPARE(fields->sameExtensionNote()->text(), QString("\"zork\" is also your own extension for Python. It counts for C++, where you added it last."));
    choose(languages, "python");
    QCOMPARE(fields->sameExtensionNote()->text(), QString("\"zork\" is also your own extension for C++. It counts for C++, where you added it last."));
    applySettings();
    write("a.zork", "x");
    QCOMPARE(files()->openPath(path("a.zork"))->language(), QString("cpp"));
    startProgram();
    QCOMPARE(files()->openPath(path("a.zork"))->language(), QString("cpp"));
}

void TestSettingsOfLanguages::whatTheUserTypes()
{
    QCOMPARE(own_words::typedExtensions("  .Foo *.bar, baz;foo  *.* ? "), QStringList({"foo", "bar", "baz"}));
    QCOMPARE(own_words::typedExtensions("html.erb .tar.gz x."), QStringList({"erb", "gz", "x"}));  // the last part counts
    LanguagesPage *languages = page();
    choose(languages, "python");
    QLineEdit *field = languages->fields()->ownExtensionsField();
    QTest::keyClicks(field, "*.Foo, .bar");
    QCOMPARE(field->text(), QString("*.Foo, .bar"));
    QTest::keyClick(field, Qt::Key_Return);  // as they count
    QCOMPARE(field->text(), QString("foo bar"));
}

void TestSettingsOfLanguages::restoreDefaultsAsksForTheWords()
{
    LanguagesPage *languages = page();
    QVERIFY(languages->restoreDefaultsText().isEmpty());
    choose(languages, "python");
    languages->fields()->ownKeywordsField()->setPlainText("zork");
    QVERIFY(languages->restoreDefaultsText().contains("Your own keywords and extensions of all languages"));
    choose(languages, "cpp");
    QTest::keyClicks(languages->fields()->ownExtensionsField(), "zork");
    languages->restoreDefaults();
    QVERIFY(m_window->languageSettings() == LanguageSettings());
    QVERIFY(languages->fields()->ownExtensionsField()->text().isEmpty());
    choose(languages, "python");
    QVERIFY(languages->fields()->ownKeywordsField()->toPlainText().isEmpty());
}

void TestSettingsOfLanguages::theSearchFindsTheFields()
{
    page();  // at Normal Text, which has no keywords
    const CSettingsWindow *window = m_preferences->window();
    for (const char *words : {"own keywords", "kind of keyword", "own extensions"}) {
        window->searchField()->setText(words);
        QCOMPARE(window->sectionList()->count(), 1);
        QCOMPARE(window->currentSection(), 26);
    }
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

