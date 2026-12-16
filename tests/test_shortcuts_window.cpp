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
#include "c_message_box.h"
#include "custom_texts/custom_texts.h"
#include "documents/file_commands.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/settings_folder.h"
#include "settings/theme.h"
#include "shared/sections_window/c_search_field.h"
#include "shared/sections_window/c_settings_window.h"
#include "shared/sections_window/pages/c_keyboard_shortcuts_section.h"
#include "shared/sections_window/pages/c_shortcuts_window.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_shortcuts_window.cpp 0.2.96

// --- Version history ----------------------------------------------------
// v0.2.96: Initial release

using namespace chrono_text;

// Settings › Keyboard Shortcuts..., a window of its own beside the Settings window.
class TestShortcutsWindow : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void theMenuOpensIt();
    void theShortcutsOfTheVersionBeforeAreThere();
    void itOpensAtTheLastPage();
    void eachWindowFindsItsOwn();
    void aKeyCountsInBothWindows();
    void theScalingKeysWorkThere();
    void eachWindowSavesAndAsksForItself();
    void leavingTheProgramAsksForBoth();
    void anImportInPreferences();
    void anImportOfTheSameShortcuts();
    void aFactoryResetAsksFirst();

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

    CShortcutsWindow *shortcuts() const;
    CKeyboardShortcutsSection *page(const QString &title) const;
    static QStringList rows(const CSettingsWindow *window);
    void answer(const QString &button, QStringList &seen);
    QList<QKeySequence> keys(const QString &id) const { return m_window->keyboardCommands().keys(id); }
};

const QString save = QStringLiteral("File/Save");
const QString next = QStringLiteral("Settings window/Next section");

QKeySequence key(const char *text)
{
    return QKeySequence(QLatin1String(text), QKeySequence::PortableText);
}

// The whole home folder is made up: the real settings and file types are never read or written.
void TestShortcutsWindow::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("HOME", at("home").toLocal8Bit());
    qputenv("XDG_CONFIG_HOME", at("home/.config").toLocal8Bit());
    qputenv("XDG_DATA_HOME", at("home/.local/share").toLocal8Bit());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation).startsWith(m_folder->path()));
    QVERIFY(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation).startsWith(m_folder->path()));
    m_answer = Answer::Cancel;
}

void TestShortcutsWindow::cleanup()
{
    end();
    m_folder.reset();
    setProgramScale(100);
}

