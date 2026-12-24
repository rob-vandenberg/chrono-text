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
#include "chrono/dialog/c_window_blocker.h"
#include "application_setup.h"
#include "chrono/dialog/c_dialog_box.h"
#include "dialog_boxes.h"
#include "custom_texts/custom_text_dialog.h"
#include "custom_texts/custom_text_inserter.h"
#include "custom_texts/custom_text_list.h"
#include "custom_texts/custom_texts.h"
#include "custom_texts/text_words.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/regional_formats/c_regional_formats.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_custom_texts.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.167: The long date of Regional Formats
// v1.2.156: The boxes are a CDialogBox
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.111: The question about a key in use is a window of its own
// v0.2.109: Restore Defaults asks nothing about keys
// v0.2.106: Delete All Settings names the macros
// v0.2.103: The window that asks for the key has OK
// v0.2.96: The shortcuts have a window of their own
// v0.1.64: Delete All Settings names more of what goes
// v0.1.59: The factory reset names the themes
// v0.1.53: The delete button at the left, Add Shortcut
// v0.1.52: Initial release

using namespace chrono_text;

namespace {

const QString warningId = QStringLiteral("Custom text/warning");
const QString dashId = QStringLiteral("Custom text/dash");
const QString dateId = QStringLiteral("Custom text/date");

QKeySequence key(const char *text)
{
    return QKeySequence(QString::fromLatin1(text), QKeySequence::PortableText);
}

// Runs `answers` one after the other, each in the next window that asks something and that none of them had yet.
void answer(QObject *context, QList<std::function<void(QWidget *)>> answers, const QList<QWidget *> &before = {})
{
    QTimer::singleShot(0, context, [context, answers, before]() mutable {
        QWidget *open = CWindowBlocker::current();
        if (open == nullptr || before.contains(open)) {
            answer(context, answers, before);  // the window is still coming
            return;
        }
        const auto first = answers.takeFirst();
        if (!answers.isEmpty())
            answer(context, answers, before + QList<QWidget *>{open});
        first(open);
        if (QTest::currentTestFailed()) {
            while (auto *left = qobject_cast<QDialog *>(CWindowBlocker::current()))
                left->reject();  // a failure leaves no window waiting
        }
    });
}

void clickButton(QWidget *window, const QString &text)
{
    for (QPushButton *button : window->findChildren<QPushButton *>()) {
        if (button->text().remove('&') == text && button->isEnabled()) {
            button->click();
            return;
        }
    }
    QFAIL(qPrintable("no button " + text));
}

} // namespace

class TestCustomTexts : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theThreeFirstTexts();
    void everyWordIsFilledIn();
    void otherWordsStay_data();
    void otherWordsStay();
    void whatComesInIsNotReadAgain();
    void theFirstCursorCounts();
    void theDatesFollowRegionalFormats();
    void aNewFileAndASavedOne();
    void theNameIsTheStart_data();
    void theNameIsTheStart();

    void aKeyPutsTheTextIn();
    void theSelectionIsReplacedOrUsed();
    void eachCaretGetsItsOwn();
    void eachRowOfAColumnGetsItsOwn();
    void theLineEndsOfTheFile_data();
    void theLineEndsOfTheFile();
    void anEncodingWithoutTheCharacter();
    void aReadOnlyFile();

    void theMenuFollowsTheTexts();
    void theListAtTheCaret();

    void theWindowMakesAText();
    void theWindowChangesAText();
    void cancelOfTheWindowChangesNothing();
    void theKeysOfTheWindow();
    void aWordByClickAndKeyboard();
    void aKeyInUseIsAsked();
    void theDeleteButtonStandsFirst();

    void discardBringsBackEveryText();
    void restoreDefaultsKeepsTheOwnTexts();
    void restoreDefaultsTakesWhatADefaultNeeds();
    void everythingIsKeptForTheNextStart();
    void withoutAnyTextThePageStays();
    void theSearchFindsAText();
    void theWarningOfTheFactoryReset();

