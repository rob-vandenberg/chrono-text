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

#include "documents/document.h"
#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/line_ending_menu.h"
#include "main_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCloseEvent>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_eol_conversion.cpp 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: A file without write permission can be changed here
// v0.0.23: Initial release

using namespace chrono_text;

namespace {

void writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}

void type(Document *document, const char *text)
{
    document->textArea()->send(SCI_ADDTEXT, qstrlen(text), reinterpret_cast<Scintilla::sptr_t>(text));
}

const QByteArray mixed("one\r\ntwo\nthree\rfour\r\n");

} // namespace

class TestEolConversion : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void everyLineEndingBecomesTheChosenOne_data();
    void everyLineEndingBecomesTheChosenOne();
    void enterAndTheStatusBarFollowAtOnce();
    void theTabGetsUnsavedChangesAndTheFileStaysAsItWas();
    void oneUndoPutsEveryLineEndingBack();
    void aReadOnlyTextIsNotConverted();
    void theTabsOwnLineEndingIsGreyedOut();
    void onlyTheCurrentTabIsConverted();
    void aConvertedTabKeepsItsLineEndingBetweenStarts();

private:
    QString path(const QString &name) const { return m_folder->filePath(name); }
    Document *current() const { return m_window->documentTabs()->current(); }
    FileCommands *files() const { return m_window->fileCommands(); }
    QAction *item(int mode) const { return m_window->lineEndingMenuItems()->convertAction(mode); }
    Document *openMixed()
    {
        writeFile(path("mixed.txt"), mixed);
        return files()->openPath(path("mixed.txt"));
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<MainWindow> m_window;
};

void TestEolConversion::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_window = std::make_unique<MainWindow>();
}

void TestEolConversion::cleanup()
{
    m_window.reset();
    m_folder.reset();
}

void TestEolConversion::everyLineEndingBecomesTheChosenOne_data()
{
    QTest::addColumn<int>("mode");
    QTest::addColumn<QByteArray>("converted");
    QTest::newRow("windows") << int(SC_EOL_CRLF) << QByteArray("one\r\ntwo\r\nthree\r\nfour\r\n");
    QTest::newRow("unix") << int(SC_EOL_LF) << QByteArray("one\ntwo\nthree\nfour\n");
    QTest::newRow("macintosh") << int(SC_EOL_CR) << QByteArray("one\rtwo\rthree\rfour\r");
}

void TestEolConversion::everyLineEndingBecomesTheChosenOne()
{
    QFETCH(int, mode);
    QFETCH(QByteArray, converted);
    Document *document = openMixed();
    QVERIFY(document != nullptr);
    LineEndingMenu::convert(document, mode);
    QCOMPARE(document->bytes(), converted);
    QCOMPARE(document->lineEnding(), mode);
}

void TestEolConversion::enterAndTheStatusBarFollowAtOnce()
{
    Document *document = openMixed();
    QCOMPARE(m_window->documentStatusBar()->fieldTexts().at(3), QString("Windows (CR LF)"));
    item(SC_EOL_CR)->trigger();
    QCOMPARE(m_window->documentStatusBar()->fieldTexts().at(3), QString("Macintosh (CR)"));
    document->textArea()->send(SCI_DOCUMENTEND);
    document->textArea()->send(SCI_NEWLINE);
    QVERIFY(document->bytes().endsWith("four\r\r"));
}

void TestEolConversion::theTabGetsUnsavedChangesAndTheFileStaysAsItWas()
{
    Document *document = openMixed();
    QVERIFY(!document->isUnsaved());
    item(SC_EOL_LF)->trigger();
    QVERIFY(document->isUnsaved());
    QVERIFY(m_window->windowTitle().startsWith("*"));
    QFile file(path("mixed.txt"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), mixed);
}

void TestEolConversion::oneUndoPutsEveryLineEndingBack()
{
    Document *document = openMixed();
    item(SC_EOL_LF)->trigger();
    document->textArea()->send(SCI_UNDO);
    QCOMPARE(document->bytes(), mixed);
    QVERIFY(!document->isUnsaved());
    QCOMPARE(document->lineEnding(), int(SC_EOL_LF));  // the tab's line ending stays the chosen one
}

