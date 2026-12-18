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
#include "documents/file_commands.h"
#include "function_list/function_list_panel.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLineEdit>
#include <QMenu>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QTreeView>

#include <memory>

// --- Version ------------------------------------------------------------
// test_function_list.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.86: Initial release

using namespace chrono_text;

// View › Function List: the classes and functions of the current text.
class TestFunctionList : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void itShowsClassesAndFunctions();
    void goingToAFunction();
    void theFunctionOfTheCaret();
    void searching();
    void theKeys();
    void sorting();
    void sortingByDefault();
    void itIsMadeAgain();
    void placesMoveWithTheText();
    void everyPlaceStaysRight();
    void eachFileKeepsItsOwnLook();
    void languagesWithoutAList();
    void whatTakesTooLongStops();
    void theOtherArea();

private:
    FunctionList *list() const { return m_window->functionListPanel()->list(); }
    QTreeView *tree() const { return list()->tree(); }
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    void start();
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    Document *open(const QString &name, const QByteArray &text) const;
    // "file: Class- (one two) free"; a folded class with "+".
    QString rows() const;
    QModelIndex row(const QString &name) const;
    QString marked() const { return tree()->currentIndex().data().toString(); }
    void caretTo(const QByteArray &text) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

namespace {

const QByteArray engine = "class Zebra\n{\n    int walk() {\n    }\n    int eat() {\n    }\n};\n\nint speed(int gear)\n{\n    return gear;\n}\n\nclass Ant\n{\n    int carry() {\n    }\n};\n\nint Brake()\n{\n}\n";
const QString engineRows = "engine.cpp: Zebra- (walk eat) Ant- (carry) speed Brake";

} // namespace

void TestFunctionList::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestFunctionList::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestFunctionList::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(1000, 300);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    run(Command::FunctionList);
}

Document *TestFunctionList::open(const QString &name, const QByteArray &text) const
{
    QFile file(m_folder->filePath(name));
    if (!file.open(QIODevice::WriteOnly))
        qFatal("%s", qPrintable(name));
    file.write(text);
    file.close();
    return m_window->fileCommands()->openPath(QFileInfo(file).absoluteFilePath());
}

QString TestFunctionList::rows() const
{
    if (!list()->sentence().isEmpty())
        return list()->sentence();
    const QAbstractItemModel *model = tree()->model();
    const QModelIndex file = model->index(0, 0);
    QStringList all{file.data().toString() + ':'};
    for (int each = 0; each < model->rowCount(file); ++each) {
        const QModelIndex top = model->index(each, 0, file);
        QStringList inside;
        for (int function = 0; function < model->rowCount(top); ++function)
            inside += model->index(function, 0, top).data().toString();
        all += top.data().toString() + (inside.isEmpty() ? QString() : (tree()->isExpanded(top) ? "- (" : "+ (") + inside.join(' ') + ')');
    }
    return all.join(' ');
}

QModelIndex TestFunctionList::row(const QString &name) const
{
    const QModelIndexList found = tree()->model()->match(tree()->model()->index(0, 0), Qt::DisplayRole, name, 1, Qt::MatchExactly | Qt::MatchCaseSensitive | Qt::MatchRecursive);
    if (found.isEmpty())
        qFatal("%s", qPrintable(name));
    return found.constFirst();
}

void TestFunctionList::caretTo(const QByteArray &text) const
{
    area()->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(tabs()->current()->bytes().indexOf(text)));
}

void TestFunctionList::itShowsClassesAndFunctions()
{
    QVERIFY(m_window->actionFor(Command::FunctionList)->isChecked());
    QCOMPARE(m_window->dockWidgetArea(m_window->functionListPanel()), Qt::RightDockWidgetArea);
    open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
    QVERIFY(tree()->isExpanded(tree()->model()->index(0, 0)));
    run(Command::FunctionList);
    QVERIFY(!m_window->functionListPanel()->isVisible() && area()->hasFocus());
    // Hidden it does nothing; shown it has the text of now.
    open("other.py", "def one():\n    pass\n");
    run(Command::FunctionList);
    QTRY_COMPARE(rows(), QString("other.py: one()"));
}