private:
    void startProgram();
    void endProgram();
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    QByteArray text() const { return document()->bytes(); }
    void setText(const QByteArray &text) { document()->setTextFromFile(text); }
    // Adds a text and gives its command.
    QString add(const QString &text, const QKeySequence &key = {});
    void insert(const QString &command) { m_window->customTextInserter()->insert(command.section('/', 1)); }
    QAction *action(const QString &command) const { return m_window->customTexts()->action(command.section('/', 1)); }
    CKeyboardShortcutsSection *page();
    KeyboardCommands &commands() const { return m_window->keyboardCommands(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestCustomTexts::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestCustomTexts::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestCustomTexts::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestCustomTexts::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    m_window->activateWindow();
    area()->setFocus();
}

void TestCustomTexts::endProgram()
{
    if (m_preferences != nullptr && m_preferences->shortcutsWindow() != nullptr)
        m_preferences->shortcutsWindow()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
}

QString TestCustomTexts::add(const QString &text, const QKeySequence &key)
{
    const QString id = CustomTexts::newId();
    m_window->customTexts()->set({id, text});
    const QString command = "Custom text/" + id;
    if (!key.isEmpty())
        commands().setKeys({{command, {key}}});
    return command;
}

CKeyboardShortcutsSection *TestCustomTexts::page()
{
    m_preferences->openShortcuts();
    CSettingsWindow *window = m_preferences->shortcutsWindow();
    const int last = window->sectionCount() - 1;
    window->setCurrentSection(last);
    return qobject_cast<CKeyboardShortcutsSection *>(window->section(last));
}

void TestCustomTexts::theThreeFirstTexts()
{
    const QList<CustomText> &all = m_window->customTexts()->all();
    QCOMPARE(all.size(), 3);
    QCOMPARE(all[0].text, QString(QChar(0x26a0)));
    QCOMPARE(all[1].text, QString(QChar(0x2014)));
    QCOMPARE(all[2].text, QString("%date%"));
    QCOMPARE(commands().keys(warningId), {key("Ctrl+Alt+W")});
    QCOMPARE(commands().keys(dashId), {key("Ctrl+Alt+M")});
    QCOMPARE(commands().keys(dateId), {key("Ctrl+Alt+D")});
    CKeyboardShortcutsSection *custom = page();
    QCOMPARE(custom->title(), QString("Custom"));
    QCOMPARE(custom->changeButton(dateId)->text(), QString("%date%"));
    QVERIFY(custom->addRowButton()->isVisible());
    QCOMPARE(custom->addRowButton()->text(), QString("Add Shortcut"));
}

void TestCustomTexts::everyWordIsFilledIn()
{
    const text_words::Values values{"DATE", "LONG", "DAY", "TIME", "FILE", "FOLDER", "PATH"};
    const text_words::Filled filled =
        text_words::fill("%date%|%date_long%|%weekday%|%time%|%filename%|%folder%|%path%|<selection>|<selection>|<cursor>|", values, "sel");
    QCOMPARE(filled.text, QByteArray("DATE|LONG|DAY|TIME|FILE|FOLDER|PATH|sel|sel||"));
    QCOMPARE(filled.cursor, filled.text.size() - 1);
}

void TestCustomTexts::otherWordsStay_data()
{
    QTest::addColumn<QByteArray>("typed");
    for (const char *typed : {"100%", "%other%", "<b>", "%Date%", "%date", "< cursor>", "%%", "50% date%", "<", "%"})
        QTest::newRow(typed) << QByteArray(typed);
}

void TestCustomTexts::otherWordsStay()
{
    QFETCH(QByteArray, typed);
    const text_words::Filled filled = text_words::fill(typed, {"DATE", "", "", "", "", "", ""}, "sel");
    QCOMPARE(filled.text, typed);
    QCOMPARE(filled.cursor, typed.size());
}

void TestCustomTexts::whatComesInIsNotReadAgain()
{
    const text_words::Values values{"", "", "", "", "%date%<cursor>.txt", "", ""};
    const text_words::Filled filled = text_words::fill("%filename% <selection>", values, "<cursor>%path%<selection>");
    QCOMPARE(filled.text, QByteArray("%date%<cursor>.txt <cursor>%path%<selection>"));
    QCOMPARE(filled.cursor, filled.text.size());
    // Two words beside each other, of which the characters between make a third.
    QCOMPARE(text_words::fill("%date%time%", {"D", "", "", "T", "", "", ""}, "").text, QByteArray("Dtime%"));
}

void TestCustomTexts::theFirstCursorCounts()
{
    const text_words::Filled filled = text_words::fill("a<cursor>b<cursor>c", {}, "");
    QCOMPARE(filled.text, QByteArray("abc"));
    QCOMPARE(filled.cursor, qsizetype(1));
}

void TestCustomTexts::theDatesFollowRegionalFormats()
{
    // The names in the language of the program.
    const auto back = qScopeGuard([] { CRegionalFormats::setProgramLanguage(QString()); });
    CRegionalFormats::setProgramLanguage("en_US");
    const QDateTime now(QDate(2026, 12, 16), QTime(9, 5));
    CRegionalFormats formats;
    QCOMPARE(text_words::valuesFor(*document(), now, formats).longDate, formats.longDate(now.date()).toUtf8());
    formats.setFollowsSystem(CRegionalFormats::Group::Date, false);
    CRegionalFormats::Values own = formats.values();
    own.dateOrder = CRegionalFormats::DateOrder::MonthDayYear;
    own.longDateFormat = "dddd d mmmm yyyy";
    formats.setValues(own);
    const text_words::Values values = text_words::valuesFor(*document(), now, formats);
    QCOMPARE(values.longDate, QByteArray("Wednesday 16 December 2026"));
    QCOMPARE(text_words::help(text_words::Word::LongDate, formats),
             QString("Today's long date, in the format set in Regional Formats, such as Wednesday 16 December 2026"));
    QCOMPARE(values.weekday, QByteArray("Wednesday"));
    QCOMPARE(values.date, formats.date(now.date()).toUtf8());
    QCOMPARE(values.time, formats.time(now.time()).toUtf8());
}

void TestCustomTexts::aNewFileAndASavedOne()
{
    const QString command = add("%filename%|%folder%|%path%");
    insert(command);
    QCOMPARE(text(), QByteArray("new 1||new 1"));
    setText("");
    document()->setPath("/some where/notes.txt");
    insert(command);
    QCOMPARE(text(), shownPath("notes.txt|/some where|/some where/notes.txt").toUtf8());
}

void TestCustomTexts::theNameIsTheStart_data()
{
    QTest::addColumn<QString>("typed");
    QTest::addColumn<QString>("name");
    QTest::newRow("one line") << "hello" << "hello";
    QTest::newRow("empty lines at the end") << "hello\n\n" << "hello";
    QTest::newRow("more lines") << "hello\nthere" << "hello...";
    QTest::newRow("tabs") << "\ta\tb" << "a b";
    QTest::newRow("starts empty") << "\nhello" << "hello";
    QTest::newRow("long") << QString(60, 'x') << QString(40, 'x') + "...";
    QTest::newRow("only blanks") << " \n\t" << "...";
}

void TestCustomTexts::theNameIsTheStart()
{
    QFETCH(QString, typed);
    QFETCH(QString, name);
    QCOMPARE(CustomTexts::name(typed), name);
}

void TestCustomTexts::aKeyPutsTheTextIn()
{
    setText("ab");
    area()->send(SCI_GOTOPOS, 1);
    QTest::keyClick(area(), Qt::Key_M, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(text(), QByteArray("a\u2014b"));
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), 4);
    area()->send(SCI_UNDO);
    QCOMPARE(text(), QByteArray("ab"));
    QVERIFY(!area()->send(SCI_CANUNDO));
}

