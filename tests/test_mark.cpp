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

#include "user_folders.h"
#include <QLocale>
#include "application_setup.h"
#include "documents/bookmarks.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/text_styler.h"
#include "document_map/map_picture.h"
#include "highlights/text_highlights.h"
#include "main_window.h"
#include "marks/mark_commands.h"
#include "marks/text_marks.h"
#include "preferences.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings/settings_folder.h"
#include "chrono/look/theme.h"
#include "settings_pages/highlighting_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCheckBox>
#include <QClipboard>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLineEdit>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_mark.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.94: Initial release

using namespace chrono_text;

class TestMark : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void allOccurrences();
    void oneOccurrenceAndClear();
    void theLastColorIsOnTop();
    void aMarkHasTheFrameOfTheTheme();
    void marksMoveWithTheText();
    void jumping();
    void copying();
    void theTabMark();
    void inTheSelectionOnly();
    void aMistakeInAnExpression();
    void aMillionMatches();
    void closingWhileMarking();
    void cloneAndMap();
    void theColorsStandInFront();

private:
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    void start();
    void end();
    template<typename Page> Page *page() const { return m_preferences->window()->findChild<Page *>(); }

    std::vector<Question> m_questions;
    Answer m_answer = Answer::Cancel;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;

    void open(const QByteArray &text);
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    void select(Scintilla::sptr_t from, Scintilla::sptr_t to) const;
    QAction *action(const QStringList &path) const;
    void run(const QString &menu, const QString &item) const;
    QByteArray marked(int kind) const;
    FindWindow *markWindow() const;
    void click(const QString &name) const;
    QCheckBox *box(const QString &name) const;
    QString result() const;
};

// The whole home folder is made up: the real settings and file types are never read or written.
void TestMark::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useHomeIn(m_folder->path());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation), m_folder->path()));
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation), m_folder->path()));
    m_answer = Answer::Cancel;
    start();
}

void TestMark::cleanup()
{
    end();
    m_folder.reset();
    setProgramScale(100);
}

