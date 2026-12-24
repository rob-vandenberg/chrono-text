// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the translations into the 12 languages.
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

#include "custom_texts/custom_text_dialog.h"
#include "documents/column_editor.h"
#include "files_on_disk/rename_window.h"
#include "keyboard_commands.h"
#include "language_switch.h"
#include "macros/edit_macros_window.h"
#include "macros/macros.h"
#include "macros/replace_texts_window.h"
#include "macros/run_macro_window.h"
#include "macros/save_macro_window.h"
#include "search/character_range_window.h"
#include "search/find_window.h"
#include "search/go_to_window.h"
#include "tabs/tab_commands.h"
#include "theme_editor_fixture.h"

#include <QDir>
#include <QGroupBox>
#include <QMenu>
#include <QMenuBar>
#include <QRegularExpression>

// --- Version ------------------------------------------------------------
// test_translations.cpp 1.3.176

// --- Version history ----------------------------------------------------
// v1.3.176: Initial release

namespace {

const QStringList translated{"da", "de", "en_GB", "es", "fr", "it", "nl", "nb", "pt_PT", "fi", "sv", "ja"};

struct Entry {
    QString context;
    QString source;
    QString translation;
};

// The text of one keyword of a .po entry: its quoted lines joined.
QString joined(const QStringList &lines, qsizetype &index, qsizetype keyword)
{
    QString text = lines.at(index).mid(keyword + 1);
    text = text.mid(1, text.size() - 2);
    while (index + 1 < lines.size() && lines.at(index + 1).startsWith('"')) {
        ++index;
        text += lines.at(index).mid(1, lines.at(index).size() - 2);
    }
    return text;
}

QList<Entry> entriesOf(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    const QStringList lines = QString::fromUtf8(file.readAll()).split('\n');
    QList<Entry> entries;
    Entry entry;
    for (qsizetype index = 0; index < lines.size(); ++index) {
        const QString &line = lines.at(index);
        if (line.startsWith("msgctxt "))
            entry.context = joined(lines, index, 7);
        else if (line.startsWith("msgid "))
            entry.source = joined(lines, index, 5);
        else if (line.startsWith("msgstr ")) {
            entry.translation = joined(lines, index, 6);
            if (!entry.source.isEmpty())  // not the header
                entries.append(entry);
            entry = Entry();
        }
    }
    return entries;
}

// What a translation keeps: the places of names and numbers, the ends of lines, the tabs, and each "&" that is shown.
QStringList keptParts(const QString &text)
{
    static const QRegularExpression part("%\\d|\\$\\(\\w+\\)|\\\\n|\\\\t|&&");
    QStringList found;
    for (const QRegularExpressionMatch &match : part.globalMatch(text))
        found.append(match.captured());
    found.sort();
    return found;
}

// The texts of a menu, and below it those of its submenus, whose letters are the same.
void collectDoubles(const QString &place, const QList<QAction *> &actions, QStringList &doubles)
{
    QHash<QString, QString> letters;
    for (QAction *action : actions) {
        const QString letter = QKeySequence::mnemonic(action->text()).toString();
        if (!letter.isEmpty()) {
            if (letters.contains(letter))
                doubles.append(QString("%1: \"%2\" and \"%3\"").arg(place, letters.value(letter), action->text()));
            letters.insert(letter, action->text());
        }
        if (action->menu() != nullptr) {
            emit action->menu()->aboutToShow();
            collectDoubles(place + " > " + withoutLetter(action->text()), action->menu()->actions(), doubles);
        }
    }
}

// The same for what a window shows.
void collectDoubles(const QWidget &window, QStringList &doubles)
{
    QHash<QString, QString> letters;
    const auto take = [&](const QString &text) {
        const QString letter = QKeySequence::mnemonic(text).toString();
        if (letter.isEmpty())
            return;
        if (letters.contains(letter))
            doubles.append(QString("%1: \"%2\" and \"%3\"").arg(window.windowTitle(), letters.value(letter), text));
        letters.insert(letter, text);
    };
    for (const QWidget *each : window.findChildren<QWidget *>()) {
        if (!each->isVisibleTo(&window))
            continue;
        if (const auto *label = qobject_cast<const QLabel *>(each); label != nullptr && label->buddy() != nullptr)
            take(label->text());
        else if (const auto *button = qobject_cast<const QAbstractButton *>(each); button != nullptr)
            take(button->text());
        else if (const auto *box = qobject_cast<const QGroupBox *>(each); box != nullptr)
            take(box->title());
    }
}

} // namespace

class TestTranslations : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void cleanup();

    void everyTextIsTranslated_data() { eachLanguage(); }
    void everyTextIsTranslated();
    void everyCatalogIsCarried_data() { eachLanguage(); }
    void everyCatalogIsCarried();
    void noMenuHasALetterTwice_data() { eachLanguage(); }
    void noMenuHasALetterTwice();
    void noWindowHasALetterTwice_data() { eachLanguage(); }
    void noWindowHasALetterTwice();
    void theLetterOfAMenuIsLeftOut();

private:
    static void eachLanguage();
};

