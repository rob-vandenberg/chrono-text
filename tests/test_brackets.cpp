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
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/text_styler.h"
#include "highlights/partner_search.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings/settings_folder.h"
#include "chrono/look/theme.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_brackets.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.95: Initial release

using namespace chrono_text;

// The bracket at the caret and its partner, as they are painted.
class TestBrackets : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void whatLightsUp_data();
    void whatLightsUp();
    void itFollowsTheCaret();
    void theGuideBetweenThem();
    void theMainCaretCounts();
    void aCloneHasItsOwn();
    void theColorsOfTheTheme();
    void aPairHasTheFrameOfTheTheme();
    void largeFiles();
    void farAway();
    void oneLongLine();

private:
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    void start();
    void end();

    std::vector<Question> m_questions;
    Answer m_answer = Answer::Cancel;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;

    void open(const QString &name, const QByteArray &text);
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    void go(Scintilla::sptr_t place) const { area()->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(place)); }
    static void paintIn(ScintillaEditBase *area);
    static QString lit(ScintillaEditBase *area);
    QString lit() const { return lit(area()); }
};

// The whole home folder is made up: the real settings and file types are never read or written.
void TestBrackets::init()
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

void TestBrackets::cleanup()
{
    end();
    m_folder.reset();
    setProgramScale(100);
}

void TestBrackets::end()
{
    if (m_window)
        m_window->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestBrackets::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestBrackets::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

void TestBrackets::start()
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
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestBrackets::open(const QString &name, const QByteArray &text)
{
    write(name, text);
    QVERIFY(m_window->fileCommands()->openPath(at(name)) != nullptr);
    m_window->activateWindow();
    area()->setFocus();
    paintIn(area());
}

// Colors that nothing else has.
void TestBrackets::paintIn(ScintillaEditBase *area)
{
    area->send(SCI_STYLESETBACK, STYLE_BRACELIGHT, 0xFF00FF);
    area->send(SCI_STYLESETBACK, STYLE_BRACEBAD, 0xFFFF00);
}

// The places in view that light up: "3 8", or "bad 3".
QString TestBrackets::lit(ScintillaEditBase *area)
{
    QCoreApplication::processEvents();
    const QImage picture = area->viewport()->grab().toImage();
    QStringList places;
    const auto height = static_cast<int>(area->send(SCI_TEXTHEIGHT, 0));
    const Scintilla::sptr_t last = std::min<Scintilla::sptr_t>(area->send(SCI_GETLENGTH), 400);
    for (Scintilla::sptr_t place = 0; place < last; ++place) {
        const QPoint corner(static_cast<int>(area->send(SCI_POINTXFROMPOSITION, 0, place)), static_cast<int>(area->send(SCI_POINTYFROMPOSITION, 0, place)));
        // The left side of its box is the background at most heights.
        int light = 0;
        int bad = 0;
        for (int y = corner.y(); y < corner.y() + height; ++y) {
            if (!picture.rect().contains(corner.x() + 1, y))
                continue;
            const QRgb color = picture.pixel(corner.x() + 1, y) & 0xFFFFFF;
            light += color == 0xFF00FF ? 1 : 0;
            bad += color == 0x00FFFF ? 1 : 0;
        }
        if (light > height / 2)
            places << QString::number(place);
        else if (bad > height / 2)
            places << "bad " + QString::number(place);
    }
    return places.join(' ');
}

void TestBrackets::whatLightsUp_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("text");  // with | at the caret
    QTest::addColumn<QString>("expected");
    QTest::newRow("behind the first") << "a.txt" << QByteArray("a(|b)c") << "1 3";
    QTest::newRow("before the first") << "a.txt" << QByteArray("a|(b)c") << "1 3";
    QTest::newRow("behind the last") << "a.txt" << QByteArray("a[b]|c") << "1 3";
    QTest::newRow("before the last") << "a.txt" << QByteArray("a{b|}c") << "1 3";
    QTest::newRow("the sign before the caret counts first") << "a.txt" << QByteArray("(a)|(b)") << "0 2";
    QTest::newRow("also when it has no partner") << "a.txt" << QByteArray(")|(b)") << "bad 0";
    QTest::newRow("nested") << "a.txt" << QByteArray("(|(a)(b))") << "0 7";
    QTest::newRow("another kind doesn't count") << "a.txt" << QByteArray("(|[)]") << "0 2";
    QTest::newRow("no partner forward") << "a.txt" << QByteArray("a(|b") << "bad 1";
    QTest::newRow("no partner back") << "a.txt" << QByteArray("a b)|") << "bad 3";
    QTest::newRow("no bracket") << "a.txt" << QByteArray("(a b|c)") << "";
    QTest::newRow("< is none") << "a.txt" << QByteArray("<|b>") << "";
    QTest::newRow("at the start") << "a.txt" << QByteArray("|()") << "0 1";
    QTest::newRow("at the end") << "a.txt" << QByteArray("()|") << "0 1";
    QTest::newRow("empty") << "a.txt" << QByteArray("|") << "";
    QTest::newRow("not the one in a comment") << "a.cpp" << QByteArray("f(|/*)*/1);") << "1 8";
    QTest::newRow("from a comment") << "a.cpp" << QByteArray("f(/*)|*/1);") << "bad 4";
    QTest::newRow("in one comment") << "a.cpp" << QByteArray("/*(|a)*/ (") << "2 4";
    QTest::newRow("over lines") << "a.cpp" << QByteArray("void f()\n{|\n    g();\n}\n") << "9 20";
}

