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
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "search/history_field.h"
#include "search/match_background.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings_pages/search_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QLocale>
#include <QAction>
#include <QCheckBox>
#include <QClipboard>
#include <QDropEvent>
#include <QGroupBox>
#include <QLineEdit>
#include <QMimeData>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyleOptionGroupBox>
#include <QTabBar>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_find_window.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.172: Also runs on Windows
// v1.2.162: Comment: the window is called Preferences
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: The Search page is section 23, after Multi-instance
// v0.2.117: Localization stands between Search and Languages
// v0.2.76: Search on Internet works
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.1.60: The page Edit theme is gone
// v0.1.57: The sub-sections Styles and File types
// v0.1.55: The section Files
// v0.1.54: The section Window
// v0.1.50: Regular expression isn't grey any more
// v0.1.49: Replace works
// v0.1.45: Initial release

using namespace chrono_text;

using text_search::Range;

// Search › Find..., Find Next and Find Previous, their window, and the section Search of the Preferences window.
class TestFindWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void itOpensWithWhatStandsAtTheCaret();
    void theLastSearchGoesOnWithoutTheWindow();
    void withoutATextFindNextOpensTheWindow();
    void enterAndShiftEnterSearch();
    void wrappingAndFindingNothingAreTold();
    void countTellsWhere();
    void inSelectionFollowsTheSelection();
    void theLastTenTextsAreKept();
    void severalLinesAreSearchedAsTheyAre();
    void everythingIsKeptForTheNextStart();
    void escapeGivesTheTextTheFocusBack();
    void theCommandsWorkInTheWindow();
    void matchesHaveABackgroundWhileItIsOpen();
    void theLastTabCanCloseWhileItIsOpen();
    void itIsSeeThroughWithoutTheFocus();
    void itsHeightIsFixedAndTheSameOnBothTabs();
    void everyTabHasItsButtons();
    void aTextThatIsCutOffIsTold_data();
    void aTextThatIsCutOffIsTold();
    void aLongSelectionIsCutOffWhenItOpens();
    void noLetterIsUsedTwice();
    void theSettingsWorkAtOnce();
    void theSettingsAreKeptDiscardedAndRestored();