void TestCustomTexts::theSelectionIsReplacedOrUsed()
{
    setText("one two three");
    area()->send(SCI_SETSEL, 4, 7);
    insert(add("X"));
    QCOMPARE(text(), QByteArray("one X three"));
    area()->send(SCI_UNDO);
    area()->send(SCI_SETSEL, 7, 4);
    insert(add("<b><selection><cursor></b>"));
    QCOMPARE(text(), QByteArray("one <b>two</b> three"));
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), 10);
    QVERIFY(area()->send(SCI_GETSELECTIONEMPTY));
    area()->send(SCI_UNDO);
    QCOMPARE(text(), QByteArray("one two three"));
    area()->send(SCI_GOTOPOS, 0);
    insert(add("(<selection>)"));
    QCOMPARE(text(), QByteArray("()one two three"));
}

void TestCustomTexts::eachCaretGetsItsOwn()
{
    setText("aa bb cc");
    area()->send(SCI_SETSELECTION, 2, 0);
    area()->send(SCI_ADDSELECTION, 8, 6);
    area()->send(SCI_ADDSELECTION, 4, 4);
    insert(add("[<selection><cursor>]"));
    QCOMPARE(text(), QByteArray("[aa] b[]b [cc]"));
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
    QCOMPARE(area()->send(SCI_GETSELECTIONNCARET, 0), 3);
    QCOMPARE(area()->send(SCI_GETSELECTIONNCARET, 1), 13);
    QCOMPARE(area()->send(SCI_GETSELECTIONNCARET, 2), 7);
    area()->send(SCI_UNDO);
    QCOMPARE(text(), QByteArray("aa bb cc"));
}