void TestBrackets::whatLightsUp()
{
    QFETCH(const QString, name);
    QFETCH(QByteArray, text);
    QFETCH(const QString, expected);
    const qsizetype caret = text.indexOf('|');
    open(name, text.remove(caret, 1));
    go(caret);
    QTRY_COMPARE(lit(), expected);
    QVERIFY(!m_window->documentTabs()->current()->isUnsaved());
    QVERIFY(area()->send(SCI_CANUNDO) == 0);
}

void TestBrackets::itFollowsTheCaret()
{
    open("a.txt", "(ab) x");
    QTRY_COMPARE(lit(), QString("0 3"));
    QTest::keyClick(area(), Qt::Key_Right);
    QTRY_COMPARE(lit(), QString("0 3"));
    QTest::keyClick(area(), Qt::Key_Right);
    QTRY_COMPARE(lit(), QString());
    QTest::keyClick(area(), Qt::Key_End);
    QTRY_COMPARE(lit(), QString());
    // A selection: its caret counts.
    area()->send(SCI_SETSEL, 5, 4);
    QTRY_COMPARE(lit(), QString("0 3"));
    // Typing, taking away and Undo.
    go(4);
    QTRY_COMPARE(lit(), QString("0 3"));
    QTest::keyClick(area(), Qt::Key_Backspace);
    QTRY_COMPARE(lit(), QString());
    go(0);
    QTRY_COMPARE(lit(), QString("bad 0"));
    area()->send(SCI_UNDO);
    go(0);
    QTRY_COMPARE(lit(), QString("0 3"));
    // A change far from the caret.
    area()->send(SCI_INSERTTEXT, 2, reinterpret_cast<Scintilla::sptr_t>("(("));
    QTRY_COMPARE(lit(), QString("bad 0"));
    // The mouse.
    area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("abcd []"));
    const QPoint point(static_cast<int>(area()->send(SCI_POINTXFROMPOSITION, 0, 7)) + 1, static_cast<int>(area()->send(SCI_POINTYFROMPOSITION, 0, 7)) + 4);
    QTest::mouseClick(area()->viewport(), Qt::LeftButton, Qt::NoModifier, point);
    QTRY_COMPARE(lit(), QString("5 6"));
}

void TestBrackets::theGuideBetweenThem()
{
    open("a.cpp", "void f()\n{\n    if (a) {\n        b();\n\n    }\n}\n");
    const auto guide = [this] { QCoreApplication::processEvents(); return static_cast<int>(area()->send(SCI_GETHIGHLIGHTGUIDE)); };
    const Scintilla::sptr_t opener = m_window->documentTabs()->current()->bytes().indexOf("{\n        b");
    area()->send(SCI_SETINDENTATIONGUIDES, SC_IV_LOOKBOTH);
    go(opener);
    QTRY_COMPARE(guide(), 4);
    // Not shown: none lights up.
    area()->send(SCI_SETINDENTATIONGUIDES, SC_IV_NONE);
    area()->viewport()->update();
    go(opener + 1);
    go(opener);
    QTRY_COMPARE(guide(), 0);
    area()->send(SCI_SETINDENTATIONGUIDES, SC_IV_LOOKBOTH);
    go(0);
    go(opener);
    QTRY_COMPARE(guide(), 4);
    go(0);
    QTRY_COMPARE(guide(), 0);
    // Without a partner there is no guide.
    area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("    {\n        a\n"));
    go(4);
    QTRY_COMPARE(lit(), QString("bad 4"));
    QCOMPARE(guide(), 0);
}

void TestBrackets::theMainCaretCounts()
{
    open("a.txt", "(a)\n[b]\n");
    area()->send(SCI_SETSELECTION, 0, 0);
    area()->send(SCI_ADDSELECTION, 4, 4);
    QTRY_COMPARE(lit(), QString("4 6"));
    area()->send(SCI_ROTATESELECTION);
    QTRY_COMPARE(lit(), QString("0 2"));
}

