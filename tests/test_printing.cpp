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
#include "documents/text_styler.h"
#include "main_window.h"
#include "printing/print_commands.h"
#include "printing/print_line.h"
#include "printing/print_styles.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "settings_pages/printing_page.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QImage>
#include <QLineEdit>
#include <QPrinter>
#include <QProcess>
#include <QProgressDialog>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

#include <sys/stat.h>

// --- Version ------------------------------------------------------------
// test_printing.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths as Windows writes them
// v1.2.172: Also runs on Windows
// v1.2.167: The long date of Regional Formats
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.91: Initial release

using namespace chrono_text;

// Print... and Print Now. Every page goes to a PDF file: the print server of these tests is one that isn't there.
class TestPrinting : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theTextOnPages();
    void headerAndFooter();
    void roomInTheHeader();
    void selectionOnly();
    void someOfThePages();
    void aFormFeed();
    void oneLongLine();
    void colorsOnPaper();
    void aDarkTheme();
    void printNow();
    void nothingToPrint();
    void cancelled();
    void aFileThatCanNotBeWritten();
    void theRightsOfTheFile();
    void marginsWithoutRoom();
    void theSettings();

private:
    void write(const QByteArray &text) const;
    void print(const std::function<void(QPrinter &)> &change = {});
    QStringList pages() const;
    QImage page(int number) const;
    PrintSettings plain() const;
    void start();

    QString m_pdf;
    std::vector<Question> m_questions;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestPrinting::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(qEnvironmentVariableIsSet("CUPS_SERVER"));
    if (QStandardPaths::findExecutable("pdftotext").isEmpty() || QStandardPaths::findExecutable("pdftoppm").isEmpty())
        QSKIP("the tools that read a PDF file are not on this computer");
}

void TestPrinting::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_pdf = m_folder->filePath("out.pdf");
    start();
}

void TestPrinting::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestPrinting::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_questions.clear();
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.front();
    });
    // Never the printer of this computer.
    m_window->printCommands()->setPrinters({.ask = [](QWidget *, QPrinter &, bool) { return false; }, .usual = [] { return std::unique_ptr<QPrinter>(); }});
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestPrinting::write(const QByteArray &text) const
{
    Document *document = m_window->documentTabs()->current();
    document->textArea()->send(SCI_CLEARALL);
    document->textArea()->send(SCI_ADDTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.constData()));
    document->textArea()->send(SCI_SETSEL, 0, 0);
}

PrintSettings TestPrinting::plain() const
{
    PrintSettings settings;
    settings.hasLineNumbers = false;
    return settings;
}

void TestPrinting::print(const std::function<void(QPrinter &)> &change)
{
    m_window->printCommands()->setPrinters({.ask = [this, &change](QWidget *, QPrinter &printer, bool) {
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(m_pdf);
        printer.setPageSize(QPageSize(QPageSize::A4));
        if (change)
            change(printer);
        return true;
    }, .usual = [] { return std::unique_ptr<QPrinter>(); }});
    m_window->actionFor(Command::Print)->trigger();
}

QStringList TestPrinting::pages() const
{
    QProcess reader;
    reader.start("pdftotext", {"-layout", m_pdf, "-"});
    reader.waitForFinished();
    QStringList pages = QString::fromUtf8(reader.readAllStandardOutput()).split(QChar('\f'));
    if (!pages.isEmpty())
        pages.removeLast();
    return pages;
}

QImage TestPrinting::page(int number) const
{
    const QString name = m_folder->filePath("page");
    QProcess::execute("pdftoppm", {"-r", "50", "-png", "-singlefile", "-f", QString::number(number), "-l", QString::number(number), m_pdf, name});
    return QImage(name + ".png");
}

void TestPrinting::theTextOnPages()
{
    QByteArray text;
    for (int line = 1; line <= 200; ++line)
        text += "line " + QByteArray::number(line) + " \xC3\xA9\tend\n";
    write(text);
    print();
    QVERIFY(m_questions.empty());
    const QStringList all = pages();
    QVERIFY2(all.size() >= 3 && all.size() <= 6, qPrintable(QString::number(all.size())));
    // Every line once, in order, with its number before it.
    int line = 0;
    for (const QString &each : all.join(QString()).split('\n', Qt::SkipEmptyParts)) {
        ++line;
        const QStringList words = each.simplified().split(' ');
        QCOMPARE(words, QStringList({QString::number(line), "line", QString::number(line), QString::fromUtf8("\xC3\xA9"), "end"}));
    }
    QCOMPARE(line, 200);
    m_window->printCommands()->setSettings(plain());
    print();
    QVERIFY(pages().front().trimmed().startsWith("line 1"));
}