void TestFunctionList::goingToAFunction()
{
    open("engine.cpp", QByteArray("\n").repeated(100) + engine + QByteArray("\n").repeated(100));
    QTRY_COMPARE(rows(), engineRows);
    const QPoint place = tree()->visualRect(row("carry")).center();
    QTest::mouseClick(tree()->viewport(), Qt::LeftButton, {}, place);
    QTest::mouseDClick(tree()->viewport(), Qt::LeftButton, {}, place);
    QVERIFY(area()->hasFocus());
    const auto line = area()->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(area()->send(SCI_GETCURRENTPOS)));
    QCOMPARE(line, Scintilla::sptr_t(115));
    QCOMPARE(area()->send(SCI_GETFIRSTVISIBLELINE), line);
    QCOMPARE(area()->send(SCI_GETSELECTIONEND) - area()->send(SCI_GETSELECTIONSTART), Scintilla::sptr_t(qstrlen("    int carry() {")));
    QTRY_COMPARE(marked(), QString("carry"));
    tree()->setFocus();
    tree()->setCurrentIndex(row("speed"));
    QTest::keyClick(tree(), Qt::Key_Return);
    QVERIFY(area()->hasFocus());
    QCOMPARE(area()->send(SCI_GETFIRSTVISIBLELINE), Scintilla::sptr_t(108));
    // Enter on a class folds it, and goes nowhere.
    tree()->setFocus();
    tree()->setCurrentIndex(row("Zebra"));
    QTest::keyClick(tree(), Qt::Key_Return);
    QVERIFY(!tree()->isExpanded(row("Zebra")));
    QCOMPARE(area()->send(SCI_GETFIRSTVISIBLELINE), Scintilla::sptr_t(108));
}

void TestFunctionList::theFunctionOfTheCaret()
{
    open("engine.cpp", "\n" + engine);
    QTRY_COMPARE(rows(), engineRows);
    QVERIFY(!tree()->currentIndex().isValid());
    caretTo("return gear");
    QTRY_COMPARE(marked(), QString("speed"));
    caretTo("eat()");
    QTRY_COMPARE(marked(), QString("eat"));
    caretTo("    int walk");
    QTRY_COMPARE(marked(), QString("walk"));
    caretTo("class Zebra");
    QTRY_VERIFY(!tree()->currentIndex().isValid());
    // In a folded class the class is marked, and it stays folded.
    tree()->collapse(row("Zebra"));
    caretTo("eat()");
    QTRY_COMPARE(marked(), QString("Zebra"));
    QVERIFY(!tree()->isExpanded(row("Zebra")));
}

void TestFunctionList::searching()
{
    open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
    tree()->collapse(row("Zebra"));
    list()->field()->setFocus();
    QTest::keyClicks(list()->field(), "EA");
    QCOMPARE(rows(), QString("engine.cpp: Zebra- (eat)"));
    QTest::keyClick(list()->field(), Qt::Key_Backspace);
    QCOMPARE(rows(), QString("engine.cpp: Zebra- (eat) speed Brake"));
    QTest::keyClick(list()->field(), Qt::Key_Escape);
    QCOMPARE(list()->field()->text(), QString());
    QCOMPARE(rows(), QString("engine.cpp: Zebra+ (walk eat) Ant- (carry) speed Brake"));
    QVERIFY(list()->field()->hasFocus());
    QTest::keyClick(list()->field(), Qt::Key_Escape);
    QVERIFY(area()->hasFocus());
}

