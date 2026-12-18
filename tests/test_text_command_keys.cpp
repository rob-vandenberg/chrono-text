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
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "document_list/document_list_panel.h"
#include "function_list/function_list_panel.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "search_results/results_panel.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "workspace/folder_tree.h"
#include "workspace/workspace_panel.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeView>

#include <memory>

// --- Version ------------------------------------------------------------
// test_text_command_keys.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.89: The bar of Incremental Search
// v0.2.87: Initial release

using namespace chrono_text;

// While a panel has the keyboard, no key changes the text.
class TestTextCommandKeys : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void noKeyInAPanelChangesTheText_data();
    void noKeyInAPanelChangesTheText();
    void noKeyInIncrementalSearchChangesTheText_data() { noKeyInAPanelChangesTheText_data(); }
    void noKeyInIncrementalSearchChangesTheText();
    void aFieldInAPanelKeepsItsKeys();
    void theMenuStillWorks();
    void theFolderOfAFile();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    QByteArray text() const { return m_window->documentTabs()->current()->bytes(); }
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    void start();

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

namespace {

const QByteArray before = "one two\n  three\nfour\nfour\n";

} // namespace

void TestTextCommandKeys::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestTextCommandKeys::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestTextCommandKeys::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestTextCommandKeys::noKeyInAPanelChangesTheText_data()
{
    QTest::addColumn<QKeySequence>("key");
    for (const char *key : {"Ctrl+X", "Shift+Del", "Ctrl+V", "Shift+Ins", "Ctrl+Z", "Alt+Backspace", "Ctrl+Y", "Ctrl+Shift+Z", "Ctrl+D", "Backspace", "Del",
                            "Ctrl+I", "Ctrl+J", "Ctrl+Shift+Up", "Ctrl+Shift+Down", "Ctrl+Alt+Return", "Ctrl+Alt+Shift+Return", "Ctrl+Q", "Ctrl+K",
                            "Ctrl+Shift+K", "Ctrl+Shift+Q", "Ctrl+U", "Ctrl+Shift+U", "Alt+U", "Ctrl+L", "Ctrl+Shift+L", "Ctrl+T", "Ctrl+Return", "Ctrl+Backspace", "Ctrl+Del", "F9"})
        QTest::newRow(key) << QKeySequence(key);
}

void TestTextCommandKeys::noKeyInAPanelChangesTheText()
{
    QFETCH(const QKeySequence, key);
    area()->send(SCI_ADDTEXT, before.size(), reinterpret_cast<Scintilla::sptr_t>(before.constData()));
    m_window->actionFor(Command::DuplicateLine)->setShortcut(QKeySequence("F9"));  // a key the user gave
    area()->send(SCI_SETSEL, 2, 12);
    QApplication::clipboard()->setText("pasted");
    const auto press = [&key](QWidget *widget) { QTest::keyClick(widget, key[0].key(), key[0].keyboardModifiers()); };
    const auto check = [this, &press](DockPanel *panel) {
        QTRY_VERIFY(panel->isAncestorOf(QApplication::focusWidget()));
        press(QApplication::focusWidget());
        QCoreApplication::processEvents();
        QCOMPARE(text(), before);
        QCOMPARE(m_window->documentTabs()->count(), 1);
    };
    run(Command::DocumentList);
    check(m_window->documentListPanel());
    run(Command::FolderAsWorkspace);
    check(m_window->workspacePanel());
    run(Command::FunctionList);
    check(m_window->functionListPanel());
    // Pulled loose it is a window of its own.
    m_window->functionListPanel()->looseButton()->click();
    QVERIFY(QTest::qWaitForWindowActive(m_window->functionListPanel()));
    m_window->functionListPanel()->list()->field()->setFocus();
    check(m_window->functionListPanel());
}

void TestTextCommandKeys::noKeyInIncrementalSearchChangesTheText()
{
    QFETCH(const QKeySequence, key);
    area()->send(SCI_ADDTEXT, before.size(), reinterpret_cast<Scintilla::sptr_t>(before.constData()));
    m_window->actionFor(Command::DuplicateLine)->setShortcut(QKeySequence("F9"));
    area()->send(SCI_SETSEL, 2, 12);
    QApplication::clipboard()->setText("pasted");
    run(Command::IncrementalSearch);
    QTRY_VERIFY(qobject_cast<QLineEdit *>(QApplication::focusWidget()) != nullptr);
    QTest::keyClick(QApplication::focusWidget(), key[0].key(), key[0].keyboardModifiers());
    QCoreApplication::processEvents();
    QCOMPARE(text(), before);
    QCOMPARE(m_window->documentTabs()->count(), 1);
}

void TestTextCommandKeys::aFieldInAPanelKeepsItsKeys()
{
    run(Command::FunctionList);
    QLineEdit *field = m_window->functionListPanel()->list()->field();
    field->setFocus();
    QApplication::clipboard()->setText("word");
    QTest::keyClick(field, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(field->text(), QString("word"));
    QTest::keyClick(field, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(field->text(), QString());
    QCOMPARE(text(), QByteArray());
}

void TestTextCommandKeys::theMenuStillWorks()
{
    QApplication::clipboard()->setText("word");
    run(Command::DocumentList);
    run(Command::Paste);  // as a click in the menu does
    QCOMPARE(text(), QByteArray("word"));
    area()->setFocus();
    QTest::keyClick(area(), Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(text(), QByteArray("wordword"));
}

void TestTextCommandKeys::theFolderOfAFile()
{
    QAction *item = m_window->actionFor(Command::WorkspaceOfFile);
    QVERIFY(!item->isEnabled());  // a new tab is in no folder
    QFile file(m_folder->filePath("notes.txt"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    m_window->fileCommands()->openPath(file.fileName());
    QVERIFY(item->isEnabled());
    item->trigger();
    QVERIFY(m_window->workspacePanel()->isVisible());
    QCOMPARE(m_window->workspacePanel()->tree()->topLevelItemCount(), 1);
    QCOMPARE(m_window->workspacePanel()->tree()->topLevelItem(0)->text(0), QDir(m_folder->path()).dirName());
}

QTEST_MAIN(TestTextCommandKeys)
#include "test_text_command_keys.moc"
