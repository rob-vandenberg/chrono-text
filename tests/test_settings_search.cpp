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
#include "main_window.h"
#include "preferences.h"
#include "settings_pages/wrapping_choice.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_page_search.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/pages/c_general_section.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSettings>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_search.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.171: The section is called Programming Languages
// v1.2.156: It waits until the width of the list has settled
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: Multi-instance after Tabs; the moved groups are found on their new pages
// v0.2.117: Localization stands between Search and Languages
// v0.2.98: A wrapped tick box; Toolbar and menus stands before Tabs; no currency
// v0.2.96: The shortcuts have a window of their own
// v0.2.81: Distraction Free is a command too
// v0.2.79: The commands of Auto-Completion are found
// v0.2.70: The margin marks work
// v0.1.60: The page Edit theme is gone
// v0.1.59: The clearer names in Settings
// v0.1.58: The page Styles lists the themes too
// v0.1.57: The sub-sections Styles and File types
// v0.1.56: The sections Languages and Printing
// v0.1.55: The section Files
// v0.1.54: The section Window
// v0.1.53: The sub-section Custom
// v0.1.45: The section Search
// v0.1.44: The name Auto-Completion
// v0.1.43: The section Editing
// v0.0.40: Appearance has sub-sections
// v0.0.36: Keyboard shortcuts in sub-sections; an exact match opens first
// v0.0.34: Initial release

namespace {

// A page of the test's own: a heading, labels and a dropdown.
QWidget *page(const QStringList &labels, const QStringList &items = {})
{
    auto *made = new QWidget;
    auto *column = new QVBoxLayout(made);
    for (const QString &label : labels)
        column->addWidget(new QLabel(label));
    if (!items.isEmpty()) {
        auto *list = new QComboBox;
        list->addItems(items);
        column->addWidget(list);
    }
    column->addStretch(1);
    return made;
}

CKeyboardShortcutsSection *shortcuts(const CSettingsWindow &window, const QString &title)
{
    for (int section = 0; section < window.sectionCount(); ++section) {
        // "Search" is a section of its own too.
        auto *keys = qobject_cast<CKeyboardShortcutsSection *>(window.section(section));
        if (keys != nullptr && keys->title() == title)
            return keys;
    }
    return nullptr;
}

bool isMarked(const QWidget *control)
{
    for (const QObject *child : control->children()) {
        const auto *widget = qobject_cast<const QWidget *>(child);
        if (widget != nullptr && widget->testAttribute(Qt::WA_TransparentForMouseEvents) && widget->geometry() == control->rect())
            return true;
    }
    return false;
}

QStringList rows(const CSectionsWindow &window)
{
    QStringList names;
    for (int row = 0; row < window.sectionList()->count(); ++row)
        names << window.sectionList()->item(row)->text();
    return names;
}

} // namespace

class TestSettingsSearch : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void aWindowHasNoSearchUnlessItAsksForIt();
    void theFieldStandsAboveTheListAndIsAsWide();
    void typingLeavesTheSectionsThatMatchAndEmptyingBringsThemBack();
    void subSectionsKeepTheirSection();
    void nothingFoundShowsAnEmptyPage();
    void escEmptiesTheFieldAndThenClosesTheWindow();
    void theArrowsMoveBetweenTheSectionsThatAreLeft();
    void theWordsAreMarkedWhereTheyStand();
    void theMarksFollowAWrappedName();
    void theMarksFollowAWrappedTickBox();
    void searchingKeepsUnsavedChanges();
    void aCommandIsFoundByItsNameAndByItsKeys();
    void aChangeOfThePageIsSearchedAgain();
    void theMovedGroupsAreFoundOnTheirNewPages();

private:
    void type(const QString &words) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<chrono_text::Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_mainWindow;
    std::unique_ptr<chrono_text::Preferences> m_preferences;
    CSettingsWindow *m_window = nullptr;
};

void TestSettingsSearch::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<chrono_text::Appearance>(*m_settings, chrono_text::Theme::Light);
    m_mainWindow = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<chrono_text::Preferences>(*m_mainWindow, *m_appearance, *m_settings);
    m_mainWindow->show();
    m_preferences->open();
    m_window = m_preferences->window();
    QCoreApplication::processEvents();
}