void TestFunctionList::theKeys()
{
    open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
    m_window->functionListPanel()->close();
    run(Command::FunctionList);
    QVERIFY(tree()->hasFocus());
    QTest::keyClick(tree(), Qt::Key_Tab);
    QVERIFY(list()->field()->hasFocus());
    QTest::keyClicks(list()->field(), "speed");
    QTest::keyClick(list()->field(), Qt::Key_Tab);
    QVERIFY(tree()->hasFocus());
    QTest::keyClick(tree(), Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(list()->field()->hasFocus());
    QTest::keyClick(list()->field(), Qt::Key_Tab);
    QTest::keyClick(tree(), Qt::Key_Escape);
    QVERIFY(list()->field()->text().isEmpty() && tree()->hasFocus());
    QTest::keyClick(tree(), Qt::Key_Escape);
    QVERIFY(area()->hasFocus());
    // Delete in the panel is not for the text.
    tree()->setFocus();
    QTest::keyClick(tree(), Qt::Key_Delete);
    QCOMPARE(tabs()->current()->bytes(), engine);
}

void TestFunctionList::sorting()
{
    open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
    caretTo("return gear");
    QTRY_COMPARE(marked(), QString("speed"));
    list()->sortButton()->click();
    QCOMPARE(rows(), QString("engine.cpp: Ant- (carry) Zebra- (eat walk) Brake speed"));
    QCOMPARE(marked(), QString("speed"));
    list()->sortButton()->click();
    QCOMPARE(rows(), engineRows);
}

void TestFunctionList::sortingByDefault()
{
    Document *first = open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
    list()->preferencesButton()->click();
    QMenu *menu = list()->preferencesMenu();
    QVERIFY(menu->isVisible());
    menu->close();
    QCOMPARE(menu->actions().size(), 1);
    QVERIFY(!menu->actions()[0]->isChecked());
    menu->actions()[0]->trigger();
    const QString sorted = "engine.cpp: Ant- (carry) Zebra- (eat walk) Brake speed";
    QCOMPARE(rows(), sorted);
    QVERIFY(list()->sortButton()->isChecked());
    // A choice for one file goes before it.
    list()->sortButton()->click();
    QCOMPARE(rows(), engineRows);
    open("b.cpp", engine);
    QTRY_COMPARE(rows(), QString(sorted).replace("engine", "b"));
    tabs()->setCurrent(first);
    QTRY_COMPARE(rows(), engineRows);
    start();
    QTRY_COMPARE(rows(), sorted);
}

void TestFunctionList::itIsMadeAgain()
{
    Document *document = open("a.py", "def one():\n    pass\n");
    QTRY_COMPARE(rows(), QString("a.py: one()"));
    const QByteArray more = "def two():\n    pass\n";
    const auto add = [this, &more] { area()->send(SCI_APPENDTEXT, static_cast<Scintilla::uptr_t>(more.size()), reinterpret_cast<Scintilla::sptr_t>(more.constData())); };
    add();
    QTest::qWait(150);
    QCOMPARE(rows(), QString("a.py: one()"));  // not while typing
    list()->reloadButton()->click();
    QTRY_COMPARE(rows(), QString("a.py: one() two()"));
    add();
    run(Command::Save);
    QTRY_COMPARE(rows(), QString("a.py: one() two() two()"));
    document->setLanguage("normal", true);
    QTRY_COMPARE(rows(), QString("There is no function list for this language."));
    document->setLanguage("python", true);
    QTRY_COMPARE(rows(), QString("a.py: one() two() two()"));
    // Another text as a whole, such as after a reload from disk.
    QFile file(document->path());
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("def other():\n    pass\n");
    file.close();
    m_window->fileCommands()->reloadFromDisk(document);
    QTRY_COMPARE(rows(), QString("a.py: other()"));
}

void TestFunctionList::placesMoveWithTheText()
{
    open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("// new\n// lines\n"));
    const auto walk = tabs()->current()->bytes().indexOf("    int walk");
    area()->send(SCI_DELETERANGE, static_cast<Scintilla::uptr_t>(walk), 4);
    tree()->setFocus();
    tree()->setCurrentIndex(row("Brake"));
    QTest::keyClick(tree(), Qt::Key_Return);
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), Scintilla::sptr_t(tabs()->current()->bytes().indexOf("int Brake")));
    // Typed while it searches.
    list()->reloadButton()->click();
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("// more\n"));
    QTRY_VERIFY(!list()->search()->isRunning());
    tree()->setFocus();
    tree()->setCurrentIndex(row("speed"));
    QTest::keyClick(tree(), Qt::Key_Return);
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), Scintilla::sptr_t(tabs()->current()->bytes().indexOf("int speed")));
    // Replaced in many places at once: the list is made again by itself.
    for (int line = 0; line < 400; ++line)
        area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("int added()\n{\n}\n"));
    QTRY_VERIFY(rows().count("added") == 400);
}

