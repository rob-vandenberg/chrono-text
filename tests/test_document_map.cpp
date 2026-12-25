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
#include "document_map/document_map_panel.h"
#include "document_map/map_preview.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "document_map/map_picture.h"
#include "documents/text_styler.h"
#include "marks/mark_commands.h"
#include "marks/text_marks.h"
#include "documents/file_commands.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMouseEvent>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QWheelEvent>

#include <cstdlib>
#include <memory>
#include <utility>

// --- Version ------------------------------------------------------------
// test_document_map.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.0.133: Uses the Chrono C++ library
// v0.2.88: The box is measured against the height of the map
// v0.2.84: Initial release

using namespace chrono_text;

// View › Document Map: the whole text very small, with a box around what is in view.
class TestDocumentMap : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void itShowsTheTextInItsColors();
    void aMarkHasItsFrame();
    void theBoxShowsWhatIsInView();
    void clickAndDragMoveTheText();
    void theWheelAndTheKeys();
    void itFollowsFoldingWrappingAndTheZoom();
    void itFollowsTyping();
    void itFollowsTheTabAndTheArea();
    void longLinesLeaveItEmpty();
    void thePreview();
    void everyCharacterIsDrawn();

private:
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    void start();
    void run(Command command) const
    {
        m_window->actionFor(command)->trigger();
        QCoreApplication::processEvents();
    }
    Document *open(const QString &name, const QByteArray &text) const;
    DocumentMap *map() const { return m_window->documentMapPanel()->map(); }
    int first() const { return static_cast<int>(area()->send(SCI_GETFIRSTVISIBLELINE)); }
    void scroll(int line) const
    {
        area()->send(SCI_SETFIRSTVISIBLELINE, static_cast<Scintilla::uptr_t>(line));
        settle();
    }
    static void settle() { QTest::qWait(150); }  // longer than the map waits
    // How many pixels of a row have this color as their strongest part; row of the map.
    int colored(int row) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestDocumentMap::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestDocumentMap::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestDocumentMap::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(1000, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    run(Command::DocumentMap);
    QCoreApplication::processEvents();
}

Document *TestDocumentMap::open(const QString &name, const QByteArray &text) const
{
    QDir(m_folder->path()).mkpath(QFileInfo(m_folder->filePath(name)).path());
    QFile file(m_folder->filePath(name));
    if (!file.open(QIODevice::WriteOnly))
        qFatal("%s", qPrintable(name));
    file.write(text);
    file.close();
    Document *document = m_window->fileCommands()->openPath(QFileInfo(file).absoluteFilePath());
    QCoreApplication::processEvents();
    return document;
}

int TestDocumentMap::colored(int row) const
{
    const QImage picture = map()->picture();
    const int height = map()->place().rowHeight;
    const QRgb background = picture.pixel(picture.width() - 1, picture.height() - 1);
    int count = 0;
    for (int y = row * height; y < (row + 1) * height; ++y) {
        for (int x = 0; x < picture.width(); ++x)
            count += picture.pixel(x, y) != background ? 1 : 0;
    }
    return count;
}

void TestDocumentMap::itShowsTheTextInItsColors()
{
    QCOMPARE(m_window->dockWidgetArea(m_window->documentMapPanel()), Qt::RightDockWidgetArea);
    open("a.cpp", "// comment comment\n\nreturn;\n");
    settle();
    QVERIFY(colored(0) > 0 && colored(1) == 0 && colored(2) > 0 && colored(3) == 0);
    const auto strongest = [this](int row) {
        int green = 0;
        int blue = 0;
        for (int x = 0; x < 30; ++x) {
            const QRgb pixel = map()->picture().pixel(x, row * map()->place().rowHeight + 1);
            green += qGreen(pixel) - qBlue(pixel);
            blue += qBlue(pixel) - qGreen(pixel);
        }
        return std::pair(green, blue);
    };
    QVERIFY(strongest(0).first > 0);   // comments are green
    QVERIFY(strongest(2).second > 0);  // keywords are blue
    run(Command::DocumentMap);
    QVERIFY(!map()->isVisible() && area()->hasFocus());
}