void TestPrinting::headerAndFooter()
{
    QFile file(m_folder->filePath("notes.txt"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QByteArray("text\n").repeated(150));
    file.close();
    m_window->fileCommands()->openPath(file.fileName());
    PrintSettings settings = plain();
    settings.header.texts = {"$(FILE_NAME)", "", "page $(CURRENT_PRINTING_PAGE)"};
    settings.footer.texts = {"", "$(SHORT_DATE) $(WHAT)", ""};
    m_window->printCommands()->setSettings(settings);
    print();
    const QStringList all = pages();
    QVERIFY(all.size() >= 2);
    const QString date = CRegionalFormats().date(QDate::currentDate());
    for (int page = 0; page < all.size(); ++page) {
        const QStringList lines = all[page].trimmed().split('\n', Qt::SkipEmptyParts);
        QCOMPARE(lines.first().simplified(), QString("notes.txt page %1").arg(page + 1));
        QCOMPARE(lines.last().simplified(), date + " $(WHAT)");
    }
    PrintVariables variables{QDir::rootPath() + "a/$(TIME).txt", QDateTime(QDate(2026, 12, 16), QTime(9, 5)), CRegionalFormats()};
    QCOMPARE(variables.replacedIn("$(FULL_CURRENT_PATH)|$(CURRENT_DIRECTORY)|$(FILE_NAME)", 1), shownPath(QDir::rootPath() + "a/$(TIME).txt|" + QDir::rootPath() + "a") + "|$(TIME).txt");
    variables.path = "10/12 meeting";  // a new tab
    QCOMPARE(variables.replacedIn("$(FULL_CURRENT_PATH)|$(CURRENT_DIRECTORY)|$(FILE_NAME)", 1), QString("10/12 meeting||10/12 meeting"));
    variables.regionalFormats.setFollowsSystem(CRegionalFormats::Group::Date, false);
    CRegionalFormats::Values own = variables.regionalFormats.values();
    own.longDateFormat = "yyyy, d.m";
    variables.regionalFormats.setValues(own);
    QCOMPARE(variables.replacedIn("$(LONG_DATE)", 1), QString("2026, 16.12"));
}

void TestPrinting::roomInTheHeader()
{
    using Widths = std::array<qreal, 3>;
    // The path has the room that the page number leaves.
    QCOMPARE(print_line::roomsOf({80, 0, 10}, 100, 2)[0], 88.0);
    const Widths both = print_line::roomsOf({80, 0, 70}, 100, 2);
    QVERIFY(both[0] == 49 && both[2] == 49);
    QVERIFY(print_line::roomsOf({200, 0, 0}, 100, 2)[0] == 100);
    const Widths three = print_line::roomsOf({30, 20, 10}, 100, 2);
    QVERIFY(three[0] >= 30 && three[1] >= 20 && three[2] >= 10);
    const Widths wide = print_line::roomsOf({90, 90, 90}, 100, 2);
    QVERIFY(wide[0] + wide[1] + wide[2] + 4 <= 100.001 && wide[0] > 30 && wide[1] >= 32);
    const Widths middle = print_line::roomsOf({10, 90, 10}, 100, 2);
    QCOMPARE(middle[1], 76.0);

    QDir().mkpath(m_folder->filePath("a folder with a long name/and another one in it"));
    const QString path = m_folder->filePath("a folder with a long name/and another one in it/notes.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("text");
    file.close();
    m_window->fileCommands()->openPath(path);
    PrintSettings settings = plain();
    settings.header.texts = {"$(FULL_CURRENT_PATH)", "", "$(CURRENT_PRINTING_PAGE)"};
    m_window->printCommands()->setSettings(settings);
    print();
    QVERIFY2(pages().front().contains(path), qPrintable(pages().front()));
}

void TestPrinting::selectionOnly()
{
    write("one\ntwo\nthree\nfour\n");
    ScintillaEditBase *area = m_window->textArea();
    area->send(SCI_SETSEL, 4, 11);  // "two" and "thr"
    print([](QPrinter &printer) { printer.setPrintRange(QPrinter::Selection); });
    QCOMPARE(pages().size(), 1);
    QCOMPARE(pages().front().simplified(), QString("2 two 3 thr"));
    print();
    QVERIFY(pages().front().contains("four"));
}

void TestPrinting::someOfThePages()
{
    QByteArray text;
    for (int line = 1; line <= 400; ++line)
        text += "line " + QByteArray::number(line) + '\n';
    write(text);
    print();
    const QStringList all = pages();
    QVERIFY(all.size() > 4);
    print([](QPrinter &printer) {
        printer.setPrintRange(QPrinter::PageRange);
        printer.setPageRanges(QPageRanges::fromString("2,4"));
    });
    QCOMPARE(pages(), QStringList({all[1], all[3]}));
    QVERIFY(m_questions.empty());
    print([](QPrinter &printer) {
        printer.setPrintRange(QPrinter::PageRange);
        printer.setPageRanges(QPageRanges::fromString("90"));
    });
    QCOMPARE(m_questions.size(), std::size_t(1));
    QCOMPARE(pages().size(), 2);  // the file of before
}

void TestPrinting::aFormFeed()
{
    write("one\n\f\ntwo\nthr\fee\n");
    PrintSettings settings = plain();
    m_window->printCommands()->setSettings(settings);
    print();
    QCOMPARE(pages().size(), 1);
    settings.formFeedStartsPage = true;
    m_window->printCommands()->setSettings(settings);
    print();
    const QStringList all = pages();
    QCOMPARE(all.size(), 3);
    QCOMPARE(all[0].simplified(), QString("one"));
    QCOMPARE(all[1].simplified(), QString("two thr"));
    QCOMPARE(all[2].simplified(), QString("ee"));
}

void TestPrinting::oneLongLine()
{
    QByteArray text;
    for (int number = 0; text.size() < 60000; ++number)
        text += QByteArray::number(number) + ' ';
    write(text);
    m_window->printCommands()->setSettings(plain());
    print();
    QCOMPARE(pages().join(' ').simplified(), QString::fromUtf8(text).simplified());
}

void TestPrinting::colorsOnPaper()
{
    QCOMPARE(readableOnWhite(Qt::black), QColor(Qt::black));
    write("int main() { return 0; } // comment\n");
    m_window->documentTabs()->current()->setLanguage("cpp");
    const auto isGray = [](const QImage &image) {
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (QColor(image.pixel(x, y)).hslSaturation() > 60 && QColor(image.pixel(x, y)).lightness() < 230)
                    return false;
            }
        }
        return true;
    };
    print();
    const QImage colored = page(1);
    QVERIFY(!colored.isNull());
    QVERIFY(!isGray(colored));
    PrintSettings settings = plain();
    settings.colors = PrintSettings::Colors::BlackOnWhite;
    m_window->printCommands()->setSettings(settings);
    print();
    QVERIFY(isGray(page(1)));
}