void TestFunctionList::everyPlaceStaysRight()
{
    QByteArray text;
    for (int number = 0; number < 30; ++number)
        text += "int f" + QByteArray::number(number) + "x()\n{\n}\n";
    open("many.cpp", text);
    QTRY_COMPARE(rows().count("x"), 30);
    // Here and there, before and behind each other, added and taken out.
    const auto change = [this](const QByteArray &before, const QByteArray &added, int removed) {
        const auto place = static_cast<Scintilla::uptr_t>(tabs()->current()->bytes().indexOf(before));
        if (removed > 0)
            area()->send(SCI_DELETERANGE, place, removed);
        area()->send(SCI_INSERTTEXT, place, reinterpret_cast<Scintilla::sptr_t>(added.constData()));
        const QByteArray now = tabs()->current()->bytes();
        for (int number = 0; number < 30; ++number) {
            const QByteArray name = "f" + QByteArray::number(number) + "x";
            if (now.contains(name))
                QCOMPARE(list()->model()->placeOf(row(name)), now.indexOf(name));
        }
    };
    change("int f20x", "// twenty\n", 0);
    change("int f5x", "// five\n", 0);
    change("int f25x", "", 4);
    change("int f2x", "\n\n\n", 0);
    change("int f10x", "// gone\n", 45);
    change("int f28x", "", 0);
    change("int f0x", "// first\n", 0);
    change("int f29x", "// last\n", 0);
}

void TestFunctionList::eachFileKeepsItsOwnLook()
{
    Document *first = open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
    tree()->collapse(row("Ant"));
    list()->field()->setText("ea");
    Document *second = open("b.cpp", engine);
    QTRY_COMPARE(rows(), QString(engineRows).replace("engine", "b"));
    QCOMPARE(list()->field()->text(), QString());
    list()->sortButton()->click();
    tabs()->setCurrent(first);
    QTRY_COMPARE(rows(), QString("engine.cpp: Zebra- (eat)"));
    QCOMPARE(list()->field()->text(), QString("ea"));
    QVERIFY(!list()->sortButton()->isChecked());
    list()->field()->clear();
    QCOMPARE(rows(), QString("engine.cpp: Zebra- (walk eat) Ant+ (carry) speed Brake"));
    list()->reloadButton()->click();
    QTRY_VERIFY(!list()->search()->isRunning());
    QCOMPARE(rows(), QString("engine.cpp: Zebra- (walk eat) Ant+ (carry) speed Brake"));
    tabs()->setCurrent(second);
    QVERIFY(list()->sortButton()->isChecked());
    // Closed, it is forgotten.
    tabs()->remove(first);
    open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
}

void TestFunctionList::languagesWithoutAList()
{
    QTRY_COMPARE(rows(), QString("There is no function list for this language."));
    open("a.json", "{}\n");
    QTRY_COMPARE(rows(), QString("There is no function list for this language."));
    list()->field()->setFocus();
    QTest::keyClick(list()->field(), Qt::Key_Tab);
    QVERIFY(list()->field()->hasFocus());
    Document *document = open("b.cpp", "// nothing\n");
    QTRY_COMPARE(rows(), QString("b.cpp:"));
    const QByteArray script = "function speed(gear) {\n    return gear;\n}\n";
    area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(script.constData()));
    document->setLanguage("javascript", true);  // the one inside HTML
    QTRY_COMPARE(rows(), QString("b.cpp: speed"));
}

void TestFunctionList::whatTakesTooLongStops()
{
    list()->search()->setPatience(50);
    open("large.cpp", engine.repeated(20'000));
    QTRY_VERIFY(list()->sentence().contains("takes too long"));
    // The panel goes on with another file.
    open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
}

void TestFunctionList::theOtherArea()
{
    open("engine.cpp", engine);
    QTRY_COMPARE(rows(), engineRows);
    caretTo("return gear");
    run(Command::CloneToOtherView);
    caretTo("eat()");
    QTRY_COMPARE(marked(), QString("eat"));
    run(Command::FocusOtherView);
    QTRY_COMPARE(marked(), QString("speed"));
    tree()->setCurrentIndex(row("carry"));
    tree()->setFocus();
    QTest::keyClick(tree(), Qt::Key_Return);
    QCOMPARE(tabs()->areaInUse(), 0);
    QCOMPARE(rows(), engineRows);
}

QTEST_MAIN(TestFunctionList)
#include "test_function_list.moc"