void TestEolConversion::aReadOnlyTextIsNotConverted()
{
    Document *document = openMixed();
    QVERIFY(QFile::setPermissions(path("mixed.txt"), QFileDevice::ReadOwner));
    item(SC_EOL_LF)->trigger();  // only saving the file fails
    QCOMPARE(document->lineEnding(), int(SC_EOL_LF));
    QVERIFY(document->isUnsaved());
    document->textArea()->send(SCI_UNDO);
    document->setLineEnding(SC_EOL_CRLF);
    // Read-only in the program: the text area does not take changes.
    QVERIFY(QFile::setPermissions(path("mixed.txt"), QFileDevice::ReadOwner | QFileDevice::WriteOwner));
    document->textArea()->send(SCI_SETREADONLY, 1);
    item(SC_EOL_LF)->trigger();
    QCOMPARE(document->bytes(), mixed);
    QCOMPARE(document->lineEnding(), int(SC_EOL_CRLF));
}

void TestEolConversion::theTabsOwnLineEndingIsGreyedOut()
{
    // The new tab is Unix (LF).
    QVERIFY(!item(SC_EOL_LF)->isEnabled());
    QVERIFY(item(SC_EOL_CRLF)->isEnabled());
    QVERIFY(item(SC_EOL_CR)->isEnabled());
    files()->newFile();  // two new tabs, so opening a file replaces neither
    Document *mixedTab = openMixed();
    QCOMPARE(current(), mixedTab);
    QVERIFY(!item(SC_EOL_CRLF)->isEnabled());
    QVERIFY(item(SC_EOL_LF)->isEnabled());
    item(SC_EOL_CR)->trigger();
    QVERIFY(!item(SC_EOL_CR)->isEnabled());
    QVERIFY(item(SC_EOL_CRLF)->isEnabled());
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents().front());
    QVERIFY(!item(SC_EOL_LF)->isEnabled());
    QVERIFY(item(SC_EOL_CR)->isEnabled());
}

void TestEolConversion::onlyTheCurrentTabIsConverted()
{
    Document *first = current();
    type(first, "a\nb\n");
    Document *second = openMixed();
    item(SC_EOL_CR)->trigger();
    QCOMPARE(second->bytes(), QByteArray("one\rtwo\rthree\rfour\r"));
    QCOMPARE(first->bytes(), QByteArray("a\nb\n"));
    QCOMPARE(first->lineEnding(), int(SC_EOL_LF));
}

void TestEolConversion::aConvertedTabKeepsItsLineEndingBetweenStarts()
{
    const QString backup = path("backup");
    writeFile(path("one line.txt"), "no line ending");
    {
        MainWindow first(nullptr, backup);
        Document *converted = first.documentTabs()->current();
        type(converted, "a\nb");
        first.lineEndingMenuItems()->convertAction(SC_EOL_CRLF)->trigger();
        // A file without a line ending: the conversion changes no text, only what Enter inserts.
        Document *plain = first.fileCommands()->openPath(path("one line.txt"));
        first.lineEndingMenuItems()->convertAction(SC_EOL_CR)->trigger();
        QVERIFY(!plain->isUnsaved());
        QCloseEvent event;
        QCoreApplication::sendEvent(&first, &event);
        QVERIFY(event.isAccepted());
    }
    MainWindow second(nullptr, backup);
    QCOMPARE(second.documentTabs()->count(), 2);
    Document *converted = second.documentTabs()->documents().at(0);
    QCOMPARE(converted->bytes(), QByteArray("a\r\nb"));
    QCOMPARE(converted->lineEnding(), int(SC_EOL_CRLF));
    QVERIFY(converted->isUnsaved());
    QCOMPARE(second.documentTabs()->documents().at(1)->lineEnding(), int(SC_EOL_CR));
}

QTEST_MAIN(TestEolConversion)
#include "test_eol_conversion.moc"