void TestTranslations::eachLanguage()
{
    QTest::addColumn<QString>("language");
    for (const QString &language : translated)
        QTest::newRow(qPrintable(language)) << language;
}

void TestTranslations::cleanup()
{
    ::showLanguage("en_US");
    if (m_window != nullptr)
        finish();
}

void TestTranslations::everyTextIsTranslated()
{
    QFETCH(const QString, language);
    const QDir folder(CHRONO_TEXT_SOURCE_DIR "/translations");
    const QList<Entry> all = entriesOf(folder.filePath("chrono-text.pot"));
    const QList<Entry> entries = entriesOf(folder.filePath("chrono-text_" + language + ".po"));
    QVERIFY(!all.isEmpty());
    QCOMPARE(entries.size(), all.size());
    for (qsizetype index = 0; index < all.size(); ++index) {
        const Entry &entry = entries.at(index);
        const QString where = entry.context + ' ' + entry.source.left(60) + " => " + entry.translation;
        QCOMPARE(entry.context + entry.source, all.at(index).context + all.at(index).source);
        QVERIFY2(!entry.translation.isEmpty(), qPrintable(where));
        QVERIFY2(keptParts(entry.translation) == keptParts(entry.source), qPrintable(where));
    }
}

void TestTranslations::everyCatalogIsCarried()
{
    QFETCH(const QString, language);
    QVERIFY(isLanguageCarried(language));
    QVERIFY(QFile::exists(":/i18n/chrono-cpp-library_" + language + ".qm"));
    ::showLanguage(language);
    if (!language.startsWith("en")) {
        QVERIFY(QFile::exists(":/i18n/qtbase_" + language + ".qm"));
        // One of the program, one of the library and one of Qt.
        QVERIFY(QCoreApplication::translate("Menu", "&Search") != "&Search");
        QVERIFY(QCoreApplication::translate("CPreferencesWindow", "%1 - Preferences") != "%1 - Preferences");
        QVERIFY(QCoreApplication::translate("QPlatformTheme", "Cancel") != "Cancel");
    }
}

void TestTranslations::noMenuHasALetterTwice()
{
    QFETCH(const QString, language);
    if (language == "en_GB")
        return;  // the letters of US English, where the person knows them
    start();
    ::showLanguage(language);
    QCoreApplication::processEvents();  // every window is told
    QStringList doubles;
    collectDoubles("the menu bar", m_window->menuBar()->actions(), doubles);
    m_window->tabCommands()->openMenu({});
    auto *menu = m_window->findChild<QMenu *>("tab-menu");
    QVERIFY(menu != nullptr);
    collectDoubles("the menu of a tab", menu->actions(), doubles);
    menu->close();
    QVERIFY2(doubles.isEmpty(), qPrintable(doubles.join('\n')));
}

void TestTranslations::noWindowHasALetterTwice()
{
    QFETCH(const QString, language);
    if (language == "en_GB")
        return;
    start();
    ::showLanguage(language);
    QCoreApplication::processEvents();
    MainWindow *main = m_window.get();
    const auto none = [](const QString &) { return QString(); };
    const auto text = [this] { return area(); };
    QStringList doubles;
    FindWindow find({}, {}, main);
    for (const FindWindow::Tab tab : {FindWindow::Tab::Find, FindWindow::Tab::Replace, FindWindow::Tab::Files, FindWindow::Tab::Mark}) {
        find.showTab(tab);
        collectDoubles(find, doubles);
    }
    MacroStep typed;
    typed.text = "a";
    main->keyboardCommands().macros()->setAll({{.id = "1", .name = "One", .submenu = {}, .steps = {typed}}});
    EditMacrosWindow macros(main->keyboardCommands(), nullptr, main);
    macros.show();
    collectDoubles(macros, doubles);
    const CustomTextDialog custom(main->keyboardCommands(), {}, "text", CRegionalFormats(QLocale::c()), main);
    const GoToWindow goTo(area(), CRegionalFormats(QLocale::c()), main);
    const CharacterRangeWindow range(text, nullptr, main);
    const ColumnEditor column(nullptr, text, main);
    const RunMacroWindow run(*main->keyboardCommands().macros(), nullptr, main);
    const SaveMacroWindow save(main->keyboardCommands(), KeyboardCommands::macroCommand(Macros::newId()), main);
    const ReplaceTextsWindow replace({}, main);
    const RenameWindow rename("a.txt", 1, none, none, main);
    for (const QWidget *each : std::initializer_list<const QWidget *>{&custom, &goTo, &range, &column, &run, &save, &replace, &rename})
        collectDoubles(*each, doubles);
    QVERIFY2(doubles.isEmpty(), qPrintable(doubles.join('\n')));
}

void TestTranslations::theLetterOfAMenuIsLeftOut()
{
    QCOMPARE(withoutLetter("Save &As..."), QString("Save As..."));
    QCOMPARE(withoutLetter("開く(&O)..."), QString("開く..."));
    QCOMPARE(withoutLetter("Case && Whole &Word"), QString("Case & Whole Word"));
}

QTEST_MAIN(TestTranslations)
#include "test_translations.moc"