void TestMark::end()
{
    if (m_window)
        m_window->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestMark::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestMark::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

void TestMark::start()
{
    end();
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at(HOME_DATA "/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestMark::open(const QByteArray &text)
{
    write("a.txt", text);
    m_window->fileCommands()->openPath(at("a.txt"));
    m_window->activateWindow();
    area()->setFocus();
}

void TestMark::select(Scintilla::sptr_t from, Scintilla::sptr_t to) const
{
    area()->send(SCI_SETSEL, static_cast<Scintilla::uptr_t>(from), to);
}

QAction *TestMark::action(const QStringList &path) const
{
    QList<QAction *> actions = m_window->menuBar()->actions();
    QAction *found = nullptr;
    for (const QString &name : path) {
        found = nullptr;
        for (QAction *each : actions) {
            if (each->text().remove('&') == name)
                found = each;
        }
        if (found == nullptr)
            return nullptr;
        if (found->menu() != nullptr)
            actions = found->menu()->actions();
    }
    return found;
}

void TestMark::run(const QString &menu, const QString &item) const
{
    QAction *wanted = action({"Search", menu, item});
    QVERIFY2(wanted != nullptr && wanted->isEnabled(), qPrintable(menu + ' ' + item));
    wanted->trigger();
}

QByteArray TestMark::marked(int kind) const
{
    QByteArrayList parts;
    const QByteArray text = m_window->documentTabs()->current()->bytes();
    for (const text_marks::Range &piece : text_marks::pieces(area(), kind))
        parts << QByteArray::number(piece.start) + ':' + text.mid(piece.start, piece.end - piece.start);
    return parts.join('|');
}

FindWindow *TestMark::markWindow() const
{
    m_window->finder()->open(FindWindow::Tab::Mark);
    return m_window->finder()->window();
}

void TestMark::click(const QString &name) const
{
    for (QPushButton *button : m_window->finder()->window()->findChildren<QPushButton *>()) {
        if (button->text().remove('&') == name && button->isVisible()) {
            button->click();
            return;
        }
    }
    QFAIL(qPrintable("no button " + name));
}

QCheckBox *TestMark::box(const QString &name) const
{
    for (QCheckBox *each : m_window->finder()->window()->findChildren<QCheckBox *>()) {
        if (each->text().remove('&') == name)
            return each;
    }
    return nullptr;
}

QString TestMark::result() const
{
    return m_window->finder()->window()->result()->text();
}

void TestMark::allOccurrences()
{
    open("one One onely one\n");
    select(1, 1);
    run("Mark All Occurrences", "Color 2");
    QCOMPARE(marked(2), QByteArray("0:one|4:One|14:one"));
    QCOMPARE(marked(1), QByteArray());
    // A part of a word is found too, also with whole word on.
    select(8, 10);
    run("Mark All Occurrences", "Color 1");
    QCOMPARE(marked(1), QByteArray("0:on|4:On|8:on|14:on"));
    QCOMPARE(text_search::selection(area()), (text_search::Range{8, 10}));
    // Both choices are in Settings.
    run("Clear Marks", "Clear All Colors");
    m_preferences->open();
    page<HighlightingPage>()->marksCaseBox()->setChecked(true);
    page<HighlightingPage>()->marksWholeBox()->setChecked(false);
    m_preferences->window()->apply();
    select(0, 0);
    run("Mark All Occurrences", "Color 3");
    QCOMPARE(marked(3), QByteArray("0:one|8:one|14:one"));
    start();
    QVERIFY(m_window->textHighlights()->rules().marksMatchCase);
    QVERIFY(!m_window->textHighlights()->rules().marksWholeWords);
}

void TestMark::oneOccurrenceAndClear()
{
    open("one one two\n\n");
    select(4, 4);
    run("Mark One Occurrence", "Color 4");
    QCOMPARE(marked(4), QByteArray("4:one"));
    select(5, 9);
    run("Mark One Occurrence", "Color 5");
    QCOMPARE(marked(5), QByteArray("5:ne t"));
    select(12, 12);  // an empty line
    run("Mark One Occurrence", "Color 1");
    run("Mark All Occurrences", "Color 1");
    QCOMPARE(marked(1), QByteArray());
    run("Clear Marks", "Clear Color 4");
    QCOMPARE(marked(4), QByteArray());
    QCOMPARE(marked(5), QByteArray("5:ne t"));
    QVERIFY(!m_window->documentTabs()->current()->isUnsaved());
    QCOMPARE(area()->send(SCI_CANUNDO), 0);
}

void TestMark::theLastColorIsOnTop()
{
    open("abcdef\n");
    const text_marks::Palette &palette = m_window->markCommands()->palette();
    select(0, 4);
    run("Mark One Occurrence", "Color 3");
    select(2, 6);
    run("Mark One Occurrence", "Color 1");
    const auto shown = [this](int place) { return text_marks::shownAt(area(), place).color.value_or(-1); };
    QCOMPARE(shown(0), palette[2].color);
    QCOMPARE(shown(3), palette[0].color);
    select(0, 4);
    run("Mark One Occurrence", "Color 3");
    QCOMPARE(shown(3), palette[2].color);
    run("Clear Marks", "Clear Color 3");
    QCOMPARE(shown(0), -1);
    QCOMPARE(shown(3), palette[0].color);
    QCOMPARE(shown(6), -1);
    // Another theme has other colors.
    const text_marks::Palette before = palette;
    m_window->textStyler()->showDark(true);
    QVERIFY(palette != before);
    QCOMPARE(shown(3), palette[0].color);
}

void TestMark::aMarkHasTheFrameOfTheTheme()
{
    open("abcdef\n");
    select(0, 4);
    run("Mark One Occurrence", "Color 1");
    QVERIFY(!text_marks::shownAt(area(), 0).border);
    m_window->textStyler()->showMode(TextMode::HighContrastDark);
    const int border = m_window->markCommands()->palette()[0].border;
    QVERIFY(border != text_marks::noColor);
    QCOMPARE(text_marks::shownAt(area(), 0).border.value_or(-1), border);
    QVERIFY(!text_marks::shownAt(area(), 5).border);
}

void TestMark::marksMoveWithTheText()
{
    open("ab ab ab");
    select(3, 5);
    run("Mark One Occurrence", "Color 1");
    const auto type = [this](Scintilla::sptr_t place, const char *text) { area()->send(SCI_INSERTTEXT, static_cast<Scintilla::uptr_t>(place), reinterpret_cast<Scintilla::sptr_t>(text)); };
    type(0, "x ");
    QCOMPARE(marked(1), QByteArray("5:ab"));
    type(6, "-");
    QCOMPARE(marked(1), QByteArray("5:a-b"));
    type(8, "!");
    QCOMPARE(marked(1), QByteArray("5:a-b"));
    type(5, "?");
    QCOMPARE(marked(1), QByteArray("6:a-b"));
    // Another tab and back.
    m_window->fileCommands()->newFile();
    QCOMPARE(marked(1), QByteArray());
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents().front());
    QCOMPARE(marked(1), QByteArray("6:a-b"));
}

void TestMark::jumping()
{
    open("aa b aa\n");
    select(0, 1);
    run("Mark One Occurrence", "Color 1");
    select(1, 2);
    run("Mark One Occurrence", "Color 1");  // beside it: another piece
    select(5, 7);
    run("Mark One Occurrence", "Color 1");
    QCOMPARE(marked(1), QByteArray("0:a|1:a|5:aa"));
    select(0, 0);
    const auto at = [this] { const text_search::Range range = text_search::selection(area()); return QByteArray::number(range.start) + '-' + QByteArray::number(range.end); };
    QAction *down = action({"Search", "Jump Down", "Color 1"});
    QCOMPARE(down->shortcut(), QKeySequence("Ctrl+1"));
    QCOMPARE(action({"Search", "Jump Up", "Find Mark"})->shortcut(), QKeySequence("Ctrl+Shift+0"));
    QTest::keyClick(area(), Qt::Key_1, Qt::ControlModifier);
    QCOMPARE(at(), QByteArray("0-1"));
    run("Jump Down", "Color 1");
    QCOMPARE(at(), QByteArray("1-2"));
    run("Jump Down", "Color 1");
    QCOMPARE(at(), QByteArray("5-7"));
    QCOMPARE(m_window->statusBar()->currentMessage(), QString());
    run("Jump Down", "Color 1");
    QCOMPARE(at(), QByteArray("0-1"));
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("Wrap around"));
    run("Jump Up", "Color 1");
    QCOMPARE(at(), QByteArray("5-7"));
    run("Jump Up", "Color 1");
    QCOMPARE(at(), QByteArray("1-2"));
    run("Jump Up", "Color 2");  // without a mark nothing happens
    QCOMPARE(at(), QByteArray("1-2"));
}

void TestMark::copying()
{
    open("one two\r\nthree\r\n");
    QApplication::clipboard()->setText("before");
    run("Copy Marked Text", "All Colors");
    QCOMPARE(QApplication::clipboard()->text(), QString("before"));
    select(4, 7);
    run("Mark One Occurrence", "Color 1");
    select(0, 3);
    run("Mark One Occurrence", "Color 2");
    select(0, 2);
    run("Mark One Occurrence", "Color 3");
    run("Copy Marked Text", "Color 1");
    QCOMPARE(QApplication::clipboard()->text(), QString("two"));
    run("Copy Marked Text", "All Colors");
    QCOMPARE(QApplication::clipboard()->text(), QString("one\r\ntwo"));
    select(5, 11);
    run("Mark One Occurrence", "Color 4");
    select(0, 1);
    run("Mark One Occurrence", "Color 4");
    run("Copy Marked Text", "Color 4");
    QCOMPARE(QApplication::clipboard()->text(), QString("o\r\n----\r\nwo\r\nth"));
}

void TestMark::theTabMark()
{
    open("one two one\nthree\none\n");
    select(4, 4);
    FindWindow *window = markWindow();
    QCOMPARE(window->windowTitle(), QString("Mark"));
    window->setText("one");
    for (const char *name : {"Bookmark line", "Purge for each search"})
        QVERIFY(box(name)->isVisible() && !box(name)->isChecked());
    click("Mark All");
    QTRY_COMPARE(result(), QString("Mark: 3 matches in entire file"));
    QCOMPARE(marked(text_marks::ofFind), QByteArray("0:one|8:one|18:one"));
    QCOMPARE(bookmarks::lines(area()), std::vector<bookmarks::Line>());
    window->setText("three");
    click("Mark All");
    QCOMPARE(result(), QString("Mark: 1 match in entire file"));
    QCOMPARE(marked(text_marks::ofFind), QByteArray("0:one|8:one|12:three|18:one"));
    bookmarks::add(area(), {0});
    box("Bookmark line")->setChecked(true);
    box("Purge for each search")->setChecked(true);
    click("Mark All");
    QCOMPARE(marked(text_marks::ofFind), QByteArray("12:three"));
    QCOMPARE(bookmarks::lines(area()), std::vector<bookmarks::Line>{1});
    // The other commands leave the marks of Find.
    run("Clear Marks", "Clear All Colors");
    QCOMPARE(marked(text_marks::ofFind), QByteArray("12:three"));
    click("Copy Marked Text");
    QCOMPARE(QApplication::clipboard()->text(), QString("three"));
    click("Clear all marks");
    QCOMPARE(marked(text_marks::ofFind), QByteArray());
    QCOMPARE(bookmarks::lines(area()), std::vector<bookmarks::Line>());
    // From the caret on.
    box("Wrap around")->setChecked(false);
    window->setText("one");
    click("Mark All");
    QCOMPARE(result(), QString("Mark: 2 matches from caret to end-of-file"));
    QCOMPARE(marked(text_marks::ofFind), QByteArray("8:one|18:one"));
    start();
    QVERIFY(m_window->finder()->options().hasBookmarks && m_window->finder()->options().purgesMarks);
}

void TestMark::inTheSelectionOnly()
{
    open("one one one\none\n");
    markWindow()->setText("one");
    click("Mark All");
    select(2, 9);
    QTRY_VERIFY(box("In selection")->isEnabled());
    box("In selection")->setChecked(true);
    click("Clear all marks");
    QCOMPARE(marked(text_marks::ofFind), QByteArray("0:on|9:ne|12:one"));
    box("In selection")->setChecked(false);
    click("Clear all marks");
    box("In selection")->setChecked(true);
    click("Mark All");
    QCOMPARE(result(), QString("Mark: 1 match in selected text"));
    QCOMPARE(marked(text_marks::ofFind), QByteArray("4:one"));
}

void TestMark::aMistakeInAnExpression()
{
    open("one\n");
    FindWindow *window = markWindow();
    SearchOptions options = window->options();
    options.mode = SearchMode::RegularExpression;
    window->showChoices(options, window->transparency());
    window->setText("(one");
    click("Mark All");
    QCOMPARE(result(), QString("Find: Invalid regular expression"));
    window->setText("o|e");
    click("Mark All");
    QCOMPARE(marked(text_marks::ofFind), QByteArray("0:o|2:e"));
}

void TestMark::aMillionMatches()
{
    open((QByteArray("a ").repeated(40) + "\n").repeated(25'000));
    FindWindow *window = markWindow();
    window->setText("a");
    QElapsedTimer clock;
    clock.start();
    click("Mark All");
    qInfo() << "returned after" << clock.elapsed();
    QVERIFY(clock.elapsed() < 1000);
    QCOMPARE(result(), QString("Mark: marking... Esc stops it."));
    QTest::keyClick(window, Qt::Key_Escape);
    QCOMPARE(result(), QString("Mark: stopped"));
    QVERIFY(window->isVisible());
    clock.restart();
    click("Mark All");
    QTRY_COMPARE_WITH_TIMEOUT(result(), QString("Mark: " + QLocale().toString(1000000) + " matches in entire file"), 10000);
    QTest::qWait(0);
    qInfo() << "marked after" << clock.elapsed();
    clock.restart();
    click("Clear all marks");
    qInfo() << "cleared after" << clock.elapsed();
    QCOMPARE(marked(text_marks::ofFind), QByteArray());
}

void TestMark::closingWhileMarking()
{
    const QByteArray many = (QByteArray("a ").repeated(40) + "\n").repeated(25'000);
    for (const bool isFromMenu : {false, true}) {
        open(many);
        if (isFromMenu) {
            select(0, 1);
            run("Mark All Occurrences", "Color 1");
        } else {
            markWindow()->setText("a");
            click("Mark All");
            QCOMPARE(result(), QString("Mark: marking... Esc stops it."));
        }
        m_window->fileCommands()->close(m_window->documentTabs()->current());
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QTest::qWait(50);
        QCOMPARE(marked(1), QByteArray());
    }
}

void TestMark::cloneAndMap()
{
    open("one two\n");
    select(0, 3);
    const MapPlace place{.rows = 2, .firstRow = 0, .rowsInView = 2, .lastFirst = 0, .top = 0, .rowHeight = 4};
    const QImage before = MapPicture().draw(area(), QSize(40, 20), place, 2).value();
    run("Mark All Occurrences", "Color 1");
    const QImage after = MapPicture().draw(area(), QSize(40, 20), place, 2).value();
    QVERIFY(before.copy(0, 0, 6, 4) != after.copy(0, 0, 6, 4));
    QCOMPARE(before.copy(6, 0, 30, 20), after.copy(6, 0, 30, 20));
    Document *document = m_window->documentTabs()->current();
    ScintillaEditBase *other = document->addTextArea(m_window.get());
    QCOMPARE(text_marks::pieces(other, 1).size(), 1U);
    QCOMPARE(other->send(SCI_INDICGETSTYLE, 18), INDIC_FULLBOX);
    // Read again, the marks are gone.
    document->setTextFromFile("one two\n");
    QCOMPARE(marked(1), QByteArray());
}

void TestMark::theColorsStandInFront()
{
    for (const char *menu : {"Mark All Occurrences", "Mark One Occurrence", "Jump Up", "Jump Down", "Copy Marked Text"}) {
        for (int color = 1; color <= 5; ++color) {
            const QAction *item = action({"Search", menu, "Color " + QString::number(color)});
            QVERIFY(item != nullptr && item->isEnabled() && !item->icon().isNull());
        }
    }
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestMark test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_mark.moc"
