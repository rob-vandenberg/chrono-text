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
#include "character_panel/character_list.h"
#include "character_panel/character_panel.h"
#include "clipboard_history/clipboard_history.h"
#include "clipboard_history/clipboard_panel.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encodings.h"
#include "main_window.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QSettings>
#include <QStatusBar>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QTreeWidget>

#include <memory>

// --- Version ------------------------------------------------------------
// test_character_and_clipboard_panels.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.133: Uses the Chrono C++ library
// v0.2.78: Initial release

using namespace chrono_text;

// The panels at the side: the Character Panel, the Clipboard History, and how they share a side.
class TestSidePanels : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void theCharactersOfEachEncoding();
    void aCharacterGoesIntoTheText();
    void theListFollowsTheTab();
    void theHistoryKeepsWhatWasCopied();
    void secretsStayOut();
    void theHistoryHasItsLimits();
    void aTextOfTheHistoryIsPasted();
    void deletingFromTheHistory();
    void theHistoryIsNeverWritten();
    void theItemsOpenAndClose();
    void twoPanelsShareASide();
    void looseAndBack();
    void theSideAndTheWidthAreKept();
    void smallWindowsAndScales_data();
    void smallWindowsAndScales();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    CharacterPanel *characters() const { return m_window->characterPanel(); }
    ClipboardPanel *clipboard() const { return m_window->clipboardPanel(); }
    QAction *item(Command command) const { return m_window->actionFor(command); }
    // The texts of the history, the newest first.
    QStringList history() const { return m_window->findChild<ClipboardHistory *>()->texts(); }
    static void copy(const QString &text) { QApplication::clipboard()->setText(text); }
    QTabBar *sideTabs() const;
    void startProgram();

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestSidePanels::init()
{
    QApplication::clipboard()->clear();
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    startProgram();
}