void TestPrinting::aDarkTheme()
{
    m_appearance->setTheme(Theme::Dark);
    m_window->textStyler()->showDark(true);
    write(QByteArray("plain text\n").repeated(40));
    const auto middle = [](const QImage &image) { return QColor(image.pixel(image.width() - 60, image.height() / 4)); };
    const auto darkest = [](const QImage &image) {
        int least = 255;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                least = std::min(least, QColor(image.pixel(x, y)).lightness());
        return least;
    };
    print();
    QCOMPARE(middle(page(1)), QColor(Qt::white));
    QVERIFY(darkest(page(1)) < 140);
    PrintSettings settings = plain();
    settings.colors = PrintSettings::Colors::AsOnScreen;
    m_window->printCommands()->setSettings(settings);
    print();
    QVERIFY(middle(page(1)).lightness() < 100);
    settings.colors = PrintSettings::Colors::Inverted;
    m_window->printCommands()->setSettings(settings);
    print();
    QVERIFY(middle(page(1)).lightness() > 155);
}

void TestPrinting::printNow()
{
    write("one\ntwo\n");
    m_window->printCommands()->setSettings(plain());
    m_window->actionFor(Command::PrintNow)->trigger();
    QCOMPARE(m_questions.size(), std::size_t(1));  // no printer
    m_window->printCommands()->setPrinters({.ask = {}, .usual = [this] {
        auto printer = std::make_unique<QPrinter>(QPrinter::HighResolution);
        printer->setOutputFormat(QPrinter::PdfFormat);
        printer->setOutputFileName(m_pdf);
        return printer;
    }});
    m_window->actionFor(Command::PrintNow)->trigger();
    QCOMPARE(pages().front().simplified(), QString("one two"));
    m_window->textArea()->send(SCI_SETSEL, 4, 7);
    m_window->actionFor(Command::PrintNow)->trigger();
    QCOMPARE(pages().front().simplified(), QString("two"));
}

void TestPrinting::nothingToPrint()
{
    print();
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY(m_questions.front().text.contains("new 1"));
    QVERIFY(!QFileInfo::exists(m_pdf));
}