void TestSettingsSearch::cleanup()
{
    m_preferences.reset();
    m_mainWindow.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    chrono_text::setProgramScale(100);
}

void TestSettingsSearch::theMovedGroupsAreFoundOnTheirNewPages()
{
    const QStringList all = rows(*m_window);
    const qsizetype tabs = all.indexOf("Tabs");
    QCOMPARE(all.mid(tabs - 1, 3), QStringList({"Toolbar and menus", "Tabs", "Multi-instance"}));
    type("More than one instance");
    QCOMPARE(rows(*m_window), QStringList({"Window", "Multi-instance"}));
    type("Always a new instance");
    QCOMPARE(rows(*m_window), QStringList({"Window", "Multi-instance"}));
    // The system tray is found there too where the desktop has one: TestSystemTray.
    type("Mute all sounds");
    QCOMPARE(rows(*m_window), QStringList({"Search"}));
}

void TestSettingsSearch::type(const QString &words) const
{
    m_window->searchField()->selectAll();
    QTest::keyClicks(m_window->searchField(), words);
    QCoreApplication::processEvents();
}

void TestSettingsSearch::aWindowHasNoSearchUnlessItAsksForIt()
{
    CSectionsWindow window(nullptr, QString(), QSize(400, 300), QSize(200, 100));
    window.addSection("One", page({"a"}));
    window.show();
    QVERIFY(window.searchField() == nullptr);
    QCOMPARE(window.sectionList()->y(), chrono_text::scaledSize(12));
}

void TestSettingsSearch::theFieldStandsAboveTheListAndIsAsWide()
{
    for (const int percent : {50, 100}) {
        chrono_text::setProgramScale(percent);
        const CSearchField *field = m_window->searchField();
        const QListWidget *list = m_window->sectionList();
        QTRY_COMPARE(field->width(), list->width());
        QCOMPARE(field->x(), list->x());
        QTRY_COMPARE(list->y() - field->geometry().bottom() - 1, chrono_text::scaledSize(12));
        QCOMPARE(field->y(), chrono_text::scaledSize(12));
        // The list measures its names once it has the new font and its new height, and the buttons below it themselves: several rounds of
        // events. It is done when ten rounds in a row changed nothing.
        int width = list->width();
        for (int same = 0; same < 10; ++same) {
            QTest::qWait(20);
            if (list->width() != width) {
                width = list->width();
                same = -1;
            }
        }
        type("Theme");  // the longest name is hidden now
        QCOMPARE(list->width(), width);
        m_window->searchField()->clear();
    }
}

void TestSettingsSearch::typingLeavesTheSectionsThatMatchAndEmptyingBringsThemBack()
{
    const QStringList all{"General", "Text area", "Theme", "Caret and lines", "Margins", "Highlighting", "Special characters", "Editing", "Typing and selecting", "Indentation", "Auto-Completion", "Compare", "Window", "Toolbar and menus", "Tabs", "Multi-instance", "Files", "Startup", "Opening and saving", "New files", "Backup", "Recent files", "Large files", "File types", "Search", "Regional Formats", "Programming Languages", "Printing"};
    QCOMPARE(rows(*m_window), all);
    type("tHOUSANDS");
    QCOMPARE(rows(*m_window), QStringList({"Regional Formats"}));
    QCOMPARE(m_window->currentSection(), 25);
    type("text area");  // by its name, with nothing to mark
    QCOMPARE(rows(*m_window), QStringList({"Text area", "Theme", "Caret and lines", "Margins", "Highlighting", "Special characters"}));
    QCOMPARE(m_window->currentSection(), 2);
    type("Zenburn");  // an item of a dropdown
    QCOMPARE(rows(*m_window), QStringList({"Text area", "Theme"}));
    QCOMPARE(m_window->currentSection(), 2);
    m_window->searchField()->clear();
    QCOMPARE(rows(*m_window), all);
    QCOMPARE(m_window->currentSection(), 2);  // the open one stays open
    type("show bookmarks");
    QCOMPARE(rows(*m_window), QStringList({"Text area", "Margins"}));
    type("bookmarks");  // not the commands: those have a window of their own
    QCOMPARE(rows(*m_window), QStringList({"Text area", "Margins"}));
    type("distraction free");
    QCOMPARE(rows(*m_window), QStringList({"Text area", "Margins"}));
    type("margins/border");  // the name of the reference program's page
    QCOMPARE(rows(*m_window), QStringList({"Text area", "Margins"}));
    type("cloud & link");
    QCOMPARE(rows(*m_window), QStringList({"Text area", "Highlighting"}));
    type("matched pair");
    QCOMPARE(rows(*m_window), QStringList({"Editing", "Auto-Completion"}));
    type("auto-completion");
    QCOMPARE(rows(*m_window), QStringList({"Editing", "Auto-Completion"}));
    type("completion");
    QCOMPARE(rows(*m_window), QStringList({"Editing", "Auto-Completion", "Files", "Large files"}));
    type("(spaces");  // an item of a list
    QCOMPARE(rows(*m_window), QStringList({"Editing", "Indentation"}));
}