void TestCustomTexts::eachRowOfAColumnGetsItsOwn()
{
    setText("abcd\nx\nefgh");
    area()->send(SCI_SETRECTANGULARSELECTIONANCHOR, 2);
    area()->send(SCI_SETRECTANGULARSELECTIONCARET, 10);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
    insert(add("<<selection>>"));
    QCOMPARE(text(), QByteArray("ab<c>d\nx <>\nef<g>h"));
    area()->send(SCI_UNDO);
    QCOMPARE(text(), QByteArray("abcd\nx\nefgh"));
}

void TestCustomTexts::theLineEndsOfTheFile_data()
{
    QTest::addColumn<QByteArray>("end");
    QTest::newRow("Windows") << QByteArray("\r\n");
    QTest::newRow("Unix") << QByteArray("\n");
    QTest::newRow("Macintosh") << QByteArray("\r");
}

void TestCustomTexts::theLineEndsOfTheFile()
{
    QFETCH(QByteArray, end);
    setText("first" + end);
    area()->send(SCI_DOCUMENTEND);
    insert(add("a\n\tb<cursor>\n\n"));
    QCOMPARE(text(), "first" + end + "a" + end + "\tb" + end + end);
    QCOMPARE(area()->send(SCI_LINEFROMPOSITION, area()->send(SCI_GETCURRENTPOS)), 2);
}

void TestCustomTexts::anEncodingWithoutTheCharacter()
{
    setText("ab");
    document()->setEncoding("ANSI");
    area()->send(SCI_SETSEL, 0, 1);
    insert(add(QString::fromUtf8("a\u2014\u26a0")));
    QCOMPARE(text(), QByteArray("ab"));
    const auto labels = m_window->statusBar()->findChildren<QLabel *>();
    const QString message = QString::fromUtf8("Can't insert this text: the encoding ANSI doesn't have the character \"\u26a0\".");
    QVERIFY(m_window->statusBar()->currentMessage() == message
            || std::any_of(labels.cbegin(), labels.cend(), [&message](const QLabel *label) { return label->text() == message; }));
    insert(dashId);
    QCOMPARE(text(), QByteArray("\u2014b"));
}

void TestCustomTexts::aReadOnlyFile()
{
    area()->send(SCI_SETREADONLY, 1);
    insert(dashId);
    QCOMPARE(text(), QByteArray());
    QAction *listItem = m_window->actionFor(Command::CustomText);
    emit qobject_cast<QMenu *>(listItem->parent())->aboutToShow();
    QVERIFY(!listItem->isEnabled());
    QVERIFY(!action(dashId)->isEnabled());
    area()->send(SCI_SETREADONLY, 0);
    emit qobject_cast<QMenu *>(listItem->parent())->aboutToShow();
    QVERIFY(listItem->isEnabled());
    QVERIFY(action(dashId)->isEnabled());
}