void TestSidePanels::startProgram()
{
    if (m_window != nullptr)
        m_window->close();
    m_window.reset();
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(1000, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestSidePanels::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

// The tabs of panels that share a side; null without them.
QTabBar *TestSidePanels::sideTabs() const
{
    for (QTabBar *bar : m_window->findChildren<QTabBar *>(Qt::FindDirectChildrenOnly)) {
        if (bar->isVisible() && bar->count() > 1)
            return bar;
    }
    return nullptr;
}

void TestSidePanels::theCharactersOfEachEncoding()
{
    const std::vector<ListedCharacter> ansi = listedCharacters(encodings::utf8);
    QCOMPARE(ansi.size(), std::size_t(256));
    QCOMPARE(ansi[0].shown, QString("NUL"));
    QCOMPARE(ansi[0].character, QString(QChar(0)));
    QCOMPARE(ansi[9].shown, QString("TAB"));
    QCOMPARE(ansi[32].shown, QString("Space"));
    QCOMPARE(ansi[38].shown + ansi[38].htmlName + ansi[38].htmlDecimal + ansi[38].htmlHexadecimal, QString("&&amp;&#38;&#x26;"));
    QCOMPARE(ansi[65].shown + ansi[65].htmlName, QString("A"));
    QCOMPARE(ansi[128].shown + ansi[128].htmlName + ansi[128].htmlDecimal + ansi[128].htmlHexadecimal, QString::fromUtf8("\xE2\x82\xAC&euro;&#8364;&#x20AC;"));
    QCOMPARE(ansi[255].htmlName, QString("&yuml;"));
    const std::vector<ListedCharacter> greek = listedCharacters("Windows-1253");
    QCOMPARE(greek[0xE1].shown + greek[0xE1].htmlName, QString::fromUtf8("\xCE\xB1&alpha;"));
    QCOMPARE(listedEncoding("Shift-JIS"), encodings::ansi);
    QCOMPARE(listedEncoding("Windows-1253"), QString("Windows-1253"));
    for (const QString &encoding : encodings::characterSets())
        QVERIFY(listedCharacters(encoding)[65].character == "A");
}

void TestSidePanels::aCharacterGoesIntoTheText()
{
    document()->setTextFromFile("ab");
    area()->send(SCI_GOTOPOS, 1);
    item(Command::CharacterPanel)->trigger();
    QTreeWidget *list = characters()->list();
    QVERIFY(list->hasFocus());
    QCOMPARE(list->topLevelItemCount(), 256);
    QTreeWidgetItem *amp = list->topLevelItem(38);
    list->scrollToItem(amp);
    for (const int column : {3, 0}) {
        const QPoint place = list->visualRect(list->model()->index(38, column)).center();
        QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, place);
        QTest::mouseDClick(list->viewport(), Qt::LeftButton, {}, place);
    }
    QCOMPARE(document()->bytes(), QByteArray("a&amp;38b"));
    QVERIFY(area()->hasFocus());
    // With the keyboard: the cell that is chosen.
    list->setFocus();
    list->setCurrentItem(list->topLevelItem(64), 2);
    QTest::keyClick(list, Qt::Key_Down);
    QTest::keyClick(list, Qt::Key_Return);
    QTest::keyClick(list, Qt::Key_Right);
    QTest::keyClick(list, Qt::Key_Return);  // "A" has no HTML name
    list->setCurrentItem(list->topLevelItem(0), 2);
    QTest::keyClick(list, Qt::Key_Return);
    list->setCurrentItem(list->topLevelItem(13), 2);
    QTest::keyClick(list, Qt::Key_Return);
    QCOMPARE(document()->bytes().toHex(), QByteArray("a&amp;38A\0\rb", 12).toHex());
    list->setFocus();
    QTest::keyClick(list, Qt::Key_Escape);
    QVERIFY(area()->hasFocus());
}

void TestSidePanels::theListFollowsTheTab()
{
    QTreeWidgetItem *row = characters()->list()->topLevelItem(0xE1);
    QCOMPARE(row->text(2), QString::fromUtf8("\xC3\xA1"));
    document()->setEncoding("Windows-1253");
    QCOMPARE(row->text(2), QString::fromUtf8("\xCE\xB1"));
    item(Command::New)->trigger();
    QCOMPARE(row->text(2), QString::fromUtf8("\xC3\xA1"));
}

void TestSidePanels::theHistoryKeepsWhatWasCopied()
{
    copy("one");
    document()->setTextFromFile("two\n  three\n");
    area()->send(SCI_SETSELECTION, 11, 0);
    item(Command::Copy)->trigger();
    copy("one");
    copy("");
    item(Command::ClipboardHistory)->trigger();
    QCOMPARE(history(), QStringList({"one", "two\n  three"}));
    QListWidget *list = clipboard()->list();
    QCOMPARE(list->count(), 2);
    QCOMPARE(list->item(1)->text(), QString("two three"));
    copy(" \n\t");
    QCOMPARE(list->item(0)->text(), QString::fromUtf8("\xC2\xB7\xE2\x86\xB5\xE2\x86\x92"));
    copy("<b>" + QString("x").repeated(5000));
    QVERIFY(list->item(0)->text().size() <= 500);
    QVERIFY(list->item(0)->toolTip().contains("&lt;b&gt;") && list->item(0)->toolTip().size() < 3000);
}

void TestSidePanels::secretsStayOut()
{
    auto *data = new QMimeData;
    data->setText("password");
    data->setData("x-kde-passwordManagerHint", "secret");
    QApplication::clipboard()->setMimeData(data);
    QVERIFY(history().isEmpty());
    copy("open");
    QCOMPARE(history(), QStringList({"open"}));
}

void TestSidePanels::theHistoryHasItsLimits()
{
    for (int number = 0; number < 203; ++number)
        copy(QString::number(number));
    QCOMPARE(history().size(), 200);
    QCOMPARE(history().first(), QString("202"));
    QCOMPARE(history().last(), QString("3"));
    copy(QString("a").repeated(15'000'000));  // 30 MB
    copy(QString("b").repeated(15'000'000));
    QCOMPARE(history().size(), 1);
    copy(QString("c").repeated(26'000'000));  // too large for the list at all
    QCOMPARE(history().size(), 1);
    QCOMPARE(history().first().at(0), QChar('b'));
}

void TestSidePanels::aTextOfTheHistoryIsPasted()
{
    copy("1\n2");
    copy("new");
    document()->setTextFromFile("a[]b");
    document()->setLineEnding(SC_EOL_CRLF);
    area()->send(SCI_SETSELECTION, 3, 1);
    item(Command::ClipboardHistory)->trigger();
    QListWidget *list = clipboard()->list();
    const QPoint place = list->visualItemRect(list->item(1)).center();
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, place);
    QTest::mouseDClick(list->viewport(), Qt::LeftButton, {}, place);
    QCOMPARE(document()->bytes(), QByteArray("a1\r\n2b"));
    QVERIFY(area()->hasFocus());
    list->setFocus();
    QTest::keyClick(list, Qt::Key_Up);
    QTest::keyClick(list, Qt::Key_Enter);
    QCOMPARE(document()->bytes(), QByteArray("a1\r\n2newb"));
    QCOMPARE(history(), QStringList({"new", "1\n2"}));
    // A read-only tab doesn't change.
    document()->setReadOnly(true);
    list->setFocus();
    QTest::keyClick(list, Qt::Key_Enter);
    QCOMPARE(document()->bytes(), QByteArray("a1\r\n2newb"));
}