void TestSettingsSearch::subSectionsKeepTheirSection()
{
    CSectionsWindow window(nullptr, QString(), QSize(500, 300), QSize(200, 100));
    window.enableSearch();
    const int files = window.addSection("Files", page({"x"}));
    window.addSection("Backup", page({"Folder"}), files);
    const int names = window.addSection("Names", page({"Pattern"}), files);
    window.addSection("Colors", page({"Pattern of lines"}));
    window.show();
    const auto search = [&window](const QString &words) { window.searchField()->setText(words); };
    search("pattern");
    QCOMPARE(rows(window), QStringList({"Files", "Names", "Colors"}));
    QCOMPARE(window.currentSection(), names);  // the first that matches, not its section
    search("files");  // a section by its name, with all it holds
    QCOMPARE(rows(window), QStringList({"Files", "Backup", "Names"}));
    search("");
    QCOMPARE(rows(window), QStringList({"Files", "Backup", "Names", "Colors"}));
}

void TestSettingsSearch::nothingFoundShowsAnEmptyPage()
{
    type("zzz");
    QCOMPARE(rows(*m_window), QStringList());
    QVERIFY(m_window->nothingFound()->isVisible());
    QCOMPARE(m_window->nothingFound()->text(), QString("Nothing found"));
    for (int section = 0; section < m_window->sectionCount(); ++section)
        QVERIFY(!m_window->page(section)->isVisible());
    QCOMPARE(m_window->currentSection(), -1);
    QVERIFY(!m_window->restoreDefaultsButton()->isEnabled());
    QTest::keyClick(m_window->searchField(), Qt::Key_Down);
    QCOMPARE(m_window->currentSection(), -1);
    m_window->searchField()->clear();
    QVERIFY(!m_window->nothingFound()->isVisible());
    QVERIFY(m_window->page(m_window->currentSection())->isVisible());
    QVERIFY(m_window->restoreDefaultsButton()->isEnabled());
}

void TestSettingsSearch::escEmptiesTheFieldAndThenClosesTheWindow()
{
    type("theme");
    QTest::keyClick(m_window->searchField(), Qt::Key_Escape);
    QVERIFY(m_window->searchField()->text().isEmpty());
    QVERIFY(m_window->isVisible());
    QTest::keyClick(m_window->searchField(), Qt::Key_Return);  // nothing happens
    QVERIFY(m_window->isVisible());
    const QPointer<CSettingsWindow> window = m_window;
    QTest::keyClick(m_window->searchField(), Qt::Key_Escape);
    QVERIFY(window == nullptr || !window->isVisible());
}

void TestSettingsSearch::theArrowsMoveBetweenTheSectionsThatAreLeft()
{
    type("follow the system");  // General and Regional Formats
    QCOMPARE(rows(*m_window), QStringList({"General", "Regional Formats"}));
    QCOMPARE(m_window->currentSection(), 0);
    QTest::keyClick(m_window->searchField(), Qt::Key_Down);
    QCOMPARE(m_window->currentSection(), 25);
    QTest::keyClick(m_window->searchField(), Qt::Key_PageDown);
    QCOMPARE(m_window->currentSection(), 25);
    QTest::keyClick(m_window->searchField(), Qt::Key_PageUp);
    QCOMPARE(m_window->currentSection(), 0);
    QCOMPARE(m_window->searchField()->text(), QString("follow the system"));
}