void TestDocumentMap::aMarkHasItsFrame()
{
    open("a.txt", "one two three\n");
    m_window->textStyler()->showMode(TextMode::HighContrastDark);
    const text_marks::Palette &palette = m_window->markCommands()->palette();
    text_marks::add(area(), 1, {4, 7}, palette);
    settle();
    const int border = palette[0].border;
    const QRgb frame = qRgb(border & 0xFF, (border >> 8) & 0xFF, (border >> 16) & 0xFF);
    const QImage picture = map()->picture();
    int found = 0;
    for (int x = 0; x < picture.width(); ++x)
        found += picture.pixel(x, 0) == frame ? 1 : 0;
    QCOMPARE(found, 3 * MapPicture::columnWidth);  // the whole word, along its top
}

void TestDocumentMap::theBoxShowsWhatIsInView()
{
    open("a.txt", QByteArray("line\n").repeated(2000));
    settle();
    QCOMPARE(map()->box().top(), 0.0);
    const double height = map()->box().height();
    QCOMPARE(height, static_cast<double>(area()->send(SCI_LINESONSCREEN) * map()->place().rowHeight));
    scroll(1000);
    QVERIFY(std::abs(map()->box().center().y() - map()->height() / 2.0) < 20);  // halfway the text
    QCOMPARE(map()->place().firstRow, std::int64_t(1000));
    scroll(5000);
    QVERIFY(std::abs(map()->box().bottom() - map()->height()) <= 4);
    // A short text starts at the top, and the box is as high as the view.
    open("b.txt", "one\ntwo\n");
    settle();
    QCOMPARE(map()->box().top(), 0.0);
}

