// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the shortcuts with Shift and a sign.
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
#include "import_export/shortcuts_file.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "search/incremental_bar.h"
#include "us_keyboard.h"

#include "chrono/dialog/c_dialog_box.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono/import_export/c_import_export.h"
#include "chrono/sections_window/c_key_pairs.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QAction>
#include <QLineEdit>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_shift_and_signs.cpp 2.0.200

// --- Version history ----------------------------------------------------
// v2.0.200: French digits; waits until the X server gives the keys to the window
// v2.0.199: Initial release

using namespace chrono_text;

namespace {

constexpr Qt::KeyboardModifiers both = Qt::ControlModifier | Qt::ShiftModifier;
const QString zoomIn = QStringLiteral("View/Zoom/Zoom In (Ctrl+Mouse Wheel Up)");
const QString zoomOut = QStringLiteral("View/Zoom/Zoom Out (Ctrl+Mouse Wheel Down)");
const QString saveCopy = QStringLiteral("File/Save a Copy As...");
const QString open = QStringLiteral("File/Open...");
const QString findNext = QStringLiteral("Search/Find Next");
const QString duplicate = QStringLiteral("Text area/SELECTIONDUPLICATE");
const QString deleteLine = QStringLiteral("Text area/LINEDELETE");
const QString nextParagraph = QStringLiteral("Text area/PARADOWNEXTEND");

QKeySequence key(const char *text)
{
    return QKeySequence(QString::fromUtf8(text), QKeySequence::PortableText);
}

// Ctrl, Shift and the key at this place, as a real press.
void pressWithShift(const QString &place)
{
    QProcess sent;
    sent.start("xdotool", {"keydown", "37", "keydown", "50", "key", place, "keyup", "50", "keyup", "37"});
    while (sent.state() != QProcess::NotRunning)
        QTest::qWait(20);
    QTest::qWait(150);
}

// The window that the X server gives the keys to. Qt can call a window active before that.
WId windowWithTheKeys()
{
    QProcess asked;
    asked.start("xdotool", {"getwindowfocus"});
    asked.waitForFinished();
    return asked.readAllStandardOutput().trimmed().toULongLong();
}

void clickOk(const QWidget &window)
{
    for (QPushButton *button : window.findChildren<QPushButton *>()) {
        if (button->text() == QLatin1String("OK"))
            return button->click();
    }
}

} // namespace

// A shortcut with Shift and a sign is kept as Ctrl+Shift+8, never as Ctrl+Shift+*, which Qt doesn't run.
class TestShiftAndSigns : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void theWindowForAKeyKeepsTheKeyWithoutShift();
    void keptKeysAreCorrected();
    void aCorrectedKeyGivesWayToOneThatWorked();
    void anImportIsCorrected();
    void theKeyboardCanComeAfterTheStart();
    void twoWaysToWriteAKeyAreInEachOthersWay();
    void theTextAreaRunsBothForms();
    void theSearchBarKnowsTheKeyOfFindNext();
    void aFrenchDigitRunsTheCommandWithoutShift();
    void keptDigitsStayOnAFrenchKeyboard();
    // On a closed screen only.
    void realKeysOnTheKeyboardInUse_data();
    void realKeysOnTheKeyboardInUse();
    void realFrenchDigits_data();
    void realFrenchDigits();

