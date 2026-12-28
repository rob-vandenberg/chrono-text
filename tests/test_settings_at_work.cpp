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
#include "documents/document_tab_bar.h"
#include "documents/text_styler.h"
#include "main_window.h"
#include "menu_table.h"
#include "menu_table.h"
#include "preferences.h"
#include "text_area_keys.h"
#include "documents/text_editing.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "documents/languages.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "search/history_field.h"
#include "search/result_line.h"
#include "search/text_search.h"
#include "settings_pages/languages_page.h"
#include "settings_pages/search_page.h"
#include "settings_pages/startup_page.h"
#include "settings_pages/tabs_page.h"
#include "settings_pages/typing_page.h"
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
#include <QDesktopServices>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QComboBox>
#include <QDir>
#include <QLabel>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QRadioButton>
#include <QtTest>

#include <deque>
#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_at_work.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.172: Also runs on Windows
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: Languages is section 25, after Multi-instance
// v0.2.96: The list with many names is one of the test itself
// v0.1.67: The first set of state icons has the dot
// v0.1.60: The page Edit theme is gone
// v0.1.57: Initial release

using namespace chrono_text;

using text_search::Range;

// The settings of version 0.1.57: control characters, the other state icons, the folder of the copies, how Find and Replace
// go on, and how much they remember; and that the Preferences window has room for its names and lists.
class TestMissingSettings : public QObject
{
    Q_OBJECT

public slots:
    void takeUrl(const QUrl &url) { m_opened = url; }

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void controlCharacters();
    void aKeyOfACommandTypesNothing();
    void otherStateIcons();
    void theFolderOfTheCopies();
    void expressionsBackward_data();
    void expressionsBackward();
    void backwardGoesOverPlacesWithoutText();
    void replacingExpressionsBackward();
    void anExpressionBackwardThatNeverEnds();
    void backwardIsRefusedByDefault();
    void replaceStays();
    void replaceStaysAtAPlaceWithoutText();
    void replaceInAllWithoutAsking();
    void howMuchIsRemembered();
    void everythingIsKeptAndDiscarded();
    void whatIsWrongInTheSettingsFile();
    void theLanguageListFillsThePage();
    void theNamesOfTheSectionsFit();

private:
    void startProgram();
    void endProgram();
    template <typename Page>
    Page *page()
    {
        m_preferences->open();
        return m_preferences->window()->findChild<Page *>();
    }
    void applySettings() { m_preferences->window()->applyButton()->click(); }
    void closeSettings() { m_preferences->window()->closeWithoutAsking(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    QString text() const { return text_search::textOf(area(), {0, area()->send(SCI_GETLENGTH)}); }
    void write(const QByteArray &text) const { m_window->documentTabs()->current()->setTextFromFile(text); }
    void select(Scintilla::uptr_t start, Scintilla::sptr_t end) const { area()->send(SCI_SETSEL, start, end); }
    text_search::Range selected() const { return text_search::selection(area()); }
    FindWindow *window() const { return m_window->finder()->window(); }
    HistoryField *field(const char *name) const { return window()->findChild<HistoryField *>(QString::fromLatin1(name)); }
    QString message() const { return window()->result()->message(); }
    template <typename Button>
    Button *button(const QString &text) const
    {
        for (Button *each : window()->findChildren<Button *>()) {
            if (each->text().remove('&') == text)
                return each;
        }
        qFatal("%s", qPrintable(text));
    }
    void press(const QString &text) const { button<QPushButton>(text)->click(); }
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    void change(const std::function<void(FindSettings &)> &change) const
    {
        FindSettings settings = m_window->finder()->settings();
        change(settings);
        m_window->finder()->setSettings(settings);
    }
    // Opens Replace in the mode Regular expression and fills it in.
    void open(const QString &text, const QString &replacement) const
    {
        run(Command::Replace);
        button<QRadioButton>("Regular expression")->setChecked(true);
        field("findWhat")->setText(text);
        field("replaceWith")->setText(replacement);
    }
    QString path(const QString &name) const { return m_folder->filePath(name); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
    QUrl m_opened;
    int m_asked = 0;
};

void TestMissingSettings::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestMissingSettings::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_asked = 0;
    startProgram();
}

void TestMissingSettings::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestMissingSettings::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(path("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), path("backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->finder()->setAsker([this](QWidget *, const Question &) {
        ++m_asked;
        return Answer::Yes;
    });
    m_window->resize(900, 600);
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestMissingSettings::endProgram()
{
    if (m_preferences != nullptr && m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    setProgramScale(100);
}

void TestMissingSettings::controlCharacters()
{
    write("ab");
    select(1, 1);
    QTest::keyClick(area(), Qt::Key_Y, Qt::ControlModifier | Qt::ShiftModifier);
    QTest::keyClick(area(), Qt::Key_E, Qt::ControlModifier);
    QCOMPARE(text(), QString("ab"));
    page<TypingPage>()->controlBox()->setChecked(false);
    closeSettings();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    const QList<QAction *> actions = m_window->findChildren<QAction *>();
    char letter = 0;
    for (char each = 'A'; each <= 'Z' && letter == 0; ++each) {
        const QKeySequence key(QString("Ctrl+%1").arg(QChar(each)));
        const bool isInTextArea = std::any_of(text_area_keys::commands().begin(), text_area_keys::commands().end(),
                                              [&key](const text_area_keys::Command &command) { return text_area_keys::keys(command.message).contains(key); });
        if (!isInTextArea && std::none_of(actions.begin(), actions.end(), [&key](const QAction *action) { return action->shortcuts().contains(key); }))
            letter = each;
    }
    QVERIFY(letter != 0);
    m_window->textEditing()->setTyping([] {
        TypingRules rules;
        rules.keepsControlCharactersOut = false;
        return rules;
    }());
    QTest::keyClick(area(), static_cast<Qt::Key>(letter), Qt::ControlModifier);
    QCOMPARE(text(), QString("a") + QChar(letter & 0x1F) + QString("b"));
    run(Command::Undo);
    QCOMPARE(text(), QString("ab"));
    area()->send(SCI_SETREADONLY, 1);
    QTest::keyClick(area(), static_cast<Qt::Key>(letter), Qt::ControlModifier);
    QCOMPARE(text(), QString("ab"));
}

void TestMissingSettings::aKeyOfACommandTypesNothing()
{
    TypingRules rules;
    rules.keepsControlCharactersOut = false;
    m_window->textEditing()->setTyping(rules);
    write("ab");
    // Undo is grey now, and other items are grey until they are built: their keys are not free.
    QTest::keyClick(area(), Qt::Key_Z, Qt::ControlModifier);
    for (const QAction *action : m_window->findChildren<QAction *>()) {
        for (const QKeySequence &key : action->shortcuts()) {
            if (!action->isEnabled() && key[0].keyboardModifiers() == Qt::ControlModifier && key[0].key() >= Qt::Key_A && key[0].key() <= Qt::Key_Z)
                QTest::keyClick(area(), key[0].key(), Qt::ControlModifier);
        }
    }
    QCOMPARE(text(), QString("ab"));
}

void TestMissingSettings::otherStateIcons()
{
    const auto icon = [this] { return m_window->documentTabs()->tabBar()->tabIcon(0).pixmap(32, 32).toImage(); };
    const auto icons = [&] {
        QList<QImage> all;
        write("a");
        all << icon();
        area()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("b"));
        all << icon();
        return all;
    };
    for (const QImage &image : icons())
        QVERIFY(image.isNull());  // the first set has the dot and no more
    QList<QImage> all;
    page<TabsPage>()->otherIconsBox()->setChecked(true);
    all += icons();
    m_appearance->setTheme(Theme::Dark);
    QCoreApplication::processEvents();
    all += icons();
    for (int one = 0; one < all.size(); ++one) {
        for (int other = one + 1; other < all.size(); ++other)
            QVERIFY2(all[one] != all[other], qPrintable(QString("%1 %2").arg(one).arg(other)));
    }
}

void TestMissingSettings::theFolderOfTheCopies()
{
    const StartupPage *startup = page<StartupPage>();
    QCOMPARE(QDir::fromNativeSeparators(startup->copiesField()->text()), path("backup"));
    QVERIFY(startup->copiesField()->isReadOnly() && startup->copiesField()->isEnabled());
    QTest::keyClicks(startup->copiesField(), "x");
    QCOMPARE(QDir::fromNativeSeparators(startup->copiesField()->text()), path("backup"));
    QDir(path("backup")).removeRecursively();
    QDesktopServices::setUrlHandler("file", this, "takeUrl");
    startup->openCopiesButton()->click();
    QDesktopServices::unsetUrlHandler("file");
    QCOMPARE(m_opened, QUrl::fromLocalFile(path("backup")));
    QVERIFY(QDir(path("backup")).exists());
    QVERIFY(!m_preferences->window()->hasChanges());
}

void TestMissingSettings::expressionsBackward_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QString>("expression");
    QTest::addColumn<int>("caret");
    QTest::addColumn<QList<int>>("starts");  // of the matches, one Find Previous after the other
    QTest::newRow("words") << QByteArray("one two three") << "\\w+" << 13 << QList<int>{8, 4, 0, 8};
    QTest::newRow("in a word") << QByteArray("one two three") << "\\w+" << 6 << QList<int>{0, 8};  // "two" ends behind the caret
    QTest::newRow("as Count") << QByteArray("aaaaa") << "aa" << 5 << QList<int>{2, 0, 2};
    QTest::newRow("several lines") << QByteArray("a\nb\na\nb\n") << "a\\nb" << 8 << QList<int>{4, 0, 4};
    QTest::newRow("looks behind") << QByteArray("xa ya xa") << "(?<=x)a" << 8 << QList<int>{7, 1, 7};
    QTest::newRow("other alphabets") << QByteArray("\xC3\xA9\xC3\xA9 \xE2\x82\xAC \xC3\xA9") << "\xC3\xA9+" << 11 << QList<int>{9, 0, 9};
}

void TestMissingSettings::expressionsBackward()
{
    QFETCH(QByteArray, text);
    QFETCH(QString, expression);
    QFETCH(int, caret);
    QFETCH(QList<int>, starts);
    change([](FindSettings &find) { find.searchesExpressionsBackward = true; });
    write(text);
    open(expression, "");
    QVERIFY(button<QCheckBox>("Backward direction")->isEnabled());
    select(static_cast<Scintilla::uptr_t>(caret), caret);
    for (const int start : starts) {
        run(Command::FindPrevious);
        QCOMPARE(selected().start, start);
    }
    QCOMPARE(message(), QString("Find: Reached document beginning, first occurrence from the bottom found."));
    // The same with the tick box, where Shift+Enter goes forward.
    button<QCheckBox>("Backward direction")->setChecked(true);
    select(static_cast<Scintilla::uptr_t>(caret), caret);
    press("Find Next");
    QCOMPARE(selected().start, starts.first());
    QCOMPARE(m_asked, 0);
    button<QCheckBox>("Wrap around")->setChecked(false);
    select(0, 0);
    press("Find Next");
    QVERIFY(message().startsWith("Find: Can't find the text"));
}

void TestMissingSettings::backwardGoesOverPlacesWithoutText()
{
    change([](FindSettings &find) { find.searchesExpressionsBackward = true; });
    write("ab\ncd\nef");
    open("^", "");
    select(8, 8);
    for (const int start : {6, 3, 0, 6}) {
        run(Command::FindPrevious);
        QCOMPARE(selected(), (Range{start, start}));
    }
}

void TestMissingSettings::replacingExpressionsBackward()
{
    change([](FindSettings &find) { find.searchesExpressionsBackward = true; });
    write("a1 b2 c3");
    open("([a-z])(\\d)", "$2$1");
    button<QCheckBox>("Backward direction")->setChecked(true);
    select(8, 8);
    press("Replace");
    QCOMPARE(selected(), (Range{6, 8}));
    press("Replace");
    QCOMPARE(text(), QString("a1 b2 3c"));
    QCOMPARE(selected(), (Range{3, 5}));
    press("Replace");
    press("Replace");
    QCOMPARE(text(), QString("1a 2b 3c"));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced. No more occurrences were found."));
}

void TestMissingSettings::anExpressionBackwardThatNeverEnds()
{
    change([](FindSettings &find) { find.searchesExpressionsBackward = true; });
    write(QByteArray(40, 'a') + "!");
    open("(a+)+$", "");
    select(41, 41);
    run(Command::FindPrevious);
    QCOMPARE(message(), QString("Find: This regular expression takes too long. The search was stopped."));
    QVERIFY(QApplication::overrideCursor() == nullptr);
}

void TestMissingSettings::backwardIsRefusedByDefault()
{
    write("aaa");
    open("a", "");
    select(2, 2);
    QVERIFY(!button<QCheckBox>("Backward direction")->isEnabled());
    run(Command::FindPrevious);
    QCOMPARE(m_asked, 1);
    QCOMPARE(selected(), (Range{2, 2}));
    page<SearchPage>()->expressionsBackBox()->setChecked(true);  // the open window follows at once
    QVERIFY(button<QCheckBox>("Backward direction")->isEnabled());
    run(Command::FindPrevious);
    QCOMPARE(m_asked, 1);
    QCOMPARE(selected(), (Range{1, 2}));
}

void TestMissingSettings::replaceStays()
{
    change([](FindSettings &find) { find.staysAfterReplace = true; });
    write("one two one");
    open("one", "ONE");
    select(0, 0);
    press("Replace");
    QCOMPARE(selected(), (Range{0, 3}));
    press("Replace");
    QCOMPARE(text(), QString("ONE two one"));
    QCOMPARE(selected(), (Range{3, 3}));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced."));
    press("Replace");  // goes on to the next one, and never replaces its own text again
    QCOMPARE(selected(), (Range{8, 11}));
    press("Replace");
    QCOMPARE(text(), QString("ONE two ONE"));
}

void TestMissingSettings::replaceStaysAtAPlaceWithoutText()
{
    change([](FindSettings &find) { find.staysAfterReplace = true; });
    write("ab\ncd");
    open("$", ";");
    select(0, 0);
    for (int click = 0; click < 4; ++click)
        press("Replace");
    QCOMPARE(text(), QString("ab;\ncd;"));
}

void TestMissingSettings::replaceInAllWithoutAsking()
{
    write("one");
    open("one", "two");
    press("Replace All in All Opened Documents");
    QCOMPARE(m_asked, 1);
    QCOMPARE(text(), QString("two"));
    page<SearchPage>()->askBox()->setChecked(false);
    write("one");
    press("Replace All in All Opened Documents");
    QCOMPARE(m_asked, 1);
    QCOMPARE(text(), QString("two"));
    run(Command::Undo);
    QCOMPARE(text(), QString("one"));
}

void TestMissingSettings::howMuchIsRemembered()
{
    write("x");
    open("x", "y");
    const auto findAll = [this](int from, int to) {
        for (int number = from; number <= to; ++number) {
            field("findWhat")->setText(QString("text%1").arg(number));
            press("Find Next");
        }
    };
    findAll(1, 12);
    QCOMPARE(field("findWhat")->count(), 10);
    SearchPage *search = page<SearchPage>();
    search->textsBox()->setValue(3);
    QCOMPARE(field("findWhat")->count(), 3);
    QCOMPARE(field("findWhat")->itemText(0), QString("text12"));
    search->revert();  // Cancel, Discard: they come back
    QCOMPARE(field("findWhat")->count(), 10);
    search->textsBox()->setValue(3);
    applySettings();
    search->textsBox()->setValue(30);
    QCOMPARE(field("findWhat")->count(), 3);  // gone for good
    applySettings();
    findAll(20, 60);
    QCOMPARE(field("findWhat")->count(), 30);
    search->textsBox()->setValue(0);
    applySettings();
    findAll(70, 71);
    QCOMPARE(field("findWhat")->count(), 0);
    QCOMPARE(field("replaceWith")->count(), 0);
    press("Replace");
    QCOMPARE(field("replaceWith")->count(), 1);  // it has its own number
    startProgram();
    open("x", "y");
    QCOMPARE(field("findWhat")->count(), 0);
    QCOMPARE(field("replaceWith")->count(), 1);
    // Also when Find was not opened before OK.
    startProgram();
    page<SearchPage>()->replacementsBox()->setValue(0);
    applySettings();
    page<SearchPage>()->replacementsBox()->setValue(5);
    open("x", "y");
    QCOMPARE(field("replaceWith")->count(), 0);
}

void TestMissingSettings::everythingIsKeptAndDiscarded()
{
    const auto change = [this] {
        page<TypingPage>()->controlBox()->setChecked(false);
        page<TabsPage>()->otherIconsBox()->setChecked(true);
        SearchPage *search = page<SearchPage>();
        search->askBox()->setChecked(false);
        search->stayBox()->setChecked(true);
        search->expressionsBackBox()->setChecked(true);
        search->textsBox()->setValue(4);
        search->replacementsBox()->setValue(30);
    };
    const auto areChanged = [this] {
        const FindSettings find = m_window->finder()->settings();
        const bool all = !m_window->textEditing()->typing().keepsControlCharactersOut && m_window->documentTabs()->settings().hasOtherIcons
                         && !find.asksBeforeReplacingInAll && find.staysAfterReplace && find.searchesExpressionsBackward && find.rememberedTexts == 4
                         && find.rememberedReplacements == 30;
        const bool none = m_window->textEditing()->typing() == TypingRules() && m_window->documentTabs()->settings() == TabSettings() && find == FindSettings();
        return all ? 1 : none ? 0 : -1;
    };
    QCOMPARE(areChanged(), 0);
    change();
    QCOMPARE(areChanged(), 1);
    QVERIFY(m_preferences->window()->hasChanges());
    const auto everyPage = [this](auto &&act) {
        act(page<TypingPage>());
        act(page<TabsPage>());
        act(page<SearchPage>());
    };
    everyPage([](CSettingsSection *each) { each->revert(); });
    QCOMPARE(areChanged(), 0);
    QVERIFY(!m_preferences->window()->hasChanges());
    change();
    applySettings();
    startProgram();
    QCOMPARE(areChanged(), 1);
    QVERIFY(!page<TypingPage>()->controlBox()->isChecked() && page<TabsPage>()->otherIconsBox()->isChecked() && !page<SearchPage>()->askBox()->isChecked());
    QVERIFY(!m_preferences->window()->hasChanges());
    everyPage([](CSettingsSection *each) { each->restoreDefaults(); });
    QCOMPARE(areChanged(), 0);
}

void TestMissingSettings::whatIsWrongInTheSettingsFile()
{
    m_settings->setValue("search/remembered-texts", "many");
    m_settings->setValue("search/remembered-replacements", 31);
    startProgram();
    QCOMPARE(m_window->finder()->settings(), FindSettings());
}

void TestMissingSettings::theLanguageListFillsThePage()
{
    LanguagesPage *languages = page<LanguagesPage>();
    CSettingsWindow *settings = m_preferences->window();
    settings->setCurrentSection(26);
    const auto *scroll = qobject_cast<const QScrollArea *>(languages->parentWidget()->parentWidget());
    QVERIFY(scroll != nullptr);
    for (const int scale : {100, 200}) {
        setProgramScale(scale);
        QTRY_VERIFY(settings->minimumHeight() >= std::min(settings->section(0)->sizeHint().height(), 700));  // the pages measure themselves first
        int before = 0;
        for (const QSize size : {QSize(1, 1), QSize(1000, 700) * scale / 100, QSize(1200, 1100) * scale / 100}) {
            settings->resize(size);
            QTRY_VERIFY(!scroll->verticalScrollBar()->isVisible() && scroll->viewport()->height() >= languages->minimumSizeHint().height());
            QCoreApplication::processEvents();
            QVERIFY(languages->languageList()->height() > before);
            before = languages->languageList()->height();
            const QCheckBox *lowest = languages->backslashBox();
            const int bottom = lowest->mapTo(languages, QPoint(0, lowest->height())).y();
            QVERIFY(bottom <= scroll->viewport()->height() && bottom > scroll->viewport()->height() - 40 * scale / 100);
        }
    }
}

void TestMissingSettings::theNamesOfTheSectionsFit()
{
    auto settings = std::make_unique<CSectionsWindow>(nullptr, QString(), QSize(900, 620), QSize(200, 100));
    settings->enableSearch();
    for (int number = 1; number <= 37; ++number)
        settings->addSection(number == 20 ? QString("Languages and the rest") : QString("Section %1").arg(number), new QWidget);
    settings->show();
    const QListWidget *list = settings->sectionList();
    for (const int scale : {100, 150, 200}) {
        setProgramScale(scale);
        settings->resize(QSize(900, 620) * scale / 100);
        QTest::qWait(50);
        QVERIFY(list->verticalScrollBar()->isVisible());
        const int withBar = list->viewport()->width();
        const int width = list->width();
        settings->searchField()->setText("languages");
        QTest::qWait(50);
        QCOMPARE(list->width(), width);  // it doesn't jump while the user types
        settings->searchField()->clear();
        settings->resize(QSize(900, 1400) * scale / 100);
        QTest::qWait(50);
        QVERIFY(!list->verticalScrollBar()->isVisible());
        QCOMPARE(list->viewport()->width(), withBar);
        QVERIFY(list->width() < width);
    }
}

QTEST_MAIN(TestMissingSettings)
#include "test_settings_at_work.moc"