void TestCustomTexts::theMenuFollowsTheTexts()
{
    QAction *listItem = m_window->actionFor(Command::CustomText);
    const auto *menu = qobject_cast<QMenu *>(listItem->parent());
    const auto names = [menu, listItem] {
        QStringList all;
        for (const QAction *item : menu->actions().sliced(menu->actions().indexOf(listItem) + 1))
            all << item->text();
        return all;
    };
    QVERIFY(menu->actions()[menu->actions().indexOf(listItem) - 1]->isSeparator());
    QCOMPARE(listItem->text(), QString("Custom Text..."));
    QVERIFY(listItem->shortcuts().isEmpty() || listItem->shortcut().isEmpty());
    QCOMPARE(names(), QStringList({QString(QChar(0x26a0)), QString(QChar(0x2014)), "%date%"}));
    QCOMPARE(action(dateId)->shortcut(), key("Ctrl+Alt+D"));
    const QString command = add("salt & pepper", key("Ctrl+Alt+F7"));
    QCOMPARE(names().last(), QString("salt && pepper"));
    QCOMPARE(action(command)->shortcut(), key("Ctrl+Alt+F7"));
    m_window->customTexts()->set({command.section('/', 1), "changed"});
    QCOMPARE(names().last(), QString("changed"));
    QCOMPARE(action(command)->shortcut(), key("Ctrl+Alt+F7"));
    m_window->customTexts()->remove("dash");
    QCOMPARE(names(), QStringList({QString(QChar(0x26a0)), "%date%", "changed"}));
    m_window->customTexts()->setAll({});
    QVERIFY(names().isEmpty());
    QVERIFY(!listItem->isEnabled());
}

void TestCustomTexts::theListAtTheCaret()
{
    add("apple");
    add("apricot");
    const auto open = [this] {
        m_window->actionFor(Command::CustomText)->trigger();
        return m_window->customTextInserter()->list();
    };
    QMenu *list = open();
    QVERIFY(list->isVisible());
    QCOMPARE(list->actions().size(), 5);
    QCOMPARE(list->activeAction(), list->actions()[0]);
    QTest::keyClicks(list, "apr");
    QCOMPARE(list->activeAction()->text(), QString("apricot"));
    QTest::keyClick(list, Qt::Key_Up);
    QCOMPARE(list->activeAction()->text(), QString("apple"));
    QTest::keyClick(list, Qt::Key_Return);
    QCOMPARE(text(), QByteArray("apple"));
    list = open();
    QTest::keyClick(list, Qt::Key_Escape);
    QVERIFY(!list->isVisible());
    QCOMPARE(text(), QByteArray("apple"));
    list = open();
    QTest::mouseClick(list, Qt::LeftButton, {}, list->actionGeometry(list->actions()[1]).center());
    QCOMPARE(text(), QByteArray("apple\u2014"));
}

void TestCustomTexts::theWindowMakesAText()
{
    CKeyboardShortcutsSection *custom = page();
    answer(this, {[](QWidget *window) {
        QCOMPARE(window->windowTitle(), QString("Custom text"));
        auto *field = window->findChild<TextField *>("text");
        auto *ok = window->findChild<QPushButton *>("ok");
        QVERIFY(!ok->isEnabled());
        QTest::keyClicks(field, "one");
        QTest::keyClick(field, Qt::Key_Return);
        QTest::keyClick(field, Qt::Key_Tab);
        QTest::keyClicks(field, "two ");
        QTest::keyClick(field, Qt::Key_Return);
        QVERIFY(ok->isEnabled());
        ok->click();
    }});
    custom->addRowButton()->click();
    QCOMPARE(m_window->customTexts()->all().size(), 4);
    const CustomText made = m_window->customTexts()->all().last();
    QCOMPARE(made.text, QString("one\n\ttwo \n"));
    QCOMPARE(custom->changeButton("Custom text/" + made.id)->text(), QString("one..."));
    QVERIFY(custom->changeButton("Custom text/" + made.id)->isVisible());
    QVERIFY(commands().keys("Custom text/" + made.id).isEmpty());
    QVERIFY(custom->hasChanges());
}

void TestCustomTexts::theWindowChangesAText()
{
    const QString command = add("before", key("Ctrl+Alt+F7"));
    CKeyboardShortcutsSection *custom = page();
    answer(this, {[](QWidget *window) {
        auto *field = window->findChild<TextField *>("text");
        QCOMPARE(field->text(), QString("before"));
        field->setPlainText("after");
        window->findChild<QPushButton *>("ok")->click();
    }});
    QTest::keyClick(custom->changeButton(command), Qt::Key_Space);
    QCOMPARE(custom->changeButton(command)->text(), QString("after"));
    QCOMPARE(commands().keys(command), {key("Ctrl+Alt+F7")});
    custom->deleteButton(command)->click();
    QVERIFY(custom->changeButton(command) == nullptr);
    QCOMPARE(m_window->customTexts()->all().size(), 3);
}