private:
    void startProgram();
    void keep(const QString &id, const QString &keys);
    QString keys(const QString &id) const { return KeyboardCommands::keysText(commands().keys(id)); }
    KeyboardCommands &commands() const { return m_window->keyboardCommands(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    QByteArray text() const { return m_window->documentTabs()->current()->bytes(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestShiftAndSigns::init()
{
    if (QGuiApplication::platformName() == QLatin1String("offscreen"))
        useUsKeyboard();
    else if (!QByteArray(QTest::currentTestFunction()).startsWith("real"))
        QSKIP("Runs without a screen.");
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestShiftAndSigns::cleanup()
{
    if (!m_window)
        return;
    // The text area's keys belong to the whole program: the next test starts with the default ones.
    CShortcutProgram::Keys defaults;
    for (const CShortcutProgram::Action &each : commands().actions())
        defaults.insert(each.id, commands().defaultKeys(each.id));
    commands().setKeys(defaults);
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestShiftAndSigns::startProgram()
{
    m_window.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    area()->setFocus();
}

void TestShiftAndSigns::keep(const QString &id, const QString &keys)
{
    m_settings->setValue("keyboard-shortcuts/" + QString::fromLatin1(QUrl::toPercentEncoding(id)), keys);
}

void TestShiftAndSigns::theWindowForAKeyKeepsTheKeyWithoutShift()
{
    CKeyboardShortcutsSection section(commands());
    QTimer::singleShot(0, this, [] {
        auto *window = qobject_cast<CDialogBox *>(CWindowBlocker::current());
        QVERIFY(window != nullptr);
        QTest::keyClick(window, Qt::Key_Asterisk, both);
        clickOk(*window);
    });
    section.addButton(saveCopy)->click();
    QCOMPARE(section.shownKeys(saveCopy), QStringList{"Ctrl+Shift+8"});
}

void TestShiftAndSigns::keptKeysAreCorrected()
{
    keep(saveCopy, "Ctrl+Shift+* F9 Ctrl+K,Ctrl+Shift+&");
    keep(deleteLine, "Ctrl+Shift+(");
    keep(open, "Ctrl+^ Ctrl+Alt+O");
    startProgram();
    QCOMPARE(keys(saveCopy), QString("Ctrl+Shift+8 F9 Ctrl+K,Ctrl+Shift+7"));
    QCOMPARE(keys(deleteLine), QString("Ctrl+Shift+9"));
    // This form worked, so it stays as it was written.
    QCOMPARE(keys(open), QString("Ctrl+^ Ctrl+Alt+O"));
}

void TestShiftAndSigns::aCorrectedKeyGivesWayToOneThatWorked()
{
    keep(saveCopy, "Ctrl+Shift+* Ctrl+Shift+& Ctrl+Shift+}");
    keep("Search/Find in Files...", "Ctrl+Shift+8");
    startProgram();
    // Ctrl+Shift+] is a default of the text area.
    QCOMPARE(keys(saveCopy), QString("Ctrl+Shift+7"));
    QCOMPARE(keys("Search/Find in Files..."), QString("Ctrl+Shift+8"));
    QCOMPARE(keys(nextParagraph), QString("Ctrl+Shift+]"));
}

void TestShiftAndSigns::anImportIsCorrected()
{
    commands().setKeys({{saveCopy, {key("Ctrl+Shift+*")}}});
    const QJsonObject old = shortcuts_file::parts(commands());
    commands().setKeys({{saveCopy, {}}});
    const CImportedSettings imported = shortcuts_file::values(shortcuts_file::read(old), commands());
    QCOMPARE(imported.skipped, 0);
    for (auto each = imported.values.cbegin(); each != imported.values.cend(); ++each)
        m_settings->setValue(each.key(), each.value());
    commands().load(*m_settings);
    QCOMPARE(keys(saveCopy), QString("Ctrl+Shift+8"));
    QVERIFY(!m_settings->value("keyboard-shortcuts/" + QString::fromLatin1(QUrl::toPercentEncoding(saveCopy))).toString().contains('*'));
}

// On Wayland a program hears of the keyboard when its first window gets it.
void TestShiftAndSigns::theKeyboardCanComeAfterTheStart()
{
    keep(saveCopy, "Ctrl+Shift+*");
    const CKeyboardLayout none;
    CKeyboardLayout::useForTests(&none);
    startProgram();
    QCOMPARE(keys(saveCopy), QString("Ctrl+Shift+*"));
    useUsKeyboard();
    QWidget other;
    other.show();
    other.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&other));
    QCOMPARE(keys(saveCopy), QString("Ctrl+Shift+8"));
}

void TestShiftAndSigns::twoWaysToWriteAKeyAreInEachOthersWay()
{
    commands().setKeys({{zoomIn, {key("Ctrl++")}}});
    QVERIFY(commands().isInTheWay(key("Ctrl++"), key("Ctrl+Shift+=")));
    QVERIFY(!commands().isInTheWay(key("Ctrl++"), key("Ctrl+=")));
    // What is reserved stays so in the other form: Shift and a sign types it.
    QVERIFY(commands().isReserved(saveCopy, key("Shift+8")));
}

void TestShiftAndSigns::theTextAreaRunsBothForms()
{
    for (const char *kept : {"Ctrl+Shift+8", "Ctrl+*", "Meta+Shift+8"}) {
        commands().setKeys({{deleteLine, {key(kept)}}});
        area()->sends(SCI_SETTEXT, 0, "one\ntwo");
        QTest::keyClick(area(), Qt::Key_Asterisk, QByteArray(kept).startsWith("Meta") ? Qt::MetaModifier | Qt::ShiftModifier : both);
        QCOMPARE(text(), QByteArray("two"));
    }
}

void TestShiftAndSigns::theSearchBarKnowsTheKeyOfFindNext()
{
    commands().setKeys({{findNext, {key("Ctrl+Shift+8")}}});
    area()->sends(SCI_SETTEXT, 0, "one one");
    m_window->actionFor(Command::IncrementalSearch)->trigger();
    auto *bar = m_window->findChild<IncrementalBar *>();
    auto *field = bar->findChild<QLineEdit *>();
    QVERIFY(field->hasFocus());
    const QSignalSpy asked(bar, &IncrementalBar::searchAsked);
    QTest::keyClick(field, Qt::Key_Asterisk, both);
    QCOMPARE(asked.count(), 1);
}

// On a French keyboard a digit needs Shift: the press is Ctrl+1 for Qt, and so it is everywhere.
void TestShiftAndSigns::aFrenchDigitRunsTheCommandWithoutShift()
{
    useFrenchKeyboard();
    // In the text area.
    commands().setKeys({{duplicate, {key("Ctrl+Shift+6")}}, {deleteLine, {key("Ctrl+6")}}});
    area()->sends(SCI_SETTEXT, 0, "one\ntwo");
    QTest::keyClick(area(), Qt::Key_6, both);
    QCOMPARE(text(), QByteArray("two"));
    // As the second key of a pair.
    commands().setKeys({{duplicate, {key("Ctrl+K, Ctrl+Shift+6")}}, {deleteLine, {key("Ctrl+K, Ctrl+6")}}});
    area()->sends(SCI_SETTEXT, 0, "one\ntwo");
    QTest::keyClick(area(), Qt::Key_K, Qt::ControlModifier);
    QTest::keyClick(area(), Qt::Key_6, both);
    QCOMPARE(text(), QByteArray("two"));
}

void TestShiftAndSigns::keptDigitsStayOnAFrenchKeyboard()
{
    useFrenchKeyboard();
    // Ctrl+Shift+6 can't be pressed there, and its key is free.
    keep(saveCopy, "Ctrl+1 Ctrl+Shift+1 Ctrl+Shift+6");
    keep(open, "Ctrl+Shift+2");
    keep(deleteLine, "Ctrl+2");
    startProgram();
    QCOMPARE(keys(saveCopy), QString("Ctrl+1 Ctrl+Shift+1 Ctrl+Shift+-"));
    QCOMPARE(keys(open), QString("Ctrl+Shift+2"));
    QCOMPARE(keys(deleteLine), QString("Ctrl+2"));
}

void TestShiftAndSigns::realKeysOnTheKeyboardInUse_data()
{
    // The places of the keys on the keyboard, and their names on it.
    QTest::addColumn<QString>("layout");
    QTest::addColumn<QStringList>("places");
    QTest::addColumn<QString>("expected");
    QTest::newRow("US 8") << "us" << QStringList{"17"} << "Ctrl+Shift+8";
    QTest::newRow("US =") << "us" << QStringList{"21"} << "Ctrl+Shift+=";
    QTest::newRow("US 8 and 7") << "us" << QStringList{"17", "16"} << "Ctrl+Shift+8,Ctrl+Shift+7";
    QTest::newRow("German 8") << "de" << QStringList{"17"} << "Ctrl+Shift+8";
    QTest::newRow("German +") << "de" << QStringList{"35"} << "Ctrl+Shift++";
    QTest::newRow("German sharp s") << "de" << QStringList{"20"} << QString::fromUtf8("Ctrl+Shift+\xc3\x9f");
    QTest::newRow("German 8 and +") << "de" << QStringList{"17", "35"} << "Ctrl+Shift+8,Ctrl+Shift++";
}

void TestShiftAndSigns::realKeysOnTheKeyboardInUse()
{
    // under_kwin.sh sets KIND: real keys never go to a desktop that someone uses.
    if (QGuiApplication::platformName() != QLatin1String("xcb") || qEnvironmentVariable("KIND") != QLatin1String("x11"))
        QSKIP("Runs on a closed screen only.");
    if (QStandardPaths::findExecutable("xdotool").isEmpty() || QStandardPaths::findExecutable("setxkbmap").isEmpty())
        QSKIP("xdotool or setxkbmap isn't here.");
    QFETCH(QString, layout);
    QFETCH(QStringList, places);
    QFETCH(QString, expected);
    QCOMPARE(QProcess::execute("setxkbmap", {"-layout", layout}), 0);
    // The key that gives "(" tells which keyboard is really in use.
    QTRY_COMPARE(CKeyboardLayout::inUse().withShift.value(Qt::Key_ParenLeft), layout == QLatin1String("de") ? Qt::Key_8 : Qt::Key_9);
    CKeyboardShortcutsSection section(commands());
    QTimer::singleShot(0, this, [&] {
        auto *window = qobject_cast<CDialogBox *>(CWindowBlocker::current());
        QVERIFY(window != nullptr);
        QTRY_COMPARE(windowWithTheKeys(), window->winId());
        for (const QString &place : places)
            pressWithShift(place);
        clickOk(*window);
    });
    section.addButton(zoomIn)->click();
    QCOMPARE(keys(zoomIn).section(' ', -1), expected);
    m_window->activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), m_window.get());
    area()->setFocus();
    QTRY_COMPARE(windowWithTheKeys(), m_window->winId());
    const QSignalSpy ran(m_window->actionFor(Command::ZoomIn), &QAction::triggered);
    for (const QString &place : places)
        pressWithShift(place);
    QTRY_COMPARE(ran.count(), 1);
}

void TestShiftAndSigns::realFrenchDigits_data()
{
    QTest::addColumn<QString>("without");
    QTest::addColumn<QString>("with");
    QTest::newRow("alone") << "Ctrl+6" << "Ctrl+Shift+6";
    QTest::newRow("in a pair") << "Ctrl+Shift+F9, Ctrl+6" << "Ctrl+Shift+F9, Ctrl+Shift+6";
}

void TestShiftAndSigns::realFrenchDigits()
{
    if (QGuiApplication::platformName() != QLatin1String("xcb") || qEnvironmentVariable("KIND") != QLatin1String("x11"))
        QSKIP("Runs on a closed screen only.");
    if (QStandardPaths::findExecutable("xdotool").isEmpty() || QStandardPaths::findExecutable("setxkbmap").isEmpty())
        QSKIP("xdotool or setxkbmap isn't here.");
    QFETCH(QString, without);
    QFETCH(QString, with);
    QCOMPARE(QProcess::execute("setxkbmap", {"-layout", "fr"}), 0);
    QTRY_COMPARE(CKeyboardLayout::inUse().withShift.value(Qt::Key_6), int(Qt::Key_Minus));
    const bool isPair = with.contains(',');
    const auto pressIt = [isPair] {
        if (isPair)
            pressWithShift("75");
        pressWithShift("15");
    };
    QTRY_COMPARE(windowWithTheKeys(), m_window->winId());
    // Two commands of the menus.
    commands().setKeys({{zoomIn, {key(qPrintable(without))}}, {zoomOut, {key(qPrintable(with))}}});
    const QSignalSpy ranWithout(m_window->actionFor(Command::ZoomIn), &QAction::triggered);
    const QSignalSpy ranWith(m_window->actionFor(Command::ZoomOut), &QAction::triggered);
    pressIt();
    QTRY_COMPARE(ranWithout.count(), 1);
    QCOMPARE(ranWith.count(), 0);
    // Two commands of the text area.
    commands().setKeys({{zoomIn, {}}, {zoomOut, {}}, {deleteLine, {key(qPrintable(without))}}, {duplicate, {key(qPrintable(with))}}});
    area()->sends(SCI_SETTEXT, 0, "one\ntwo");
    pressIt();
    QTRY_COMPARE(text(), QByteArray("two"));
    // One of the text area, and one of the menus with Shift.
    commands().setKeys({{duplicate, {}}, {zoomOut, {key(qPrintable(with))}}});
    area()->sends(SCI_SETTEXT, 0, "one\ntwo");
    pressIt();
    QTRY_COMPARE(text(), QByteArray("two"));
    QCOMPARE(ranWith.count(), 0);
    // The other way round.
    commands().setKeys({{deleteLine, {key(qPrintable(with))}}, {zoomOut, {}}, {zoomIn, {key(qPrintable(without))}}});
    area()->sends(SCI_SETTEXT, 0, "one\ntwo");
    pressIt();
    QTRY_COMPARE(ranWithout.count(), 2);
    QCOMPARE(text(), QByteArray("one\ntwo"));
}

QTEST_MAIN(TestShiftAndSigns)
#include "test_shift_and_signs.moc"
