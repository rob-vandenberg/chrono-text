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
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "main_window.h"
#include "printing/text_printer.h"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QPrinter>
#include <QPrinterInfo>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <ScintillaEditBase.h>
#include <windows.h>

#include <memory>

// --- Version ------------------------------------------------------------
// test_windows_printing.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release

using namespace chrono_text;

namespace {

const QString pdfPrinter = QStringLiteral("Microsoft Print to PDF");  // it comes with Windows

// The windows of Windows itself that this program has open.
QList<HWND> systemWindows()
{
    QList<HWND> found;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND window, LPARAM list) -> BOOL {
            wchar_t name[64];
            GetClassNameW(window, name, 64);
            if (IsWindowVisible(window) != 0 && QString::fromWCharArray(name) == QLatin1String("#32770"))
                reinterpret_cast<QList<HWND> *>(list)->append(window);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found;
}

} // namespace

// Nothing here reaches a printer: the pages go to a file of the test.
class TestWindowsPrinting : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void aTextIsPrinted();
    void everyFontIsPrinted_data();
    void everyFontIsPrinted();
    void cancelLeavesNothing();
    void thePrintWindowBlocksTheProgram();

private:
    TextPrinter::Result print(const QString &file, std::function<bool(int)> progress, const QByteArray &font = "Cascadia Mono") const;

    std::unique_ptr<QTemporaryDir> m_folder;
};

void TestWindowsPrinting::initTestCase()
{
    setUpApplication();
    if (!QPrinterInfo::availablePrinterNames().contains(pdfPrinter))
        QSKIP("this computer has no Microsoft Print to PDF");
}

void TestWindowsPrinting::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
}

void TestWindowsPrinting::cleanup()
{
    m_folder.reset();
}

TextPrinter::Result TestWindowsPrinting::print(const QString &file, std::function<bool(int)> progress, const QByteArray &font) const
{
    ScintillaEditBase area;
    const QByteArray text = QByteArray("a line of the text\n").repeated(600);
    area.send(SCI_STYLESETFONT, STYLE_DEFAULT, reinterpret_cast<Scintilla::sptr_t>(font.constData()));
    area.send(SCI_STYLECLEARALL);
    area.send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text.constData()));
    QPrinter printer(QPrinter::HighResolution);
    printer.setPrinterName(pdfPrinter);
    printer.setOutputFileName(file);
    printer.setOutputFormat(QPrinter::NativeFormat);  // Qt makes a PDF file itself otherwise
    TextPrinter::Job job;
    job.area = &area;
    job.ranges.emplace_back(0, text.size());
    return TextPrinter(std::move(job), std::move(progress)).print(printer);
}

void TestWindowsPrinting::aTextIsPrinted()
{
    const QString file = m_folder->filePath("one.pdf");
    QCOMPARE(print(file, [](int) { return true; }), TextPrinter::Result::Printed);
    // The system writes it after the program is done.
    QTRY_VERIFY(QFileInfo(file).size() > 1000);
}

void TestWindowsPrinting::everyFontIsPrinted_data()
{
    QTest::addColumn<QByteArray>("font");
    // The last ones are of pixels, which a printer can't draw itself.
    for (const char *font : {"Courier New", "Consolas", "Fixedsys", "Terminal", "Courier", "MS Sans Serif"})
        QTest::newRow(font) << QByteArray(font);
}

void TestWindowsPrinting::everyFontIsPrinted()
{
    QFETCH(QByteArray, font);
    if (QGuiApplication::platformName() != QLatin1String("windows") && !QFontDatabase::isSmoothlyScalable(QString::fromLatin1(font)))
        QSKIP("without a screen Qt has no fonts of pixels");
    const QString file = m_folder->filePath("one.pdf");
    QCOMPARE(print(file, [](int) { return true; }, font), TextPrinter::Result::Printed);
    QTRY_VERIFY(QFileInfo(file).size() > 1000);
}

void TestWindowsPrinting::cancelLeavesNothing()
{
    const QString file = m_folder->filePath("one.pdf");
    QCOMPARE(print(file, [pages = 0](int) mutable { return ++pages < 3; }), TextPrinter::Result::Cancelled);
    QTest::qWait(3000);  // as long as a whole text takes
    QCOMPARE(QFileInfo(file).size(), 0);
}

void TestWindowsPrinting::thePrintWindowBlocksTheProgram()
{
    if (QGuiApplication::platformName() != QLatin1String("windows"))
        QSKIP("the print window is a window of the system: only on a screen");
    QSettings settings(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    MainWindow window(&settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.textArea()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("text"));
    QStringList seen;
    int looks = 0;
    QTimer look;
    connect(&look, &QTimer::timeout, this, [&] {
        const QList<HWND> open = systemWindows();
        if (open.isEmpty() && ++looks < 50)
            return;
        look.stop();
        seen << QString("%1 open").arg(open.size());
        if (open.isEmpty())
            return;
        const auto own = reinterpret_cast<HWND>(window.winId());
        seen << (IsWindowEnabled(own) != 0 ? "not blocked" : "blocked");
        // Neither with the keyboard.
        QTest::keyClick(window.textArea(), Qt::Key_X);
        RECT place{};
        RECT ours{};
        GetWindowRect(open.first(), &place);
        GetWindowRect(own, &ours);
        qInfo("print window %ld,%ld %ldx%ld; ours %ld,%ld %ldx%ld", place.left, place.top, place.right - place.left, place.bottom - place.top, ours.left, ours.top,
              ours.right - ours.left, ours.bottom - ours.top);
        PostMessageW(open.first(), WM_COMMAND, IDCANCEL, 0);
    });
    look.start(100);
    window.actionFor(Command::Print)->trigger();
    QCOMPARE(seen, QStringList({"1 open", "blocked"}));
    QTRY_VERIFY(systemWindows().isEmpty());
    QVERIFY(IsWindowEnabled(reinterpret_cast<HWND>(window.winId())) != 0);
    QCOMPARE(window.textArea()->send(SCI_GETLENGTH), 4);
}

QTEST_MAIN(TestWindowsPrinting)
#include "test_windows_printing.moc"