void TestCustomTexts::cancelOfTheWindowChangesNothing()
{
    CKeyboardShortcutsSection *custom = page();
    answer(this, {[](QWidget *window) {
                      window->findChild<TextField *>("text")->setPlainText("other");
                      window->findChild<QPushButton *>("addKey")->click();
                      clickButton(window, "Cancel");
                  },
                  [](QWidget *window) {
                      QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier);
                      clickButton(window, "OK");
                  },
                  [](QWidget *window) { clickButton(window, "OK"); }});
    custom->changeButton(dateId)->click();
    QCOMPARE(m_window->customTexts()->text("date"), QString("%date%"));
    QCOMPARE(commands().keys(dateId), {key("Ctrl+Alt+D")});
    QCOMPARE(commands().keys("File/Save"), {key("Ctrl+S")});
    QVERIFY(!custom->hasChanges());
}

void TestCustomTexts::theKeysOfTheWindow()
{
    CKeyboardShortcutsSection *custom = page();
    answer(this, {[](QWidget *window) {
                      clickButton(window, QString(QChar(0x00d7)));
                      window->findChild<QPushButton *>("addKey")->click();
                      window->findChild<QPushButton *>("ok")->click();
                  },
                  [](QWidget *window) {
                      QTest::keyClick(window, Qt::Key_F7, Qt::ControlModifier | Qt::AltModifier);
                      QTest::keyClick(window, Qt::Key_D);
                      clickButton(window, "OK");
                  }});
    custom->changeButton(dateId)->click();
    QCOMPARE(commands().keys(dateId), {key("Ctrl+Alt+F7, D")});  // two keys in a row
    QCOMPARE(action(dateId)->shortcut(), key("Ctrl+Alt+F7, D"));
}

void TestCustomTexts::aWordByClickAndKeyboard()
{
    CKeyboardShortcutsSection *custom = page();
    answer(this, {[](QWidget *window) {
        auto *field = window->findChild<TextField *>("text");
        field->setPlainText("say X now");
        QTextCursor cursor = field->textCursor();
        cursor.setPosition(4);
        cursor.setPosition(5, QTextCursor::KeepAnchor);
        field->setTextCursor(cursor);
        auto *variables = window->findChild<QLabel *>("variables");
        QTest::mouseClick(variables, Qt::LeftButton, {}, QPoint(8, variables->fontMetrics().height() / 2));
        QCOMPARE(field->text(), QString("say %date% now"));
        QVERIFY(window->focusWidget() == field);
        // By the keyboard: Tab goes over the words, and back from the keys to the last of them.
        QCoreApplication::processEvents();  // the windows behind it are done with opening
        window->activateWindow();
        QTRY_VERIFY(window->isActiveWindow());
        variables->setFocus(Qt::TabFocusReason);
        QCOMPARE(variables->selectedText(), QString("%date%"));
        for (int word = 1; word < 7; ++word)
            QTest::keyClick(variables, Qt::Key_Tab);
        QCOMPARE(variables->selectedText(), QString("%path%"));
        QTest::keyClick(variables, Qt::Key_Tab);
        auto *positions = window->findChild<QLabel *>("positions");
        QVERIFY(positions->hasFocus());
        QCOMPARE(positions->selectedText(), QString("<selection>"));
        QTest::keyClick(positions, Qt::Key_Tab);
        QCOMPARE(positions->selectedText(), QString("<cursor>"));
        QTest::keyClick(positions, Qt::Key_Tab);
        auto *addKey = window->findChild<QPushButton *>("addKey");
        QVERIFY(addKey->hasFocus());
        QTest::keyClick(addKey, Qt::Key_Tab);
        QVERIFY(window->findChild<QPushButton *>("ok")->hasFocus());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Backtab, Qt::ShiftModifier);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(positions->selectedText(), QString("<cursor>"));
        QTest::keyClick(positions, Qt::Key_Backtab, Qt::ShiftModifier);
        QTest::keyClick(positions, Qt::Key_Return);
        QCOMPARE(field->text(), QString("say %date%<selection> now"));
        QTest::keyClick(field, Qt::Key_Backtab, Qt::ShiftModifier);
        QVERIFY(window->focusWidget() != field);
        QCOMPARE(field->text(), QString("say %date%<selection> now"));
        window->findChild<QPushButton *>("ok")->click();
    }});
    custom->addRowButton()->click();
    QCOMPARE(m_window->customTexts()->all().last().text, QString("say %date%<selection> now"));
}