void TestSettingsSearch::theWordsAreMarkedWhereTheyStand()
{
    auto *general = qobject_cast<CGeneralSection *>(m_window->section(0));
    QAbstractButton *dark = general->themeButtons()->button(1);
    const QImage before = dark->grab().toImage();
    type("ark");
    QVERIFY(isMarked(dark));
    QVERIFY(!isMarked(general->themeButtons()->button(0)));
    const QImage after = dark->grab().toImage();
    // Changed behind "ark" only: not at the round button or under the "D", nor right of the word.
    QStyleOptionButton option;
    option.initFrom(dark);
    const int text = dark->style()->subElementRect(QStyle::SE_RadioButtonContents, &option, dark).left();
    const int from = text + dark->fontMetrics().horizontalAdvance("D");
    const int to = text + dark->fontMetrics().horizontalAdvance("Dark");
    for (int x = 0; x < after.width(); ++x) {
        bool changed = false;
        for (int y = 0; y < after.height(); ++y)
            changed = changed || after.pixel(x, y) != before.pixel(x, y);
        if (x < from - 2 || x > to + 2)
            QVERIFY2(!changed, qPrintable(QString("column %1").arg(x)));
        if (x > from + 2 && x < to - 2)
            QVERIFY2(changed, qPrintable(QString("column %1").arg(x)));
    }
    QVERIFY(isMarked(general->languageList()) == false);
    type("states");  // in the language list
    QVERIFY(isMarked(general->languageList()));
    QVERIFY(!isMarked(dark));
    m_window->searchField()->clear();
    QVERIFY(!isMarked(general->languageList()));
}

void TestSettingsSearch::theMarksFollowAWrappedName()
{
    QWidget holder;
    auto *column = new QVBoxLayout(&holder);
    auto *label = new QLabel("first second third");
    label->setWordWrap(true);
    label->setFixedSize(label->fontMetrics().horizontalAdvance("first second") + 4, 3 * label->fontMetrics().height());
    label->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    column->addWidget(label);
    holder.show();
    const QImage before = label->grab().toImage();
    CPageSearch search;
    search.mark(&holder, "THIRD");
    const QImage after = label->grab().toImage();
    const int line = label->fontMetrics().height();
    QCOMPARE(after.copy(0, 0, after.width(), line - 1), before.copy(0, 0, after.width(), line - 1));
    QVERIFY(after.copy(0, line + 2, 5, line - 4) != before.copy(0, line + 2, 5, line - 4));
    search.mark(&holder, QString());
    QCOMPARE(label->grab().toImage(), before);
}

// The mark covers the word where the box draws it: marking a word changes nothing beside that word.
void TestSettingsSearch::theMarksFollowAWrappedTickBox()
{
    QWidget holder;
    auto *box = new chrono_text::WrappingChoice<QCheckBox>;
    box->setParent(&holder);
    box->setText("first second third");
    const int oneLine = box->sizeHint().height();
    const int wide = box->sizeHint().width();
    QCOMPARE(box->heightForWidth(wide), oneLine);
    const int narrow = wide - box->fontMetrics().horizontalAdvance("ird");
    QCOMPARE(box->heightForWidth(narrow), oneLine + box->fontMetrics().lineSpacing());
    box->setFixedSize(narrow, box->heightForWidth(narrow));
    holder.show();
    const QImage before = box->grab().toImage();
    CPageSearch search;
    search.mark(&holder, "third");
    const QImage after = box->grab().toImage();
    const int second = oneLine - 2;
    QCOMPARE(after.copy(0, 0, narrow, second), before.copy(0, 0, narrow, second));
    const int words = narrow - box->fontMetrics().horizontalAdvance("first second");
    QVERIFY(after.copy(0, second, narrow, oneLine) != before.copy(0, second, narrow, oneLine));
    const int end = words + box->fontMetrics().horizontalAdvance("third");
    QVERIFY(end < narrow);
    QCOMPARE(after.copy(end, 0, narrow - end, after.height()), before.copy(end, 0, narrow - end, after.height()));
    // Its second line can be clicked too.
    QTest::mouseClick(box, Qt::LeftButton, {}, QPoint(words, box->height() - 4));
    QVERIFY(box->isChecked());
}