void TestSidePanels::deletingFromTheHistory()
{
    for (const char *text : {"1", "2", "3", "4"})
        copy(text);
    document()->setTextFromFile("text");
    item(Command::ClipboardHistory)->trigger();
    QListWidget *list = clipboard()->list();
    list->setCurrentRow(1);
    QTest::keyClick(list, Qt::Key_Delete);
    QCOMPARE(history(), QStringList({"4", "2", "1"}));
    QCOMPARE(list->currentRow(), 1);
    QCOMPARE(document()->bytes(), QByteArray("text"));
    const auto choose = [this](const QString &text) {
        QMenu *menu = clipboard()->showMenu(QPoint(0, 0));
        for (QAction *action : menu->actions()) {
            if (action->text() == text)
                action->trigger();
        }
        menu->close();
    };
    choose("Copy");
    QCOMPARE(history(), QStringList({"2", "4", "1"}));
    QCOMPARE(QApplication::clipboard()->text(), QString("2"));
    list->setCurrentRow(0);
    choose("Delete");
    QCOMPARE(history(), QStringList({"4", "1"}));
    list->setCurrentRow(1);
    QTest::keyClick(list, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(history(), QStringList({"1", "4"}));
    // The chosen text stays chosen, wherever it goes.
    QCOMPARE(list->currentItem()->text(), QString("1"));
    copy("5");
    QCOMPARE(list->currentItem()->text(), QString("1"));
    list->setCurrentRow(2);
    QTest::keyClick(list, Qt::Key_C, Qt::ControlModifier);
    QTest::keyClick(list, Qt::Key_Delete);
    QCOMPARE(history(), QStringList({"5", "1"}));
    list->setCurrentRow(1);
    area()->setFocus();
    copy("6");
    QCOMPARE(list->currentItem()->text(), QString("6"));  // the newest, while nobody is in the list
    list->setFocus();
    choose("Clear All");
    QVERIFY(history().isEmpty() && list->count() == 0);
    QTest::keyClick(list, Qt::Key_Delete);
    QTest::keyClick(list, Qt::Key_Enter);
}

void TestSidePanels::theHistoryIsNeverWritten()
{
    copy("only-in-memory");
    item(Command::ClipboardHistory)->trigger();
    document()->setTextFromFile("text");
    startProgram();
    m_settings->sync();
    QDir folder(m_folder->path());
    for (const QFileInfo &info : folder.entryInfoList(QDir::Files) + QDir(folder.filePath("backup")).entryInfoList(QDir::Files)) {
        QFile file(info.filePath());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY2(!file.readAll().contains("only-in-memory"), qPrintable(info.filePath()));
    }
    QVERIFY(history().isEmpty());
}

void TestSidePanels::theItemsOpenAndClose()
{
    for (DockPanel *panel : {static_cast<DockPanel *>(characters()), static_cast<DockPanel *>(clipboard())}) {
        QAction *own = item(panel == characters() ? Command::CharacterPanel : Command::ClipboardHistory);
        QVERIFY(own->isCheckable() && !own->isChecked() && !panel->isVisible());
        own->trigger();
        QVERIFY(own->isChecked() && panel->isVisible());
        QCOMPARE(m_window->dockWidgetArea(panel), Qt::RightDockWidgetArea);
        own->trigger();
        QVERIFY(!own->isChecked() && !panel->isVisible());
        QVERIFY(area()->hasFocus());
        own->trigger();
        panel->closeButton()->click();
        QVERIFY(!own->isChecked());
    }
}

void TestSidePanels::twoPanelsShareASide()
{
    item(Command::CharacterPanel)->trigger();
    QCoreApplication::processEvents();
    const int width = characters()->width();
    QVERIFY(width > 300 && width < 500);
    item(Command::ClipboardHistory)->trigger();
    QCoreApplication::processEvents();
    QCOMPARE(m_window->tabifiedDockWidgets(characters()), QList<QDockWidget *>({clipboard()}));
    QTabBar *tabs = sideTabs();
    QVERIFY(tabs != nullptr);
    QCOMPARE(tabs->count(), 2);
    QCOMPARE(tabs->tabText(tabs->currentIndex()), QString("Clipboard History"));  // the last one opened is in front
    QCOMPARE(clipboard()->width(), width);
    QVERIFY(item(Command::CharacterPanel)->isChecked() && item(Command::ClipboardHistory)->isChecked());
    tabs->setCurrentIndex(1 - tabs->currentIndex());
    QCoreApplication::processEvents();
    QVERIFY(item(Command::CharacterPanel)->isChecked() && item(Command::ClipboardHistory)->isChecked());
    // Closing one leaves the other over the whole side.
    item(Command::ClipboardHistory)->trigger();
    QCoreApplication::processEvents();
    QVERIFY(sideTabs() == nullptr && characters()->isVisible());
    item(Command::ClipboardHistory)->trigger();
    QCoreApplication::processEvents();
    QVERIFY(sideTabs() != nullptr);
}

void TestSidePanels::looseAndBack()
{
    item(Command::CharacterPanel)->trigger();
    item(Command::ClipboardHistory)->trigger();
    clipboard()->looseButton()->click();
    QVERIFY(clipboard()->isWindow() && clipboard()->isVisible());
    QTRY_VERIFY(sideTabs() == nullptr);
    QVERIFY(item(Command::ClipboardHistory)->isChecked());
    clipboard()->looseButton()->click();
    QTRY_VERIFY(sideTabs() != nullptr);
    QVERIFY(!clipboard()->isWindow());
    QCOMPARE(m_window->tabifiedDockWidgets(characters()).size(), 1);
    // Loose one first, then the other one opens, and then it comes back.
    clipboard()->looseButton()->click();
    item(Command::CharacterPanel)->trigger();
    item(Command::CharacterPanel)->trigger();
    clipboard()->looseButton()->click();
    QTRY_VERIFY(sideTabs() != nullptr);
    clipboard()->looseButton()->click();
    startProgram();
    QVERIFY(!clipboard()->isVisible());  // no panel opens by itself
    item(Command::ClipboardHistory)->trigger();
    QVERIFY(clipboard()->isFloating());
}

void TestSidePanels::theSideAndTheWidthAreKept()
{
    item(Command::CharacterPanel)->trigger();
    m_window->addDockWidget(Qt::LeftDockWidgetArea, characters());  // as dragging does
    m_window->resizeDocks({characters()}, {333}, Qt::Horizontal);
    QCoreApplication::processEvents();
    QCOMPARE(characters()->width(), 333);
    startProgram();
    item(Command::CharacterPanel)->trigger();
    QCOMPARE(m_window->dockWidgetArea(characters()), Qt::LeftDockWidgetArea);
    QTRY_COMPARE(characters()->width(), 333);
    QVERIFY(characters()->geometry().left() < area()->mapTo(m_window.get(), QPoint(0, 0)).x());
    item(Command::ClipboardHistory)->trigger();  // at the other side
    QCoreApplication::processEvents();
    QVERIFY(sideTabs() == nullptr);
    // At another scale it keeps its share.
    item(Command::ClipboardHistory)->trigger();  // or the two take the whole window
    QCoreApplication::processEvents();
    const int width = characters()->width();
    setProgramScale(150);
    QTRY_VERIFY(qAbs(characters()->width() - width * 3 / 2) <= 2);
    startProgram();
    item(Command::CharacterPanel)->trigger();
    QTRY_VERIFY(qAbs(characters()->width() - width * 3 / 2) <= 2);
    setProgramScale(100);
    QTRY_VERIFY(qAbs(characters()->width() - width) <= 2);
    item(Command::ClipboardHistory)->trigger();
    // Behind a tab the width is that of the side.
    m_window->addDockWidget(Qt::RightDockWidgetArea, characters());
    item(Command::CharacterPanel)->trigger();
    item(Command::CharacterPanel)->trigger();
    item(Command::ClipboardHistory)->trigger();
    item(Command::ClipboardHistory)->trigger();  // in front
    m_window->resizeDocks({clipboard()}, {410}, Qt::Horizontal);
    QCoreApplication::processEvents();
    QCOMPARE(clipboard()->width(), 410);
    startProgram();
    item(Command::CharacterPanel)->trigger();
    QTRY_COMPARE(characters()->width(), 410);
}

void TestSidePanels::smallWindowsAndScales_data()
{
    QTest::addColumn<int>("scale");
    for (const int scale : {50, 100, 150, 200})
        QTest::addRow("%d%%", scale) << scale;
}

void TestSidePanels::smallWindowsAndScales()
{
    QFETCH(const int, scale);
    setProgramScale(scale);
    const QSize smallest(320 * scale / 100, 180 * scale / 100);
    item(Command::CharacterPanel)->trigger();
    item(Command::ClipboardHistory)->trigger();
    copy("a long text, " + QString("and more of it ").repeated(20));
    m_window->resize(smallest);
    QCoreApplication::processEvents();
    QTest::qWait(50);
    // The window stays as small as it may be, and the text and the panel both have a place.
    QVERIFY2(m_window->width() <= smallest.width() * 5 / 4, qPrintable(QString::number(m_window->width())));
    QVERIFY2(m_window->height() <= smallest.height() * 5 / 4, qPrintable(QString::number(m_window->height())));
    QVERIFY(clipboard()->geometry().right() < m_window->width());
    QVERIFY(clipboard()->geometry().bottom() < m_window->statusBar()->geometry().top());
    QVERIFY2(area()->width() >= 40 * scale / 100, qPrintable(QString::number(area()->width())));
    QVERIFY(clipboard()->list()->height() > 0 && clipboard()->closeButton()->isVisible());
}

QTEST_MAIN(TestSidePanels)
#include "test_character_and_clipboard_panels.moc"