void TestPrinting::cancelled()
{
    QFile before(m_pdf);
    QVERIFY(before.open(QIODevice::WriteOnly));
    before.write("what was there");
    before.close();
    write(QByteArray("some words on a line\n").repeated(200000));
    QTimer watch;
    connect(&watch, &QTimer::timeout, this, [this] {
        for (QProgressDialog *progress : m_window->findChildren<QProgressDialog *>()) {
            if (progress->isVisible())
                progress->cancel();
        }
    });
    watch.start(50);
    print();
    QVERIFY(m_questions.empty());
    QVERIFY(before.open(QIODevice::ReadOnly));
    QCOMPARE(before.readAll(), QByteArray("what was there"));
    QCOMPARE(QDir(m_folder->path()).entryList({"*.pdf"}, QDir::Files | QDir::Hidden), QStringList("out.pdf"));
}

void TestPrinting::aFileThatCanNotBeWritten()
{
    write("one\n");
    m_pdf = "/proc/out.pdf";
    print();
    QCOMPARE(m_questions.size(), std::size_t(1));
    QCOMPARE(m_questions.front().kind, Question::Kind::Error);
}

void TestPrinting::theRightsOfTheFile()
{
#ifdef Q_OS_WIN
    QSKIP("Windows has no such permissions");
#else
    write("one\n");
    const auto others = QFile::ReadGroup | QFile::ReadOther;
    const mode_t before = ::umask(0077);
    print();
    const QFile::Permissions ofPrivate = QFile::permissions(m_pdf);
    ::umask(0022);
    QVERIFY(QFile::remove(m_pdf));
    print();
    ::umask(before);
    QVERIFY(!(ofPrivate & others));
    QVERIFY((QFile::permissions(m_pdf) & others) == others);
    // One that is there keeps its own.
    QVERIFY(QFile::setPermissions(m_pdf, QFile::ReadOwner | QFile::WriteOwner));
    print();
    QVERIFY(!(QFile::permissions(m_pdf) & others));
    QVERIFY(pages().front().contains("one"));
#endif
}

void TestPrinting::marginsWithoutRoom()
{
    write("one\n");
    PrintSettings settings = plain();
    settings.margins = {100, 0, 100, 0};
    m_window->printCommands()->setSettings(settings);
    print();
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY(!QFileInfo::exists(m_pdf));
    settings.margins = {80, 50, 0, 0};
    m_window->printCommands()->setSettings(settings);
    print();
    const QImage image = page(1);
    int left = image.width();
    int top = image.height();
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (QColor(image.pixel(x, y)).lightness() < 200) {
                left = std::min(left, x);
                top = std::min(top, y);
            }
        }
    }
    constexpr double dotsInMillimetre = 50 / 25.4;
    QVERIFY2(std::abs(left / dotsInMillimetre - 80) < 2, qPrintable(QString::number(left / dotsInMillimetre)));
    QVERIFY2(top / dotsInMillimetre > 49 && top / dotsInMillimetre < 56, qPrintable(QString::number(top / dotsInMillimetre)));
}

void TestPrinting::theSettings()
{
    PrintCommands &printing = *m_window->printCommands();
    {
        PrintingPage page(printing, *m_settings);
        QVERIFY(page.lineNumbersBox()->isChecked() && !page.formFeedBox()->isChecked());
        QCOMPARE(page.colorsChoice()->checkedId(), 3);
        QCOMPARE(page.header().font->currentText(), QString("Noto Sans Mono"));
        QVERIFY(!page.hasChanges());
        page.formFeedBox()->setChecked(true);
        page.marginFields()[2]->setValue(15);
        page.colorsChoice()->button(1)->setChecked(true);
        page.footer().texts[1]->setText("Page ");
        page.footer().size->setValue(12);
        page.footer().italic->setChecked(true);
        page.show();
        QVERIFY(QTest::qWaitForWindowActive(&page));
        page.footer().texts[1]->setFocus();
        page.variableList()->setCurrentIndex(3);
        page.insertButton()->click();
        QCOMPARE(page.footer().texts[1]->text(), QString("Page $(CURRENT_PRINTING_PAGE)"));
        QCOMPARE(printing.settings().footer.texts[1], page.footer().texts[1]->text());
        QVERIFY(page.hasChanges());
        page.revert();
        QCOMPARE(printing.settings(), PrintSettings());
        page.formFeedBox()->setChecked(true);
        page.marginFields()[2]->setValue(15);
        page.footer().texts[1]->setText("Page");
        page.save();
        QVERIFY(!page.hasChanges());
    }
    const PrintSettings kept = printing.settings();
    QVERIFY(kept.formFeedStartsPage && kept.margins[2] == 15 && kept.footer.texts[1] == "Page");
    start();
    QCOMPARE(m_window->printCommands()->settings(), kept);
}

int main(int argc, char *argv[])
{
    qputenv("CUPS_SERVER", "127.0.0.1:1");  // no printer can be reached, however this test is started
    QApplication app(argc, argv);
    setUpApplication();
    TestPrinting test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_printing.moc"