void TestBrackets::aCloneHasItsOwn()
{
    open("a.txt", "(a)\n[b]\n");
    ScintillaEditBase *first = area();
    m_window->documentTabs()->cloneToOther();
    ScintillaEditBase *second = area();
    QVERIFY(first != second);
    paintIn(second);
    first->send(SCI_GOTOPOS, 0);
    second->send(SCI_GOTOPOS, 4);
    QTRY_COMPARE(lit(first), QString("0 2"));
    QTRY_COMPARE(lit(second), QString("4 6"));
    // A change in one counts in the other.
    second->send(SCI_DELETERANGE, 2, 1);
    QTRY_COMPARE(lit(first), QString("bad 0"));
}

void TestBrackets::theColorsOfTheTheme()
{
    open("a.txt", "(a)");
    QTRY_COMPARE(lit(), QString("0 2"));
    TextStyler *styler = m_window->textStyler();
    const Scintilla::sptr_t before = area()->send(SCI_STYLEGETFORE, STYLE_BRACELIGHT);
    styler->showDark(true);
    QCoreApplication::processEvents();
    const ThemeStyle *light = styler->theme().global("Brace highlight style");
    QVERIFY(light != nullptr && light->foreground.has_value());
    const QColor wanted = *light->foreground;
    QVERIFY(area()->send(SCI_STYLEGETFORE, STYLE_BRACELIGHT) != before);
    QCOMPARE(area()->send(SCI_STYLEGETFORE, STYLE_BRACELIGHT), Scintilla::sptr_t(wanted.red() | (wanted.green() << 8) | (wanted.blue() << 16)));
    paintIn(area());
    QTRY_COMPARE(lit(), QString("0 2"));
}

void TestBrackets::aPairHasTheFrameOfTheTheme()
{
    constexpr int frames[] = {4, 5};
    const auto framed = [this, &frames](Scintilla::sptr_t place) {
        return std::any_of(std::begin(frames), std::end(frames), [&](int each) {
            return area()->send(SCI_INDICATORVALUEAT, static_cast<Scintilla::uptr_t>(each), place) != 0 && area()->send(SCI_INDICGETSTYLE, static_cast<Scintilla::uptr_t>(each)) == INDIC_FULLBOX;
        });
    };
    open("a.txt", "()x");
    go(0);
    paintIn(area());
    QVERIFY(!framed(0) && !framed(1));
    m_window->textStyler()->showMode(TextMode::HighContrastDark);
    paintIn(area());
    QTRY_VERIFY(framed(0) && framed(1) && !framed(2));
    go(3);
    paintIn(area());
    QTRY_VERIFY(!framed(0) && !framed(1));
}

void TestBrackets::largeFiles()
{
    const QByteArray text = "(a)\n" + (QByteArray(99, 'x') + '\n').repeated(11'000);
    m_settings->setValue("files/large-from", 1);
    start();
    open("a.txt", text);
    QVERIFY(m_window->documentTabs()->current()->limits().has_value());
    go(0);
    QTest::qWait(100);
    QCOMPARE(lit(), QString());
    m_settings->setValue("files/large-matching", true);
    start();
    open("b.txt", text);
    QVERIFY(m_window->documentTabs()->current()->limits().has_value());
    go(0);
    QTRY_COMPARE(lit(), QString("0 2"));
}

// The partner is found beside the typing.
void TestBrackets::farAway()
{
    open("a.txt", "(a" + (QByteArray(79, 'x') + '\n').repeated(500'000) + ')');
    const Scintilla::sptr_t last = area()->send(SCI_GETLENGTH) - 1;
    go(1);
    QTRY_COMPARE(lit(), QString("0"));
    QElapsedTimer timer;
    timer.start();
    QTest::keyClicks(area(), "bcdefghijk");
    QTest::keyClick(area(), Qt::Key_Home);
    QVERIFY2(timer.elapsed() < 2000, qPrintable(QString::number(timer.elapsed())));
    QTRY_COMPARE(lit(), QString("0"));
    QCOMPARE(area()->send(SCI_GETLENGTH) - 1, last + 10);
    PartnerSearch search(area(), 0);
    while (!search.goOn(QDeadlineTimer(1))) { }
    QCOMPARE(search.partner(), std::optional<text_search::Position>(last + 10));
    PartnerSearch back(area(), last + 10);
    while (!back.goOn(QDeadlineTimer(1))) { }
    QCOMPARE(back.partner(), std::optional<text_search::Position>(0));
}

void TestBrackets::oneLongLine()
{
    open("a.json", '[' + QByteArray("{\"a\": [1, 2, \"])\"]},").repeated(50'000) + "0]");
    const Scintilla::sptr_t last = area()->send(SCI_GETLENGTH) - 1;
    PartnerSearch search(area(), 0);
    while (!search.goOn(QDeadlineTimer(10))) { }
    QCOMPARE(search.partner(), std::optional<text_search::Position>(last));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestBrackets test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_brackets.moc"
