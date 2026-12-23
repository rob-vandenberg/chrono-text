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
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "main_window.h"

#include <SciLexer.h>
#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_escape_sequences.cpp 1.2.155

// --- Version history ----------------------------------------------------
// v1.2.155: Initial release

using namespace chrono_text;
using Scintilla::sptr_t;
using Scintilla::uptr_t;

// In a text with the escape sequences of colored output every line can be read.
class TestEscapeSequences : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void plainLinesAreNormalText_data();
    void plainLinesAreNormalText();
    void typedInAndAway();
    void aLargeTextIsStyledAsItIsScrolled();
    void fromAnotherLanguage();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    sptr_t ask(unsigned int message, uptr_t first = 0, sptr_t second = 0) const { return area()->send(message, first, second); }
    // As a person sees it: the window draws the text, and only that gives it its styles.
    void draw() const
    {
        QCoreApplication::processEvents();
        area()->grab();
    }
    void put(const QByteArray &text, const QString &language) const
    {
        document()->setLanguage(language);
        document()->setTextFromFile(text);
        draw();
    }
    int styleAt(sptr_t position) const { return static_cast<int>(ask(SCI_GETSTYLEINDEXAT, static_cast<uptr_t>(position))); }
    int widthOf(sptr_t from, sptr_t to) const { return static_cast<int>(ask(SCI_POINTXFROMPOSITION, 0, to) - ask(SCI_POINTXFROMPOSITION, 0, from)); }
    // Every sign of the line has the style and takes room; empty when so.
    QString wrongIn(sptr_t line, int style) const
    {
        const sptr_t from = ask(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line));
        const sptr_t to = ask(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(line));
        for (sptr_t position = from; position < to; ++position) {
            if (styleAt(position) != style || widthOf(position, position + 1) < 4)
                return QStringLiteral("line %1, sign %2: style %3, width %4").arg(line).arg(position - from).arg(styleAt(position)).arg(widthOf(position, position + 1));
        }
        return {};
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestEscapeSequences::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    m_window->fileCommands()->setAsker([](QWidget *, const Question &) { return Answer::No; });
}

void TestEscapeSequences::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestEscapeSequences::plainLinesAreNormalText_data()
{
    QTest::addColumn<QString>("language");
    QTest::addColumn<QByteArray>("ending");
    for (const char *language : {"escseq", "errorlist"}) {
        QTest::addRow("%s, Unix", language) << QString(language) << QByteArray("\n");
        QTest::addRow("%s, Windows", language) << QString(language) << QByteArray("\r\n");
    }
}

void TestEscapeSequences::plainLinesAreNormalText()
{
    QFETCH(QString, language);
    QFETCH(QByteArray, ending);
    const QByteArrayList lines{"first plain", "second plain", "\x1B[31mred\x1B[0m after", "between, a known one follows", "\x1B[32mgreen", "an unknown one follows",
                               "\x1B[5Junknown", "text follows", "text \x1B[31mred", "", "last plain"};
    put(lines.join(ending), language);
    const bool isEscapeSequence = language == QLatin1String("escseq");
    const int normal = isEscapeSequence ? SCE_ESCSEQ_DEFAULT : SCE_ERR_DEFAULT;
    const auto check = [&] {
        for (const int line : {0, 1, 3, 5, 7, 9, 10})
            QCOMPARE(wrongIn(line, normal), QString());
        // The lines with sequences are as they were.
        const sptr_t red = ask(SCI_POSITIONFROMLINE, 2);
        QCOMPARE(styleAt(red), isEscapeSequence ? SCE_ESCSEQ_IDENTIFIER : SCE_ERR_ESCSEQ);
        QCOMPARE(styleAt(red + 5), isEscapeSequence ? SCE_ESCSEQ_RED_DEFAULT : SCE_ERR_ES_RED);
        QCOMPARE(styleAt(red + 13), normal);
        QCOMPARE(styleAt(ask(SCI_POSITIONFROMLINE, 6)), isEscapeSequence ? SCE_ESCSEQ_UNKNOWN : SCE_ERR_ESCSEQ_UNKNOWN);
        QCOMPARE(styleAt(ask(SCI_POSITIONFROMLINE, 8)), normal);
    };
    check();
    // The sequences themselves show only with All Characters.
    const sptr_t red = ask(SCI_POSITIONFROMLINE, 2);
    QCOMPARE(widthOf(red, red + 5), 0);
    QAction *all = m_window->actionFor(Command::ShowAllCharacters);
    all->trigger();
    draw();
    QVERIFY(widthOf(red, red + 5) > 10);
    check();
    all->trigger();
    draw();
    QCOMPARE(widthOf(red, red + 5), 0);
    check();
}

void TestEscapeSequences::typedInAndAway()
{
    const int start = 6;  // of the second line
    put("first\nsecond\nthird\n", "escseq");
    QCOMPARE(wrongIn(1, SCE_ESCSEQ_DEFAULT), QString());
    ask(SCI_INSERTTEXT, start, reinterpret_cast<sptr_t>("\x1B[31m"));
    draw();
    QCOMPARE(styleAt(start + 5), SCE_ESCSEQ_RED_DEFAULT);
    QCOMPARE(wrongIn(0, SCE_ESCSEQ_DEFAULT), QString());
    QCOMPARE(wrongIn(2, SCE_ESCSEQ_DEFAULT), QString());
    // Its first sign away: what is left of it is text.
    ask(SCI_DELETERANGE, start, 1);
    draw();
    QCOMPARE(wrongIn(1, SCE_ESCSEQ_DEFAULT), QString());
    ask(SCI_INSERTTEXT, start, reinterpret_cast<sptr_t>("\x1B"));
    draw();
    QCOMPARE(styleAt(start + 5), SCE_ESCSEQ_RED_DEFAULT);
    ask(SCI_DELETERANGE, start, 5);
    draw();
    for (const int line : {0, 1, 2})
        QCOMPARE(wrongIn(line, SCE_ESCSEQ_DEFAULT), QString());
}

void TestEscapeSequences::aLargeTextIsStyledAsItIsScrolled()
{
    QByteArray text;
    for (int line = 0; line < 20000; ++line)
        text += line % 100 == 99 ? "\x1B[31mred line\x1B[0m\n" : "a plain line\n";
    put(text, "escseq");
    QVERIFY(ask(SCI_GETENDSTYLED) < ask(SCI_GETLENGTH));  // in pieces, not at once
    for (const int top : {0, 40, 5085, 90, 19950}) {
        ask(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(top));
        draw();
        const auto first = ask(SCI_GETFIRSTVISIBLELINE);
        for (sptr_t line = first; line < first + 20; ++line) {
            if (line % 100 != 99)
                QCOMPARE(wrongIn(line, SCE_ESCSEQ_DEFAULT), QString());
            else
                QCOMPARE(styleAt(ask(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line)) + 5), SCE_ESCSEQ_RED_DEFAULT);
        }
    }
}

void TestEscapeSequences::fromAnotherLanguage()
{
    put("int one = 1; // a comment\n\"text\"\n\x1B[31mred\nint two;\n", "cpp");
    QCOMPARE(styleAt(0), SCE_C_WORD2);
    document()->setLanguage("escseq");
    draw();
    for (const int line : {0, 1, 3})
        QCOMPARE(wrongIn(line, SCE_ESCSEQ_DEFAULT), QString());
}

QTEST_MAIN(TestEscapeSequences)
#include "test_escape_sequences.moc"