void TestDocumentMap::clickAndDragMoveTheText()
{
    open("a.txt", QByteArray("line\n").repeated(2000));
    settle();
    const int inView = static_cast<int>(area()->send(SCI_LINESONSCREEN));
    // A click outside the box brings that place to the middle.
    const int row = 120;
    QTest::mouseClick(map(), Qt::LeftButton, {}, QPoint(20, row * map()->place().rowHeight + 1));
    QCOMPARE(first(), row - inView / 2);
    // A click in the box moves nothing.
    settle();
    QTest::mouseClick(map(), Qt::LeftButton, {}, QPoint(20, static_cast<int>(map()->box().center().y())));
    QCOMPARE(first(), row - inView / 2);
    // Dragged, the box stays under the mouse.
    const int from = static_cast<int>(map()->box().top()) + 10;
    QTest::mousePress(map(), Qt::LeftButton, {}, QPoint(20, from));
    for (int y = from; y <= 300; y += 10) {
        QMouseEvent move(QEvent::MouseMove, QPointF(20, y), map()->mapToGlobal(QPointF(20, y)), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(map(), &move);
        QTest::qWait(15);
    }
    settle();
    QVERIFY2(std::abs(map()->box().top() + 10 - 300) <= 12, qPrintable(QString::number(map()->box().top())));
    QMouseEvent end(QEvent::MouseMove, QPointF(20, 5000), map()->mapToGlobal(QPointF(20, 5000)), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(map(), &end);
    QTest::mouseRelease(map(), Qt::LeftButton, {}, QPoint(20, 590));
    QCOMPARE(std::int64_t(first()), map()->place().lastFirst);
    // A short text can't be moved.
    open("b.txt", "one\ntwo\n");
    settle();
    QTest::mouseClick(map(), Qt::LeftButton, {}, QPoint(20, 300));
    QCOMPARE(first(), 0);
}

void TestDocumentMap::theWheelAndTheKeys()
{
    open("a.txt", QByteArray("line\n").repeated(2000));
    settle();
    const QPointF place(20, 300);
    QWheelEvent down(place, map()->mapToGlobal(place), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(map(), &down);
    QVERIFY(first() > 0);
    map()->setFocus();
    scroll(100);
    const int page = static_cast<int>(area()->send(SCI_LINESONSCREEN));
    QTest::keyClick(map(), Qt::Key_Down);
    QCOMPARE(first(), 101);
    QTest::keyClick(map(), Qt::Key_Up);
    QTest::keyClick(map(), Qt::Key_Up);
    QCOMPARE(first(), 99);
    QTest::keyClick(map(), Qt::Key_PageDown);
    QCOMPARE(first(), 99 + page);
    QTest::keyClick(map(), Qt::Key_PageUp);
    QCOMPARE(first(), 99);
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), Scintilla::sptr_t(0));
    QTest::keyClick(map(), Qt::Key_Escape);
    QVERIFY(area()->hasFocus());
}

void TestDocumentMap::itFollowsFoldingWrappingAndTheZoom()
{
    open("a.cpp", "int one()\n{\n    return 1;\n    return 2;\n}\nint two;\n");
    settle();
    QCOMPARE(map()->place().rows, std::int64_t(7));
    QVERIFY(colored(5) > 0);
    run(Command::FoldAll);
    settle();
    QCOMPARE(map()->place().rows, std::int64_t(area()->send(SCI_VISIBLEFROMDOCLINE, 7)));
    QVERIFY(map()->place().rows < 7);
    QVERIFY(colored(static_cast<int>(map()->place().rows) - 2) > 0);
    QCOMPARE(colored(static_cast<int>(map()->place().rows)), 0);
    // A long line is as many rows as in the text.
    open("b.txt", QByteArray("word ").repeated(200));
    settle();
    QCOMPARE(map()->place().rows, std::int64_t(1));
    run(Command::WordWrap);
    settle();
    const auto wrapped = static_cast<int>(area()->send(SCI_WRAPCOUNT, 0));
    QVERIFY(wrapped > 3);
    QCOMPARE(map()->place().rows, std::int64_t(wrapped));
    for (int row = 0; row < wrapped - 1; ++row)
        QVERIFY(colored(row) > 0);
    QCOMPARE(colored(wrapped), 0);
    open("c.txt", QByteArray("line\n").repeated(500));
    settle();
    const double before = map()->box().height();
    for (int step = 0; step < 5; ++step)
        run(Command::ZoomIn);
    settle();
    QVERIFY(map()->box().height() < before);
}

void TestDocumentMap::itFollowsTyping()
{
    open("a.txt", "\n\n");
    settle();
    QCOMPARE(colored(0), 0);
    area()->setFocus();
    QTest::keyClicks(area(), "typed");
    QTRY_VERIFY(colored(0) > 0);
    run(Command::Undo);
    QTRY_COMPARE(colored(0), 0);
    QCOMPARE(tabs()->current()->bytes(), QByteArray("\n\n"));
    QVERIFY(!tabs()->current()->isUnsaved());
}

void TestDocumentMap::itFollowsTheTabAndTheArea()
{
    open("a.txt", QByteArray("line\n").repeated(300));
    open("b.txt", "\n\nthree\n");
    settle();
    QVERIFY(colored(0) == 0 && colored(2) > 0);
    tabs()->setCurrent(tabs()->documents()[0]);
    settle();
    QVERIFY(colored(0) > 0);
    run(Command::CloneToOtherView);
    scroll(100);
    QCOMPARE(map()->place().firstRow, std::int64_t(100));
    run(Command::FocusOtherView);
    settle();
    QCOMPARE(map()->place().firstRow, std::int64_t(0));
    // The other area says nothing.
    tabs()->textArea(DocumentTabs::Which::Other)->send(SCI_SETFIRSTVISIBLELINE, 150);
    settle();
    QCOMPARE(map()->place().firstRow, std::int64_t(0));
    run(Command::FocusOtherView);
    run(Command::Close);
    settle();
    QVERIFY(colored(0) > 0);
    // Hidden, and back with another text.
    run(Command::DocumentMap);
    open("c.txt", "\nc\n");
    run(Command::DocumentMap);
    settle();
    QVERIFY(colored(0) == 0 && colored(1) > 0);
}

void TestDocumentMap::longLinesLeaveItEmpty()
{
    open("a.txt", QByteArray("0123456789").repeated(60'000) + "\nshort\n");
    settle();
    QVERIFY(map()->problem().contains("so long"));
    const int before = first();
    QTest::mouseClick(map(), Qt::LeftButton, {}, QPoint(20, 300));
    QCOMPARE(first(), before);
    open("b.txt", "short\n");
    settle();
    QVERIFY(map()->problem().isEmpty());
    // A large file with ordinary lines has its map.
    open("c.txt", QByteArray("an ordinary line of text\n").repeated(400'000));
    settle();
    QVERIFY(map()->problem().isEmpty() && colored(0) > 0);
}

void TestDocumentMap::thePreview()
{
    QByteArray text;
    for (int number = 0; number < 500; ++number)
        text += "line " + QByteArray::number(number) + '\n';
    open("a.txt", text);
    settle();
    const auto point = [this](int row) {
        const QPointF place(20, row * map()->place().rowHeight + 1);
        QMouseEvent move(QEvent::MouseMove, place, map()->mapToGlobal(place), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(map(), &move);
    };
    point(80);
    QTest::qWait(600);
    QVERIFY(!map()->preview()->isVisible());  // off at first
    TabSettings settings = tabs()->settings();
    settings.hasMapPreviews = true;
    tabs()->setSettings(settings);
    keepTabSettings(*m_settings, settings);
    QVERIFY(keptTabSettings(m_settings.get()).hasMapPreviews);
    point(80);
    QTRY_VERIFY(map()->preview()->isVisible());
    const ScintillaEditBase *shown = map()->preview()->text();
    QCOMPARE(shown->send(SCI_GETLENGTH), area()->send(SCI_GETLENGTH));
    const auto inMiddle = [shown] { return shown->send(SCI_GETFIRSTVISIBLELINE) + shown->send(SCI_LINESONSCREEN) / 2; };
    QVERIFY(std::abs(inMiddle() - 80) <= 1);
    QCOMPARE(shown->send(SCI_TEXTHEIGHT), area()->send(SCI_TEXTHEIGHT));
    QVERIFY(map()->preview()->geometry().right() <= map()->mapToGlobal(QPoint(0, 0)).x() + 4);
    QCOMPARE(first(), 0);
    point(100);
    QVERIFY(std::abs(inMiddle() - 100) <= 1);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(map(), &leave);
    QVERIFY(!map()->preview()->isVisible());
    QCOMPARE(shown->send(SCI_GETLENGTH), Scintilla::sptr_t(0));
    QCOMPARE(tabs()->current()->bytes(), text);
    // The tab closes while it shows.
    point(80);
    QTRY_VERIFY(map()->preview()->isVisible());
    run(Command::Close);
    QVERIFY(!map()->preview()->isVisible());
}

void TestDocumentMap::everyCharacterIsDrawn()
{
    open("a.txt", QString::fromUtf8("\u00E9\u00E9\u00E9\n\u65E5\u672C\u8A9E\n\U0001F600\n\tx\n\x01\xFF").toUtf8() + "\n\xFF\xC3\n");
    settle();
    for (const int row : {0, 1, 3})
        QVERIFY(colored(row) > 0);
    for (const int scale : {50, 200}) {
        setProgramScale(scale);
        settle();
        QVERIFY(colored(0) > 0);
        QCOMPARE(map()->place().rowHeight, scale == 50 ? 2 : 8);
    }
}

QTEST_MAIN(TestDocumentMap)
#include "test_document_map.moc"