void TestCustomTexts::theDeleteButtonStandsFirst()
{
    commands().setKeys({{dateId, {key("Ctrl+Alt+D"), key("Ctrl+Alt+F7")}}});
    CKeyboardShortcutsSection *custom = page();
    QCoreApplication::processEvents();
    const auto place = [custom](const QWidget *each) { return QRect(each->mapTo(custom, QPoint()), each->size()); };
    const QPushButton *remove = custom->deleteButton(dateId);
    const QPushButton *change = custom->changeButton(dateId);
    QVERIFY(place(remove).right() < place(change).left());
    QCOMPARE(place(remove).left(), place(custom->addRowButton()).left());
    QCOMPARE(remove->toolTip(), QString("Delete this text"));
    // Right of the text: the keys, × and +, and nothing after +.
    QWidget *row = remove->parentWidget();
    int last = 0;
    QString lastText;
    for (const QPushButton *each : row->findChildren<QPushButton *>()) {
        if (each != remove)
            QVERIFY(place(each).left() > place(remove).right());
        if (each->isVisible() && place(each).right() > last) {
            last = place(each).right();
            lastText = each->text();
        }
    }
    QCOMPARE(lastText, QString("+"));
    // The trash can is red in light and in dark.
    const QSize size(24, 24);
    for (const Theme theme : {Theme::Light, Theme::Dark}) {
        m_appearance->setTheme(theme);
        QCoreApplication::processEvents();
        const QImage image = custom->deleteButton(dateId)->icon().pixmap(size).toImage();
        QCOMPARE(image.pixelColor(size.width() / 2, 7).name(), QString("#d9302c"));
    }
    m_appearance->setTheme(Theme::Light);
}

void TestCustomTexts::aKeyInUseIsAsked()
{
    CKeyboardShortcutsSection *custom = page();
    QString question;
    answer(this, {[](QWidget *window) {
                      window->findChild<TextField *>("text")->setPlainText("mine");
                      window->findChild<QPushButton *>("addKey")->click();
                      window->findChild<QPushButton *>("ok")->click();
                  },
                  [](QWidget *window) {
                      QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier);
                      clickButton(window, "OK");
                  },
                  [&question](QWidget *window) {
                      question = qobject_cast<CDialogBox *>(window)->text();
                      clickButton(window, "OK");
                  }});
    custom->addRowButton()->click();
    QVERIFY2(question.contains("already been assigned"), qPrintable(question));
    QCOMPARE(commands().keys("Custom text/" + m_window->customTexts()->all().last().id), {key("Ctrl+S")});
    QVERIFY(commands().keys("File/Save").isEmpty());
}

void TestCustomTexts::discardBringsBackEveryText()
{
    const QString own = add("mine", key("Ctrl+Alt+F7"));
    commands().saveKeys();
    const QList<CustomText> before = m_window->customTexts()->all();
    CKeyboardShortcutsSection *custom = page();
    custom->deleteButton(own)->click();
    custom->deleteButton(dashId)->click();
    answer(this, {[](QWidget *window) {
        window->findChild<TextField *>("text")->setPlainText("new");
        window->findChild<QPushButton *>("ok")->click();
    }});
    custom->addRowButton()->click();
    custom->assign(dateId, key("Ctrl+Alt+F8"));
    answer(this, {[](QWidget *window) { clickButton(window, "Discard"); }});
    m_preferences->shortcutsWindow()->cancelButton()->click();
    QCOMPARE(m_window->customTexts()->all(), before);
    QCOMPARE(commands().keys(own), {key("Ctrl+Alt+F7")});
    QCOMPARE(commands().keys(dashId), {key("Ctrl+Alt+M")});
    QCOMPARE(commands().keys(dateId), {key("Ctrl+Alt+D")});
}

