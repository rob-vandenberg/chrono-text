#include "documents/document.h"
#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "main_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QFile>
#include <QLocale>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_status_bar.cpp 0.0.15

// --- Version history ----------------------------------------------------
// v0.0.15: Initial release

using namespace chrono_text;

class TestStatusBar : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void aNewFileShowsItsSixFields();
    void lengthCountsBytesAndColCountsTabs();
    void numbersHaveTheSystemsSeparators();
    void oneSelectionShowsCharactersAndLines();
    void aColumnSelectionShowsRowsAndWidth();
    void severalSelectionsShowTheirCount();
    void anOpenedFileShowsItsLineEndingAndEncoding();
    void insertSwitchesToOvr();
    void theFieldsFollowTheCurrentTab();

private:
    // The text area reports a moved caret or selection while it paints, as on screen.
    QStringList fields() const
    {
        area()->repaint();
        return m_window->documentStatusBar()->fieldTexts();
    }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    void type(const char *text) { area()->send(SCI_ADDTEXT, qstrlen(text), reinterpret_cast<Scintilla::sptr_t>(text)); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<MainWindow> m_window;
};

void TestStatusBar::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_window = std::make_unique<MainWindow>();
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    m_window->fileCommands()->setAsker([](QWidget *, const Question &question) { return question.answers.front(); });
}

void TestStatusBar::cleanup()
{
    m_window.reset();
    m_folder.reset();
}

void TestStatusBar::aNewFileShowsItsSixFields()
{
    QCOMPARE(fields(), QStringList({"Normal text file", "length: 0    lines: 1", "Ln: 1    Col: 1    Pos: 1", "Unix (LF)",
                                    "UTF-8", "INS"}));
}

void TestStatusBar::lengthCountsBytesAndColCountsTabs()
{
    type("ab\t\xC3\xA9");  // "é" is two bytes
    QCOMPARE(fields()[1], QString("length: 5    lines: 1"));
    QCOMPARE(fields()[2], QString("Ln: 1    Col: 10    Pos: 6"));  // the tab reaches column 9 at the default width 8
    type("\nx");
    QCOMPARE(fields()[1], QString("length: 7    lines: 2"));
    QCOMPARE(fields()[2], QString("Ln: 2    Col: 2    Pos: 8"));
}

void TestStatusBar::numbersHaveTheSystemsSeparators()
{
    const QByteArray many(1500, 'x');
    area()->send(SCI_ADDTEXT, static_cast<Scintilla::uptr_t>(many.size()), reinterpret_cast<Scintilla::sptr_t>(many.constData()));
    QCOMPARE(fields()[1], QString("length: %1    lines: 1").arg(QLocale::system().toString(1500)));
}

void TestStatusBar::oneSelectionShowsCharactersAndLines()
{
    type("h\xC3\xA9llo\nworld");
    area()->send(SCI_SETSEL, 0, 3);
    QCOMPARE(fields()[2], QString("Ln: 1    Col: 3    Sel: 2 | 1"));  // two characters, three bytes
    area()->send(SCI_SETSEL, 0, 10);
    QCOMPARE(fields()[2], QString("Ln: 2    Col: 4    Sel: 9 | 2"));
}

void TestStatusBar::aColumnSelectionShowsRowsAndWidth()
{
    type("abc\nab\nabc");
    area()->send(SCI_SETRECTANGULARSELECTIONANCHOR, 0);
    area()->send(SCI_SETRECTANGULARSELECTIONCARET, 10);
    QVERIFY(fields()[2].endsWith("Sel: 3x3 -> 8"));
    area()->send(SCI_CHARLEFTRECTEXTEND);  // Alt+Shift+Left, as a person narrows the column
    QCOMPARE(fields()[2].section("    ", 2), QString("Sel: 3x2 = 6"));
}

void TestStatusBar::severalSelectionsShowTheirCount()
{
    type("one two three");
    area()->send(SCI_SETMULTIPLESELECTION, 1);
    area()->send(SCI_SETSELECTION, 0, 3);
    area()->send(SCI_ADDSELECTION, 4, 7);
    QVERIFY(fields()[2].endsWith("Sel 2 : 6 | 2"));
}

void TestStatusBar::anOpenedFileShowsItsLineEndingAndEncoding()
{
    const QString path = m_folder->filePath("windows.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("\xEF\xBB\xBFone\r\ntwo");
    file.close();
    m_window->fileCommands()->openPath(path);
    QCOMPARE(fields()[3], QString("Windows (CR LF)"));
    QCOMPARE(fields()[4], QString("UTF-8-BOM"));
}

void TestStatusBar::insertSwitchesToOvr()
{
    QTest::keyClick(area(), Qt::Key_Insert);
    QCOMPARE(fields()[5], QString("OVR"));
    QTest::keyClick(area(), Qt::Key_Insert);
    QCOMPARE(fields()[5], QString("INS"));
}

void TestStatusBar::theFieldsFollowTheCurrentTab()
{
    type("first");
    Document *second = m_window->fileCommands()->newFile();
    QCOMPARE(fields()[1], QString("length: 0    lines: 1"));
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents()[0]);
    QCOMPARE(fields()[1], QString("length: 5    lines: 1"));
    m_window->documentTabs()->setCurrent(second);
    QCOMPARE(fields()[2], QString("Ln: 1    Col: 1    Pos: 1"));
}

QTEST_MAIN(TestStatusBar)
#include "test_status_bar.moc"
