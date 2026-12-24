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

#include "files_on_disk/shown_path.h"
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "completion/auto_completion.h"
#include "completion/completion_list.h"
#include "documents/document_tab_bar.h"
#include "documents/large_files.h"
#include "highlights/same_word.h"
#include "highlights/text_links.h"
#include "view/folding.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QLocale>
#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <functional>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_large_files.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.92: Initial release

using namespace chrono_text;

// What a large file does without, and files that are too large.
class TestLargeFiles : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void whichAreLarge();
    void whatIsOff_data();
    void whatIsOff();
    void theyStayAsTheyWereOpened();
    void atTheNextStart();
    void twoGigabytes();
    void tooLarge();

private:
    static QByteArray text() { return "<b>word word http://example.org word</b>\n" + QByteArray("<p>text</p>\n").repeated(100'000); }
    Scintilla::sptr_t mark(int indicator, int place) const
    {
        return tabs()->current()->textArea()->send(SCI_INDICATORVALUEAT, static_cast<Scintilla::uptr_t>(indicator), place);
    }

    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    FileCommands *files() const { return m_window->fileCommands(); }
    QStringList names() const;
    void start();
    void use(const std::function<void(FileSettings &)> &change) const;

    std::vector<Question> m_questions;
    Answer m_answer = Answer::No;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestLargeFiles::init()
{
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));  // the numbers are written as those of this computer
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestLargeFiles::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestLargeFiles::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    files()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestLargeFiles::use(const std::function<void(FileSettings &)> &change) const
{
    FileSettings settings = files()->settings();
    change(settings);
    files()->setSettings(settings);
}

void TestLargeFiles::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestLargeFiles::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

QStringList TestLargeFiles::names() const
{
    QStringList names;
    for (const Document *document : tabs()->documents())
        names << document->displayName();
    return names;
}

void TestLargeFiles::whichAreLarge()
{
    constexpr qint64 megabyte = 1024 * 1024;
    FileSettings settings;
    QVERIFY(!large_files::limitsFor(200 * megabyte - 1, settings).has_value());
    QVERIFY(large_files::limitsFor(200 * megabyte, settings) == LargeFileLimits());
    settings.largeHasLinks = true;
    QVERIFY(large_files::limitsFor(200 * megabyte, settings)->hasLinks);
    settings.limitsLargeFiles = false;
    QVERIFY(!large_files::limitsFor(200 * megabyte, settings).has_value());
}

void TestLargeFiles::whatIsOff_data()
{
    QTest::addColumn<bool>("isLarge");
    QTest::addColumn<bool>("isLeftOn");
    QTest::newRow("small") << false << false;
    QTest::newRow("large") << true << false;
    QTest::newRow("large, left on") << true << true;
}

void TestLargeFiles::whatIsOff()
{
    QFETCH(const bool, isLarge);
    QFETCH(const bool, isLeftOn);
    const bool isThere = !isLarge || isLeftOn;
    use([&](FileSettings &each) {
        each.largeFrom = isLarge ? 1 : 2;
        each.largeHasMatching = each.largeHasCompletion = each.largeHasSameWord = each.largeHasLinks = isLeftOn;
        each.largeHasNoWrap = !isLeftOn;
    });
    write("a.html", text());
    const Document *document = files()->openPath(at("a.html"));
    QVERIFY(document != nullptr);
    ScintillaEditBase *area = document->textArea();
    QCOMPARE(document->limits().has_value(), isLarge);
    QCOMPARE(document->language(), QString("html"));
    area->send(SCI_COLOURISE, 0, 100);
    QCOMPARE(area->send(SCI_GETSTYLEAT, 1) != 0, !isLarge);
    QCOMPARE(folding::canFold(area), !isLarge);
    const QString hint = tabs()->tabBar()->tabToolTip(0);
    QCOMPARE(hint.contains("Large file"), isLarge);
    QVERIFY(hint.startsWith(shownPath(at("a.html"))));
    // The caret in the first tag; the word selected; completion typed.
    area->send(SCI_GOTOPOS, 1);
    constexpr int shown = 300;  // milliseconds, longer than anything waits before it shows
    QTest::qWait(shown);
    QCOMPARE(mark(27, 1) != 0, isThere);
    QCOMPARE(mark(TextLinks::lineIndicator, 16) != 0, isThere);
    area->send(SCI_SETSEL, 3, 7);
    QTest::qWait(shown);
    QCOMPARE(mark(SameWord::indicator, 9) != 0, isThere);
    area->send(SCI_SETSEL, 0, 0);
    area->setFocus();
    QTest::keyClicks(area, "wor");
    QTest::qWait(shown);
    QCOMPARE(m_window->autoCompletion()->list()->isVisible(), isThere);
}

void TestLargeFiles::theyStayAsTheyWereOpened()
{
    write("a.html", text());
    Document *document = files()->openPath(at("a.html"));
    document->setWrapsLines(true);
    use([](FileSettings &each) { each.largeFrom = 1; });
    QVERIFY(!document->limits().has_value());
    QVERIFY(files()->close(document));
    document = files()->openPath(at("a.html"));
    QVERIFY(document->limits().has_value());
    QVERIFY(document->wrapsLines() == false);
    // Another language chosen doesn't color it either.
    document->setLanguage("xml", true);
    QVERIFY(!folding::canFold(document->textArea()));
    document->setWrapsLines(true);  // who wants it can have it
    QVERIFY(document->wrapsLines() == true);
}

void TestLargeFiles::atTheNextStart()
{
    m_settings->setValue("files/large-from", 1);
    start();
    write("a.html", text());
    files()->openPath(at("a.html"));
    start();
    QCOMPARE(names(), QStringList({"a.html"}));
    QVERIFY(tabs()->current()->limits().has_value());
    QCOMPARE(tabs()->current()->bytes(), text());
    QVERIFY(!folding::canFold(tabs()->current()->textArea()));
}

void TestLargeFiles::twoGigabytes()
{
    write("huge.txt", "x");
    QVERIFY(QFile::resize(at("huge.txt"), large_files::huge));  // it takes no room on the disk
    if (!large_files::fitsInMemory(large_files::huge))
        QSKIP("This computer has not enough free memory.");
    QVERIFY(files()->openPath(at("huge.txt")) == nullptr);  // the answer is No
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY2(m_questions.front().text.contains("Opening a file of 2.0 GB can take long and needs as much memory. Open it?"), qPrintable(m_questions.front().text));
    QCOMPARE(names(), QStringList({"new 1"}));
}

void TestLargeFiles::tooLarge()
{
#ifdef Q_OS_WIN
    QSKIP("a file of Windows has no holes");
#endif
    write("too large.txt", "x");
    QVERIFY(QFile::resize(at("too large.txt"), large_files::huge * 1000));
    QVERIFY(files()->openPath(at("too large.txt")) == nullptr);
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY2(m_questions.front().text.contains("is too large for the memory of this computer."), qPrintable(m_questions.front().text));
    // With a session it comes back as a tab that can't be changed, and never as an empty text that can be saved.
    QVERIFY(QFile::resize(at("too large.txt"), 1));
    files()->openPath(at("too large.txt"));
    QVERIFY(QFile::resize(at("too large.txt"), large_files::huge * 1000));
    start();
    QCOMPARE(names(), QStringList({"too large.txt"}));
    QVERIFY(tabs()->current()->isUnreachable());
    QVERIFY(!tabs()->current()->mayChange());
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestLargeFiles test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_large_files.moc"