void TestCustomTexts::restoreDefaultsKeepsTheOwnTexts()
{
    const QString own = add("mine", key("Ctrl+Alt+F7"));
    CKeyboardShortcutsSection *custom = page();
    custom->deleteButton(warningId)->click();
    m_window->customTexts()->set({"date", "other"});
    commands().setKeys({{dateId, {}}});
    custom->restoreDefaults();
    const QList<CustomText> &all = m_window->customTexts()->all();
    QCOMPARE(all.size(), 4);
    QCOMPARE(all[0].id, QString("warning"));
    QCOMPARE(all[2].text, QString("%date%"));
    QCOMPARE(all[3].text, QString("mine"));
    QCOMPARE(commands().keys(warningId), {key("Ctrl+Alt+W")});
    QCOMPARE(commands().keys(dateId), {key("Ctrl+Alt+D")});
    QCOMPARE(commands().keys(own), {key("Ctrl+Alt+F7")});
}

void TestCustomTexts::restoreDefaultsTakesWhatADefaultNeeds()
{
    const QString own = add("mine", key("Ctrl+Alt+F7"));
    commands().setKeys({{dateId, {}}, {"File/Save", {}}, {own, {key("Ctrl+S"), key("Ctrl+Alt+F7")}}});
    page()->restoreDefaults();
    QCOMPARE(commands().keys(dateId), {key("Ctrl+Alt+D")});
    QCOMPARE(commands().keys("File/Save"), {key("Ctrl+S")});
    QCOMPARE(commands().keys(own), {key("Ctrl+Alt+F7")});
    QVERIFY(!page()->canRestoreDefaults());  // the user's own text is no change
}

void TestCustomTexts::everythingIsKeptForTheNextStart()
{
    const QString typed = QString::fromUtf8("  \ta\u00a0b \\n \"x\", \u26a0 ; %date%\n\n\n");
    const QString first = add(typed, key("Ctrl+Alt+F7"));
    const QString second = add(typed, key("Ctrl+Alt+F8"));
    CKeyboardShortcutsSection *custom = page();
    custom->deleteButton(warningId)->click();
    commands().setKeys({{"File/Save", {key("Ctrl+Alt+M")}}, {dashId, {}}});
    m_preferences->shortcutsWindow()->okButton()->click();
    startProgram();
    const QList<CustomText> &all = m_window->customTexts()->all();
    QCOMPARE(all.size(), 4);
    QCOMPARE(all[0].id, QString("dash"));
    QCOMPARE(all[2].text, typed);
    QCOMPARE(all[3].text, typed);
    QCOMPARE(commands().keys(first), {key("Ctrl+Alt+F7")});
    QCOMPARE(commands().keys(second), {key("Ctrl+Alt+F8")});
    QVERIFY(commands().keys(dashId).isEmpty());
    QCOMPARE(commands().keys("File/Save"), {key("Ctrl+Alt+M")});
}

void TestCustomTexts::withoutAnyTextThePageStays()
{
    CKeyboardShortcutsSection *custom = page();
    for (const QString &id : {warningId, dashId, dateId})
        custom->deleteButton(id)->click();
    QCOMPARE(custom->title(), QString("Custom"));
    QVERIFY(custom->addRowButton()->isVisible());
    m_preferences->shortcutsWindow()->okButton()->click();
    startProgram();
    QVERIFY(m_window->customTexts()->all().isEmpty());
    QCOMPARE(page()->title(), QString("Custom"));
}

void TestCustomTexts::theSearchFindsAText()
{
    add("Kind regards", key("Ctrl+Alt+F7"));
    page();
    CSettingsWindow *window = m_preferences->shortcutsWindow();
    window->setCurrentSection(0);
    const int last = window->sectionCount() - 1;
    for (const char *words : {"kind regards", "Ctrl+Alt+F7", "Add Shortcut"}) {
        window->searchField()->setText(words);
        QTRY_COMPARE(window->currentSection(), last);
        QVERIFY(window->nothingFound()->isHidden());
        window->searchField()->clear();
        window->setCurrentSection(0);
    }
    // The button by its older word too, also when no row is left.
    m_window->customTexts()->setAll({});
    window->searchField()->setText("text");
    QTRY_COMPARE(window->sectionList()->item(window->sectionList()->count() - 1)->text(), QString("Custom"));
}

void TestCustomTexts::theWarningOfTheFactoryReset()
{
    QVERIFY(m_preferences->factoryResetText().contains("Every setting will be deleted, your keyboard shortcuts, custom texts, macros, own keywords and extensions, and your changes to the themes that come with the program included."));
}

QTEST_MAIN(TestCustomTexts)
#include "test_custom_texts.moc"