private:
    void startProgram();
    void endProgram();
    FindWindow *window() const { return m_window->finder()->window(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    void write(const QByteArray &text) const { m_window->documentTabs()->current()->setTextFromFile(text); }
    void select(Scintilla::uptr_t start, Scintilla::sptr_t end) const { area()->send(SCI_SETSEL, start, end); }
    Range selected() const { return text_search::selection(area()); }
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    HistoryField *field() const { return window()->findChild<HistoryField *>("findWhat"); }
    QString message() const { return window()->result()->message(); }
    template<typename Button> Button *button(const QString &text) const
    {
        for (Button *each : window()->findChildren<Button *>()) {
            if (each->text().remove('&') == text)
                return each;
        }
        qFatal("%s", qPrintable(text));
    }
    void press(const QString &text) const { button<QPushButton>(text)->click(); }
    void tick(const QString &text, bool isOn) const { button<QCheckBox>(text)->setChecked(isOn); }
    SearchPage *page() const { return qobject_cast<SearchPage *>(m_preferences->window()->section(24)); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestFindWindow::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestFindWindow::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestFindWindow::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestFindWindow::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestFindWindow::endProgram()
{
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    setProgramScale(100);
}

void TestFindWindow::itOpensWithWhatStandsAtTheCaret()
{
    write("first second third");
    select(6, 12);
    run(Command::Find);
    QVERIFY(window()->isVisible());
    QVERIFY(!window()->isModal());
    QCOMPARE(window()->tab(), FindWindow::Tab::Find);
    QCOMPARE(field()->text(), QString("second"));
    QCOMPARE(field()->lineEdit()->selectedText(), QString("second"));
    QTRY_VERIFY(field()->lineEdit()->hasFocus());
    window()->reject();
    select(15, 15);  // in the word "third"
    run(Command::Find);
    QCOMPARE(field()->text(), QString("third"));
    window()->reject();
    write("   ");  // no word: the last text stays
    select(1, 1);
    run(Command::Find);
    QCOMPARE(field()->text(), QString("third"));
    window()->reject();
    write(QByteArray(1025, 'x'));
    select(0, 1025);  // too long
    run(Command::Find);
    QCOMPARE(field()->text(), QString("third"));
    window()->reject();
    select(0, 1024);
    run(Command::Find);
    QCOMPARE(field()->text().size(), 1024);
}

void TestFindWindow::theLastSearchGoesOnWithoutTheWindow()
{
    write("cat dog cat dog cat");
    run(Command::Find);
    window()->setText("cat");
    window()->reject();
    select(0, 0);
    run(Command::FindNext);
    QCOMPARE(selected(), Range(0, 3));
    run(Command::FindNext);
    QCOMPARE(selected(), Range(8, 11));
    run(Command::FindNext);
    run(Command::FindNext);
    QCOMPARE(selected(), Range(0, 3));
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("Find: Reached document end, first occurrence from the top found."));
    run(Command::FindPrevious);
    QCOMPARE(selected(), Range(16, 19));
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("Find: Reached document beginning, first occurrence from the bottom found."));
    run(Command::FindPrevious);
    QCOMPARE(selected(), Range(8, 11));
    QCOMPARE(m_window->statusBar()->currentMessage(), QString());
    QVERIFY(!window()->isVisible());
    startProgram();  // the text is kept from the last time
    write("a cat");
    run(Command::FindNext);
    QCOMPARE(selected(), Range(2, 5));
}

void TestFindWindow::withoutATextFindNextOpensTheWindow()
{
    QVERIFY(window() == nullptr);
    run(Command::FindNext);
    QVERIFY(window() != nullptr && window()->isVisible());
}

void TestFindWindow::enterAndShiftEnterSearch()
{
    write("cat cat cat");
    run(Command::Find);
    window()->setText("cat");
    select(4, 7);
    QTest::keyClick(field()->lineEdit(), Qt::Key_Return);
    QCOMPARE(selected(), Range(8, 11));
    QTest::keyClick(field()->lineEdit(), Qt::Key_Return, Qt::ShiftModifier);
    QCOMPARE(selected(), Range(4, 7));
    tick("Backward direction", true);
    QTest::keyClick(field()->lineEdit(), Qt::Key_Return);
    QCOMPARE(selected(), Range(0, 3));
    QTest::keyClick(field()->lineEdit(), Qt::Key_Enter, Qt::ShiftModifier | Qt::KeypadModifier);
    QCOMPARE(selected(), Range(4, 7));
    run(Command::FindNext);  // the commands have their own direction
    QCOMPARE(selected(), Range(8, 11));
    QVERIFY(window()->isVisible());
}

void TestFindWindow::wrappingAndFindingNothingAreTold()
{
    write("cat dog");
    run(Command::Find);
    window()->setText("cat");
    select(3, 3);
    press("Find Next");
    QCOMPARE(message(), QString("Find: Reached document end, first occurrence from the top found."));
    tick("Wrap around", false);
    press("Find Next");
    QCOMPARE(message(), QString("Find: Can't find the text \"cat\""));
    QCOMPARE(selected(), Range(0, 3));  // the selection stays
    QVERIFY(window()->result()->toolTip().contains("Wrap around is off."));
    QVERIFY(!window()->result()->toolTip().contains("Match case"));
    tick("Wrap around", true);
    tick("Match case", true);
    tick("Match whole word only", true);
    window()->setText("CAT");
    press("Find Next");
    QVERIFY(window()->result()->toolTip().contains("Match case is on."));
    QVERIFY(window()->result()->toolTip().contains("Match whole word only is on."));
    tick("Match case", false);
    press("Find Next");
    QCOMPARE(message(), QString("Find: Reached document end, first occurrence from the top found."));  // the only one there is
    window()->setText(QString("long ").repeated(200));
    press("Find Next");
    QVERIFY(window()->result()->text().size() < message().size());  // shortened, never wider than the window
}

void TestFindWindow::countTellsWhere()
{
    write("cat dog cat dog cat");
    run(Command::Find);
    window()->setText("cat");
    select(8, 11);
    press("Count");
    QCOMPARE(message(), QString("Count: 3 matches in entire file"));
    QCOMPARE(selected(), Range(8, 11));
    tick("Wrap around", false);
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches from caret to end-of-file"));  // a selected match belongs to it
    tick("Backward direction", true);
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches from start-of-file to caret"));
    select(11, 11);
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches from start-of-file to caret"));
    tick("Backward direction", false);
    press("Count");
    QCOMPARE(message(), QString("Count: 1 match from caret to end-of-file"));
    tick("Backward direction", true);
    select(0, 11);
    QTRY_VERIFY(button<QCheckBox>("In selection")->isEnabled());
    tick("In selection", true);
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches in selected text"));
    window()->setText("bird");
    press("Count");
    QCOMPARE(message(), QString("Count: 0 matches in selected text"));
    write(QByteArray("cat ").repeated(1234));
    tick("Wrap around", true);
    window()->setText("cat");
    CRegionalFormats regionalFormats;
    regionalFormats.setFollowsSystem(CRegionalFormats::Group::Numbers, false);
    CRegionalFormats::Values values = regionalFormats.values();
    values.thousands = '.';
    regionalFormats.setValues(values);
    m_window->setRegionalFormats(regionalFormats);
    press("Count");
    QCOMPARE(message(), QString("Count: 1.234 matches in entire file"));
}

void TestFindWindow::inSelectionFollowsTheSelection()
{
    write(QByteArray("cat ").repeated(300));
    select(0, 0);
    run(Command::Find);
    QCheckBox *box = button<QCheckBox>("In selection");
    QVERIFY(!box->isEnabled());
    select(0, 8);
    QTRY_VERIFY(box->isEnabled());
    QVERIFY(!box->isChecked());
    window()->reject();
    select(0, 1023);
    run(Command::Find);
    QVERIFY(!box->isChecked());
    window()->reject();
    select(0, 1024);
    run(Command::Find);
    QVERIFY(box->isChecked());
    window()->reject();
    select(0, 8);  // a small one again: the tick set by itself goes
    run(Command::Find);
    QVERIFY(!box->isChecked());
    box->click();  // the user's own tick stays
    window()->reject();
    run(Command::Find);
    QVERIFY(box->isChecked());
    select(0, 0);
    QTRY_VERIFY(!box->isEnabled());
    window()->setText("cat");
    press("Count");
    QCOMPARE(message(), QString("Count: 300 matches in entire file"));
}

void TestFindWindow::theLastTenTextsAreKept()
{
    write("text");
    run(Command::Find);
    for (int number = 1; number <= 11; ++number) {
        window()->setText(QString::number(number));
        press("Find Next");
    }
    window()->setText("5");
    press("Count");
    QCOMPARE(field()->text(), QString("5"));
    const QStringList expected{"5", "11", "10", "9", "8", "7", "6", "4", "3", "2"};
    QCOMPARE(window()->history(), expected);
    startProgram();
    run(Command::Find);
    QCOMPARE(window()->history(), expected);
    QCOMPARE(field()->count(), 10);
    field()->setCurrentIndex(2);
    QCOMPARE(window()->options().text, QString("10"));
}

void TestFindWindow::severalLinesAreSearchedAsTheyAre()
{
    write("one\r\ntwo\r\none\r\ntwo\r\n");
    select(0, 8);
    run(Command::Find);
    QCOMPARE(window()->options().text, QString("one\r\ntwo"));
    press("Find Next");
    QCOMPARE(selected(), Range(10, 18));
    window()->setText("other");
    QCOMPARE(field()->itemText(0), QString("one two"));  // one line in the list
    field()->setCurrentIndex(0);
    QCOMPARE(window()->options().text, QString("one\r\ntwo"));
}

void TestFindWindow::everythingIsKeptForTheNextStart()
{
    run(Command::Find);
    window()->setText("\\t");
    for (const char *box : {"Backward direction", "Match whole word only", "Match case"})
        tick(box, true);
    tick("Wrap around", false);
    button<QRadioButton>("Extended (\\n, \\r, \\t, \\0, \\x...)")->setChecked(true);
    button<QRadioButton>("Always")->setChecked(true);
    window()->findChild<QSlider *>()->setValue(45);
    window()->resize(760, window()->height());
    window()->move(123, 77);
    const QPoint place = window()->pos();
    const SearchOptions before = window()->options();
    window()->reject();
    startProgram();
    run(Command::Find);
    QVERIFY(window()->options() == before);
    QVERIFY(window()->transparency() == WindowTransparency({true, true, 45}));
    QCOMPARE(window()->width(), 760);
    QCOMPARE(window()->pos(), place);
}

void TestFindWindow::escapeGivesTheTextTheFocusBack()
{
    run(Command::Find);
    QTest::keyClick(field()->lineEdit(), Qt::Key_Escape);
    QVERIFY(!window()->isVisible());
    QTRY_VERIFY(area()->hasFocus());
}

void TestFindWindow::theCommandsWorkInTheWindow()
{
    write("cat cat");
    run(Command::Find);
    QTRY_VERIFY(window()->isActiveWindow());
    window()->setText("cat");
    select(0, 0);
    QTest::keyClick(field()->lineEdit(), Qt::Key_F3);
    QCOMPARE(selected(), Range(0, 3));
    QTest::keyClick(field()->lineEdit(), Qt::Key_F3);
    QTest::keyClick(field()->lineEdit(), Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE(selected(), Range(0, 3));
    window()->setText("typed");
    QTest::keyClick(field()->lineEdit(), Qt::Key_F, Qt::ControlModifier);
    QCOMPARE(field()->text(), QString("typed"));  // pressed in the window: nothing is taken from the text
}

void TestFindWindow::matchesHaveABackgroundWhileItIsOpen()
{
    write("cat dog cat");
    select(0, 0);
    run(Command::Find);
    window()->setText("dog");
    const auto hasBackground = [this] { return area()->send(SCI_INDICATORVALUEAT, MatchBackground::indicator, 4) != 0; };
    QTRY_VERIFY(hasBackground());
    QCOMPARE(area()->send(SCI_GETMODIFY), 0);
    QCOMPARE(area()->send(SCI_CANUNDO), 0);
    window()->reject();
    QVERIFY(!hasBackground());
    run(Command::Find);
    window()->setText("dog");
    QTRY_VERIFY(hasBackground());
}

void TestFindWindow::theLastTabCanCloseWhileItIsOpen()
{
    write("cat dog cat");
    run(Command::Find);
    window()->setText("dog");
    QTRY_VERIFY(area()->send(SCI_INDICATORVALUEAT, MatchBackground::indicator, 4) != 0);
    press("Count");
    run(Command::Close);
    QCOMPARE(m_window->documentTabs()->count(), 1);
    QCOMPARE(area()->send(SCI_GETLENGTH), 0);
    write("a dog");
    press("Find Next");
    QCOMPARE(selected(), Range(2, 5));
    select(0, 0);
    QTRY_VERIFY(area()->send(SCI_INDICATORVALUEAT, MatchBackground::indicator, 2) != 0);
}

void TestFindWindow::itIsSeeThroughWithoutTheFocus()
{
    run(Command::Find);
    QTRY_VERIFY(window()->isActiveWindow());
    QCOMPARE(window()->windowOpacity(), 1.0);
    m_window->activateWindow();
    QTRY_VERIFY(std::abs(window()->windowOpacity() - 0.6) < 0.01);
    window()->findChild<QGroupBox *>();
    button<QRadioButton>("Always")->setChecked(true);
    window()->activateWindow();
    QTRY_VERIFY(window()->isActiveWindow());
    QVERIFY(std::abs(window()->windowOpacity() - 0.6) < 0.01);
    for (QGroupBox *box : window()->findChildren<QGroupBox *>()) {
        if (box->isCheckable())
            box->setChecked(false);
    }
    QCOMPARE(window()->windowOpacity(), 1.0);
}

void TestFindWindow::itsHeightIsFixedAndTheSameOnBothTabs()
{
    run(Command::Find);
    for (const int scale : {100, 150, 200}) {
        setProgramScale(scale);
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        QCOMPARE(window()->minimumHeight(), window()->maximumHeight());
        const QSize size = window()->size();
        const int place = button<QCheckBox>("Match case")->mapTo(window(), QPoint()).y();
        window()->showTab(FindWindow::Tab::Replace);
        QCoreApplication::processEvents();
        QCOMPARE(window()->size(), size);
        QCOMPARE(button<QCheckBox>("Match case")->mapTo(window(), QPoint()).y(), place);
        QCOMPARE(window()->windowTitle(), QString("Replace"));
        window()->showTab(FindWindow::Tab::Find);
        window()->result()->show(ResultLine::Kind::Problem, QString("x").repeated(5000));
        QCoreApplication::processEvents();
        QCOMPARE(window()->size(), size);
        window()->result()->clearMessage();
        for (const QGroupBox *box : window()->findChildren<QGroupBox *>()) {
            QStyleOptionGroupBox option;
            option.initFrom(box);
            QVERIFY(box->rect().contains(box->style()->subControlRect(QStyle::CC_GroupBox, &option, QStyle::SC_GroupBoxFrame, box)));
        }
    }
    // Closed, it follows the scaling too.
    window()->resize(1600, window()->height());
    window()->reject();
    setProgramScale(100);
    QCoreApplication::processEvents();
    QCoreApplication::processEvents();
    run(Command::Find);
    QTRY_COMPARE(window()->width(), 800);
    setProgramScale(200);
    QTRY_COMPARE(window()->width(), 1600);
    setProgramScale(100);
    QTRY_COMPARE(window()->width(), 800);
}

void TestFindWindow::everyTabHasItsButtons()
{
    run(Command::Find);
    for (const char *text : {"Find All in Current Document", "Find All in All Opened Documents"})
        QVERIFY2(button<QPushButton>(text)->isEnabled(), text);
    window()->showTab(FindWindow::Tab::Replace);
    QVERIFY(button<QPushButton>("Replace")->isVisible());
    QVERIFY(!button<QPushButton>("Count")->isVisible());
}

void TestFindWindow::aTextThatIsCutOffIsTold_data()
{
    QTest::addColumn<QString>("name");
    QTest::addRow("Find what") << "findWhat";
    QTest::addRow("Replace with") << "replaceWith";
}

void TestFindWindow::aTextThatIsCutOffIsTold()
{
    QFETCH(QString, name);
    const QString warning = "The text is too long: only the first " + QLocale().toString(32767) + " characters were kept.";
    run(Command::Replace);
    auto *field = window()->findChild<HistoryField *>(name);
    QLineEdit *line = field->lineEdit();
    const QString longest(32767, 'x');
    // By the window itself.
    field->setText(longest);
    QCOMPARE(message(), QString());
    field->setText(longest + 'y');
    QCOMPARE(message(), warning);
    const QColor colour = window()->result()->palette().color(QPalette::WindowText);
    QVERIFY(colour.red() > 2 * colour.green() && colour.red() > 2 * colour.blue());
    QCOMPARE(field->text(), longest);
    // By typing: the next action takes the message away.
    window()->result()->clearMessage();
    line->setText(longest.chopped(1));
    line->end(false);
    QTest::keyClicks(line, "z");
    QCOMPARE(message(), QString());
    QTest::keyClicks(line, "z");
    QCOMPARE(message(), warning);
    press("Find Next");
    QVERIFY(message() != warning);
    // By pasting.
    line->clear();
    window()->result()->clearMessage();
    QGuiApplication::clipboard()->setText(longest);
    line->paste();
    QCOMPARE(message(), QString());
    line->selectAll();
    QGuiApplication::clipboard()->setText(longest + 'y');
    line->paste();
    QCOMPARE(message(), warning);
    QCOMPARE(field->text(), longest);
    // By dropping.
    for (const bool isTooLong : {false, true}) {
        line->clear();
        window()->result()->clearMessage();
        QMimeData dropped;
        dropped.setText(isTooLong ? longest + 'y' : longest);
        QDragEnterEvent enter(QPoint(5, 5), Qt::CopyAction, &dropped, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(line, &enter);
        QDropEvent drop(QPointF(5, 5), Qt::CopyAction, &dropped, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(line, &drop);
        QCOMPARE(field->text(), longest);
        QCOMPARE(message(), isTooLong ? warning : QString());
    }
    QGuiApplication::clipboard()->clear();
}

void TestFindWindow::aLongSelectionIsCutOffWhenItOpens()
{
    FindSettings settings = m_window->finder()->settings();
    settings.longestStart = 100'000;
    m_window->finder()->setSettings(settings);
    write(QByteArray(32768, 'x'));
    select(0, 32767);
    run(Command::Find);
    QCOMPARE(message(), QString());
    window()->reject();
    select(0, 32768);
    run(Command::Find);
    QCOMPARE(message(), QString("The text is too long: only the first " + QLocale().toString(32767) + " characters were kept."));
}

void TestFindWindow::noLetterIsUsedTwice()
{
    run(Command::Find);
    for (const FindWindow::Tab tab : {FindWindow::Tab::Find, FindWindow::Tab::Replace}) {
        window()->showTab(tab);
        QStringList letters;
        const auto add = [&letters](const QString &text) {
            const qsizetype mark = text.indexOf('&');
            QVERIFY2(mark >= 0, qPrintable(text));
            const QString letter = text.mid(mark + 1, 1).toLower();
            QVERIFY2(!letters.contains(letter), qPrintable(text));
            letters << letter;
        };
        for (const QAbstractButton *each : window()->findChildren<QAbstractButton *>()) {
            if (each->isVisible() && !each->text().isEmpty())
                add(each->text());
        }
        for (const QGroupBox *box : window()->findChildren<QGroupBox *>()) {
            if (box->isCheckable())
                add(box->title());
        }
        for (const QLabel *label : window()->findChildren<QLabel *>()) {
            if (label->isVisible() && label->buddy() != nullptr)
                add(label->text());
        }
    }
}

void TestFindWindow::theSettingsWorkAtOnce()
{
    m_preferences->open();
    QCOMPARE(page()->title(), QString("Search"));
    write("cat dog");
    select(0, 3);
    page()->selectionBox()->click();
    run(Command::Find);
    QCOMPARE(field()->text(), QString());
    window()->reject();
    select(5, 5);
    page()->wordBox()->click();
    run(Command::Find);
    QCOMPARE(field()->text(), QString());
    window()->reject();
    page()->selectionBox()->click();
    page()->longestBox()->setValue(2);
    select(0, 3);
    run(Command::Find);
    QCOMPARE(field()->text(), QString());
    window()->reject();
    page()->longestBox()->setValue(3);
    page()->searchInBox()->setValue(3);
    run(Command::Find);
    QCOMPARE(field()->text(), QString("cat"));
    QVERIFY(button<QCheckBox>("In selection")->isChecked());
    const int size = field()->fontInfo().pixelSize();
    page()->monospacedBox()->click();
    QCOMPARE(QFontInfo(field()->lineEdit()->font()).family(), QString("Noto Sans Mono"));
    QCOMPARE(field()->fontInfo().pixelSize(), size);
    setProgramScale(200);
    QCOMPARE(field()->fontInfo().pixelSize(), page()->fontInfo().pixelSize());
    window()->setText("dog");
    const auto hasBackground = [this] { return area()->send(SCI_INDICATORVALUEAT, MatchBackground::indicator, 4) != 0; };
    QTRY_VERIFY(hasBackground());
    page()->matchesBox()->click();
    QVERIFY(!hasBackground());
    page()->matchesBox()->click();
    QTRY_VERIFY(hasBackground());
}

void TestFindWindow::theSettingsAreKeptDiscardedAndRestored()
{
    m_preferences->open();
    page()->matchesBox()->click();
    page()->longestBox()->setValue(50);
    QVERIFY(page()->hasChanges());
    page()->revert();
    QVERIFY(!page()->hasChanges());
    QVERIFY(m_window->finder()->settings() == FindSettings());
    page()->matchesBox()->click();
    page()->longestBox()->setValue(50);
    page()->save();
    startProgram();
    m_preferences->open();
    QVERIFY(!page()->matchesBox()->isChecked());
    QCOMPARE(page()->longestBox()->value(), 50);
    page()->restoreDefaults();
    QVERIFY(m_window->finder()->settings() == FindSettings());
    // Nothing is grey.
    for (int group = 1; group <= 2; ++group)
        QVERIFY(!page()->groupHeading(group)->parentWidget()->isHidden());
    int grey = 0;
    for (const QAbstractButton *each : page()->findChildren<QAbstractButton *>())
        grey += each->isEnabled() ? 0 : 1;
    QCOMPARE(grey, 0);
    m_settings->setValue("search/longest-start", 0);
    m_settings->setValue("search/opacity", 3);
    m_settings->sync();
    QCOMPARE(keptFindSettings(m_settings.get()).longestStart, 1024);
    QCOMPARE(keptTransparency(m_settings.get()).opacity, 60);
}

QTEST_MAIN(TestFindWindow)
#include "test_find_window.moc"