void TestShortcutsWindow::end()
{
    if (m_window)
        m_window->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestShortcutsWindow::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestShortcutsWindow::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

void TestShortcutsWindow::start()
{
    end();
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at("home/.local/share/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

CShortcutsWindow *TestShortcutsWindow::shortcuts() const
{
    m_preferences->openShortcuts();
    return m_preferences->shortcutsWindow();
}

CKeyboardShortcutsSection *TestShortcutsWindow::page(const QString &title) const
{
    const CShortcutsWindow *window = m_preferences->shortcutsWindow();
    for (int section = 0; section < window->sectionCount(); ++section) {
        if (window->section(section)->title() == title)
            return qobject_cast<CKeyboardShortcutsSection *>(window->section(section));
    }
    return nullptr;
}

QStringList TestShortcutsWindow::rows(const CSettingsWindow *window)
{
    QStringList names;
    for (int row = 0; row < window->sectionList()->count(); ++row)
        names << window->sectionList()->item(row)->text();
    return names;
}

// Answers the next box with the button, and adds its text to `seen`.
void TestShortcutsWindow::answer(const QString &button, QStringList &seen)
{
    QTimer::singleShot(0, this, [&seen, button] {
        auto *box = qobject_cast<CMessageBox *>(QApplication::activeModalWidget());
        QVERIFY(box != nullptr);
        seen << box->text() + box->informativeText();
        for (QAbstractButton *each : box->buttons()) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        box->reject();
        QFAIL("no such button");
    });
}

void TestShortcutsWindow::theMenuOpensIt()
{
    start();
    QAction *item = m_window->actionFor(Command::KeyboardShortcuts);
    QVERIFY(item != nullptr && item->isEnabled() && item->shortcut().isEmpty());
    item->trigger();
    CShortcutsWindow *window = m_preferences->shortcutsWindow();
    QVERIFY(window != nullptr && window->isVisible());
    QCOMPARE(window->windowTitle(), QString("Keyboard Shortcuts"));
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QCOMPARE(window->windowHandle()->transientParent(), m_window->windowHandle());
    QVERIFY(!window->isModal());
    QVERIFY(m_preferences->window() == nullptr);
    QCOMPARE(rows(window), QStringList({"File", "Edit", "Search", "View", "Encoding", "Language", "Text area", "Settings", "Other", "Custom"}));
    QCOMPARE(window->section(window->currentSection())->title(), QString("File"));
    QVERIFY(window->importButton()->isHidden() && window->exportButton()->isHidden());
    // Once more: the same window.
    item->trigger();
    QCOMPARE(m_preferences->shortcutsWindow(), window);
    // It can have a key as any other command.
    page("Settings")->assign("Settings/Keyboard Shortcuts...", key("Ctrl+Alt+F9"));
    QCOMPARE(item->shortcut(), key("Ctrl+Alt+F9"));
    // Preferences has no shortcuts any more.
    m_preferences->open();
    QVERIFY(!rows(m_preferences->window()).contains("Keyboard shortcuts"));
    QVERIFY(m_preferences->window()->findChild<CKeyboardShortcutsSection *>() == nullptr);
    QVERIFY(m_preferences->window()->isVisible() && window->isVisible());
    window->closeWithoutAsking();
}

// What 0.2.95 wrote for a user who changed keys and texts.
void TestShortcutsWindow::theShortcutsOfTheVersionBeforeAreThere()
{
    const QByteArray before = "[keyboard-shortcuts]\n"
                              "Custom%20text%252Fdash=\n"
                              "Custom%20text%252Fmine=Ctrl+Alt+F7\n"
                              "File%252FSave=Ctrl+S F9\n"
                              "Settings%20window%252FNext%20section=PgDown Ctrl+F8\n"
                              "Settings%252FPreferences...=Ctrl+Alt+P\n"
                              "Text%20area%252FLINEDELETE=Ctrl+Alt+F6\n"
                              "UI%20scaling%252FLarger=Ctrl+F7\n\n"
                              "[custom-texts]\n"
                              "1\\id=dash\n1\\text=-\n2\\id=mine\n2\\text=Kind regards\nsize=2\n";
    QByteArray file = before;  // as the file writes the signs in a key
    file.replace("%20", "%2520");
    write("home/.config/chrono-text/chrono-text.conf", file);
    start();
    for (int round = 0; round < 2; ++round) {
        QCOMPARE(keys(save), QList<QKeySequence>({key("Ctrl+S"), key("F9")}));
        QCOMPARE(keys(next), QList<QKeySequence>({key("PgDown"), key("Ctrl+F8")}));
        QCOMPARE(keys("Settings/Preferences..."), QList<QKeySequence>({key("Ctrl+Alt+P")}));
        QCOMPARE(keys("Text area/LINEDELETE"), QList<QKeySequence>({key("Ctrl+Alt+F6")}));
        QCOMPARE(keys("UI scaling/Larger"), QList<QKeySequence>({key("Ctrl+F7")}));
        QCOMPARE(keys("Custom text/mine"), QList<QKeySequence>({key("Ctrl+Alt+F7")}));
        QVERIFY(keys("Custom text/dash").isEmpty());
        QCOMPARE(m_window->customTexts()->text("mine"), QString("Kind regards"));
        QCOMPARE(m_window->customTexts()->all().size(), 2);
        const CShortcutsWindow *window = shortcuts();
        QCOMPARE(page("File")->shownKeys(save), QStringList({"Ctrl+S", "F9"}));
        QCOMPARE(page("Custom")->shownKeys("Custom text/mine"), QStringList({"Ctrl+Alt+F7"}));
        QVERIFY(!window->hasChanges());
        // A change of another key, kept: the rest stays.
        if (round == 0)
            page("File")->assign("File/New", key("Ctrl+Alt+F5"));
        QCOMPARE(window->hasChanges(), round == 0);
        window->okButton()->click();
        QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
        start();
    }
    QCOMPARE(keys("File/New"), QList<QKeySequence>({key("Ctrl+N"), key("Ctrl+Alt+F5")}));
}

void TestShortcutsWindow::itOpensAtTheLastPage()
{
    start();
    const auto shown = [this] { return shortcuts()->section(shortcuts()->currentSection())->title(); };
    QCOMPARE(shown(), QString("File"));
    for (const QString &title : {QString("View"), QString("Custom"), QString("Text area")}) {
        CShortcutsWindow *window = shortcuts();
        window->setCurrentSection(static_cast<int>(rows(window).indexOf(title)));
        window->close();
        QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
        QCOMPARE(shown(), title);
    }
    // Not the empty page of a search without a match, and the window has its size again.
    CShortcutsWindow *window = shortcuts();
    window->resize(780, 560);
    window->searchField()->setText("qqq");
    QCOMPARE(window->currentSection(), -1);
    window->close();
    start();
    QCOMPARE(shown(), QString("Text area"));
    QTRY_COMPARE(shortcuts()->size(), QSize(780, 560));
}

void TestShortcutsWindow::eachWindowFindsItsOwn()
{
    start();
    m_window->customTexts()->set({"mine", "Kind regards"});
    CShortcutsWindow *window = shortcuts();
    m_preferences->open();
    const CSettingsWindow *settings = m_preferences->window();
    for (const QString &words : {QString("Duplicate the selection"), QString("Ctrl+Shift+Z"), QString("kind regards"), QString("Toggle Bookmark")}) {
        window->searchField()->setText(words);
        settings->searchField()->setText(words);
        QVERIFY2(!rows(window).isEmpty(), qPrintable(words));
        QVERIFY2(rows(settings).isEmpty(), qPrintable(words));
    }
    QCOMPARE(window->searchField()->text(), QString("Toggle Bookmark"));
    for (const QString &words : {QString("currency"), QString("Zenburn")}) {
        window->searchField()->setText(words);
        settings->searchField()->setText(words);
        QVERIFY(rows(window).isEmpty());
        QVERIFY(!rows(settings).isEmpty());
    }
}

void TestShortcutsWindow::aKeyCountsInBothWindows()
{
    start();
    CShortcutsWindow *window = shortcuts();
    m_preferences->open();
    CSettingsWindow *settings = m_preferences->window();
    window->setCurrentSection(0);
    settings->setCurrentSection(0);
    QCOMPARE(page("Settings")->groupHeading(1)->text(), QString("Settings windows"));
    page("Settings")->assign(next, key("Ctrl+F8"));
    QVERIFY(QTest::qWaitForWindowExposed(window) && QTest::qWaitForWindowExposed(settings));
    QCoreApplication::processEvents();
    for (CSettingsWindow *each : {static_cast<CSettingsWindow *>(window), settings}) {
        each->activateWindow();
        QTRY_COMPARE(QApplication::activeWindow(), each);
        QTest::keyClick(each->sectionList(), Qt::Key_F8, Qt::ControlModifier);
        QCOMPARE(each->currentSection(), 1);
        QTest::keyClick(each->sectionList(), Qt::Key_F, Qt::ControlModifier);
        QVERIFY2(each->focusWidget() == each->searchField(), qPrintable(each->windowTitle()));
    }
    page("Settings")->revert();
    QTest::keyClick(settings->sectionList(), Qt::Key_F8, Qt::ControlModifier);
    QCOMPARE(settings->currentSection(), 1);
}

void TestShortcutsWindow::theScalingKeysWorkThere()
{
    start();
    CShortcutsWindow *window = shortcuts();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QTest::keyClick(window->sectionList(), Qt::Key_Minus, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(programScale(), 95);
    QCOMPARE(m_settings->value("appearance/scale").toInt(), 95);
    QVERIFY(!window->hasChanges());
    page("Other")->assign("UI scaling/Larger", key("Ctrl+F7"));
    QTest::keyClick(window->sectionList(), Qt::Key_F7, Qt::ControlModifier);
    QCOMPARE(programScale(), 100);
    page("Other")->revert();
}

void TestShortcutsWindow::eachWindowSavesAndAsksForItself()
{
    start();
    CShortcutsWindow *window = shortcuts();
    m_preferences->open();
    CSettingsWindow *settings = m_preferences->window();
    page("File")->assign(save, key("F9"));
    QVERIFY(window->applyButton()->isEnabled());
    QVERIFY(!settings->applyButton()->isEnabled());
    settings->okButton()->click();
    QTRY_VERIFY(m_preferences->window() == nullptr);
    QVERIFY(window->hasChanges());
    QVERIFY(!m_settings->contains("keyboard-shortcuts/File%2FSave"));
    QStringList seen;
    answer("Cancel", seen);
    window->close();
    QCOMPARE(seen, QStringList({"Save the changes you made in Keyboard Shortcuts?"}));
    QVERIFY(window->isVisible());
    QCOMPARE(keys(save).size(), 2);
    answer("Discard", seen);
    window->close();
    QCOMPARE(keys(save), QList<QKeySequence>({key("Ctrl+S")}));
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    window = shortcuts();
    page("File")->assign(save, key("F9"));
    answer("Save", seen);
    window->close();
    QCOMPARE(m_settings->value("keyboard-shortcuts/File%2FSave").toString(), QString("Ctrl+S F9"));
}

void TestShortcutsWindow::leavingTheProgramAsksForBoth()
{
    start();
    shortcuts();
    page("File")->assign(save, key("F9"));
    QStringList seen;
    answer("Cancel", seen);
    QVERIFY(!m_window->close());
    QCOMPARE(seen, QStringList({"Save the changes you made in Keyboard Shortcuts?"}));
    QVERIFY(m_window->isVisible());
    answer("Save", seen);
    QVERIFY(m_window->close());
    QCOMPARE(m_settings->value("keyboard-shortcuts/File%2FSave").toString(), QString("Ctrl+S F9"));
}

// The file of Preferences still holds the shortcuts.
void TestShortcutsWindow::anImportInPreferences()
{
    start();
    const auto open = [this] {
        m_preferences->open();
        m_preferences->window()->setFileDialogs({[this](QWidget *, const QString &) { return at("a.json"); }, [this](QWidget *, const QString &) { return at("a.json"); }});
        return m_preferences->window();
    };
    m_window->keyboardCommands().setKeys({{save, {key("F9")}}});
    m_window->customTexts()->set({"mine", "Kind regards"});
    open()->exportButton()->click();
    QVERIFY(read("a.json").contains("Kind regards"));
    m_window->keyboardCommands().setKeys({{save, {key("F10")}}});
    m_window->customTexts()->remove("mine");
    m_window->keyboardCommands().saveKeys();
    // Open with a change: it is asked about, and nothing happens on Cancel.
    shortcuts();
    page("File")->assign("File/New", key("F9"));
    QStringList seen;
    answer("Cancel", seen);
    open()->importButton()->click();
    QCOMPARE(seen, QStringList({"Save the changes you made in Keyboard Shortcuts?"}));
    QCOMPARE(keys(save), QList<QKeySequence>({key("F10")}));
    answer("Discard", seen);
    open()->importButton()->click();
    QCOMPARE(keys(save), QList<QKeySequence>({key("F9")}));
    QCOMPARE(m_window->customTexts()->text("mine"), QString("Kind regards"));
    QVERIFY(m_preferences->window()->hasChanges());
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    // The window doesn't open on what isn't saved.
    answer("Cancel", seen);
    m_preferences->openShortcuts();
    QCOMPARE(seen.last(), QString("You imported settings that are not saved yet. Save them before Keyboard Shortcuts opens?"));
    QVERIFY(m_preferences->shortcutsWindow() == nullptr);
    answer("Discard", seen);
    m_preferences->window()->close();
    QCOMPARE(keys(save), QList<QKeySequence>({key("F10")}));
    QVERIFY(m_window->customTexts()->text("mine").isEmpty());
    QTRY_VERIFY(m_preferences->window() == nullptr);
    open()->importButton()->click();
    answer("Save", seen);
    m_preferences->openShortcuts();
    QVERIFY(m_preferences->shortcutsWindow() != nullptr && !m_preferences->shortcutsWindow()->hasChanges());
    QCOMPARE(m_settings->value("keyboard-shortcuts/File%2FSave").toString(), QString("F9"));
}

// Then the keys belong to the window Keyboard Shortcuts alone: neither Cancel nor Apply in Preferences touches them.
void TestShortcutsWindow::anImportOfTheSameShortcuts()
{
    start();
    m_preferences->open();
    CSettingsWindow *settings = m_preferences->window();
    settings->setFileDialogs({[this](QWidget *, const QString &) { return at("a.json"); }, [this](QWidget *, const QString &) { return at("a.json"); }});
    settings->exportButton()->click();
    m_appearance->setTheme(Theme::Dark);  // so that the import changes something else
    settings->apply();
    settings->importButton()->click();
    QCOMPARE(m_appearance->theme(), Theme::Light);
    QVERIFY(settings->hasChanges());
    shortcuts();
    page("File")->assign(save, key("F9"));
    QStringList seen;
    answer("Discard", seen);
    settings->close();
    QCOMPARE(seen, QStringList({"Save the changes you made in Settings?"}));
    QCOMPARE(m_appearance->theme(), Theme::Dark);
    QCOMPARE(keys(save), QList<QKeySequence>({key("Ctrl+S"), key("F9")}));
    QVERIFY(m_preferences->shortcutsWindow()->hasChanges());
    QVERIFY(!m_settings->contains("keyboard-shortcuts/File%2FSave"));
    m_preferences->shortcutsWindow()->closeWithoutAsking();
}

void TestShortcutsWindow::aFactoryResetAsksFirst()
{
    start();
    shortcuts();
    page("File")->assign(save, key("F9"));
    QStringList seen;
    answer("Cancel", seen);
    m_preferences->factoryReset();
    QCOMPARE(seen, QStringList({"Save the changes you made in Keyboard Shortcuts?"}));
    QVERIFY(m_window->isVisible() && m_preferences->shortcutsWindow()->hasChanges());
    m_preferences->shortcutsWindow()->closeWithoutAsking();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestShortcutsWindow test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_shortcuts_window.moc"