void TestSettingsSearch::searchingKeepsUnsavedChanges()
{
    auto *general = qobject_cast<CGeneralSection *>(m_window->section(0));
    general->themeButtons()->button(1)->click();
    QVERIFY(m_window->applyButton()->isEnabled());
    type("thousands");
    QVERIFY(m_window->applyButton()->isEnabled());
    QVERIFY(m_window->hasChanges());
    m_window->applyButton()->click();  // also of a section the search hides
    QCOMPARE(m_settings->value("appearance/theme").toString(), QString("dark"));
    m_window->searchField()->clear();
    QVERIFY(general->themeButtons()->button(1)->isChecked());
    QVERIFY(!m_window->hasChanges());
}

void TestSettingsSearch::aCommandIsFoundByItsNameAndByItsKeys()
{
    m_preferences->openShortcuts();
    m_window = m_preferences->shortcutsWindow();
    CKeyboardShortcutsSection *edit = shortcuts(*m_window, "Edit");
    CKeyboardShortcutsSection *keys = shortcuts(*m_window, "Text area");
    const auto markedTexts = [this] {
        QStringList texts;
        for (const QLabel *label : m_window->page(m_window->currentSection())->findChildren<QLabel *>()) {
            if (isMarked(label))
                texts << label->text();
        }
        return texts;
    };
    type("duplicate the selection");
    QCOMPARE(rows(*m_window), QStringList({"Text area"}));
    QCOMPARE(markedTexts(), QStringList({"Duplicate the selection or the line"}));
    // Far down the list: scrolled into view.
    const QPushButton *row = keys->addButton("Text area/SELECTIONDUPLICATE");
    QTRY_VERIFY(!row->visibleRegion().isEmpty());
    type("alt+backspace");  // the second key of Undo
    QCOMPARE(rows(*m_window), QStringList({"Edit"}));
    QCOMPARE(markedTexts(), QStringList({"Alt+Backspace"}));
    QTRY_VERIFY(!edit->addButton("Edit/Undo")->visibleRegion().isEmpty());
    // The command with exactly this key is shown, not one further up whose key only starts with it.
    type("ctrl+d");
    QVERIFY(markedTexts().contains("Ctrl+D"));
    QVERIFY(markedTexts().contains("Ctrl+Del"));
    QLabel *exact = nullptr;
    for (QLabel *label : keys->findChildren<QLabel *>()) {
        if (label->text() == "Ctrl+D")
            exact = label;
    }
    QVERIFY(exact != nullptr);
    QTRY_VERIFY(!exact->visibleRegion().isEmpty());
    // Also when a sub-section further up has a match.
    shortcuts(*m_window, "File")->assign("File/Save", QKeySequence(Qt::Key_F13));
    type("f1");
    QCOMPARE(rows(*m_window), QStringList({"File", "View", "Other"}));
    QCOMPARE(m_window->section(m_window->currentSection())->title(), QString("Other"));
    type("f13");
    QCOMPARE(m_window->section(m_window->currentSection())->title(), QString("File"));
    shortcuts(*m_window, "File")->revert();
    type("edit");  // a section by its name, before "Edit theme"
    QCOMPARE(m_window->section(m_window->currentSection())->title(), QString("Edit"));
    type("no key");
    QCOMPARE(m_window->currentSection(), -1);
}

void TestSettingsSearch::aChangeOfThePageIsSearchedAgain()
{
    m_preferences->openShortcuts();
    m_window = m_preferences->shortcutsWindow();
    CKeyboardShortcutsSection *keys = shortcuts(*m_window, "File");
    type("F9");
    QCOMPARE(rows(*m_window), QStringList());
    keys->assign("File/Save", QKeySequence(Qt::Key_F9));
    QTRY_COMPARE(rows(*m_window), QStringList({"File"}));
    QCOMPARE(m_window->section(m_window->currentSection())->title(), QString("File"));
    keys->revert();
}

QTEST_MAIN(TestSettingsSearch)
#include "test_settings_search.moc"
