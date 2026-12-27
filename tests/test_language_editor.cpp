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


#include "theme_editor_fixture.h"

#include "chrono/import_export/c_import_export.h"
#include "chrono/import_export/c_parts_dialog.h"
#include "documents/language_menu.h"
#include "documents/languages.h"
#include "editor_themes/theme_files.h"
#include "import_export/reference_program.h"
#include "keyboard_commands.h"
#include "language_editor/existing_language_dialog.h"
#include "language_editor/language_editor.h"
#include "language_editor/language_editor_windows.h"
#include "language_editor/language_name_dialog.h"
#include "language_editor/language_style_dialog.h"
#include "language_editor/language_tabs.h"
#include "panels/dock_panel.h"
#include "user_languages/language_fields.h"
#include "user_languages/language_key.h"
#include "user_languages/user_language_commands.h"
#include "user_languages/user_languages.h"

#include <QGroupBox>
#include <QLabel>
#include <QMenu>
#include <QPlainTextEdit>
#include <QSlider>
#include <QToolButton>

// --- Version ------------------------------------------------------------
// test_language_editor.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

// Language > User Defined Language: the editor with its four tabs and Styler, the menu, the colors in the themes, and import and export.
class TestLanguageEditor : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    static void initTestCase() { setUpProgram(); }
    void init();
    void cleanup() { finish(); }

    void theMenuItemOpensAndClosesIt();
    void everyFieldIsInTheLanguage();
    void aTextNotFinishedStaysInItsField();
    void noPlaceAmongTheKeys();
    void aChangeShowsAtOnce();
    void createSaveAsRenameAndRemove();
    void aNameThatExists();
    void theMenuHasTheLanguages();
    void stylerShowsAtOnceAndCancelTakesItBack();
    void stylerKeepsItInTheTheme();
    void theScratchLanguageHasALook();
    void nesting();
    void dockedAtTheRight();
    void transparency();
    void closingSaves();
    void aFailedWriteLosesNothing();
    void aThemeThatCannotBeWritten();
    void theThemeEditorShowsTheSame();
    void stylerOverWhatIsNotSaved();
    void aFileInTheFolderIsAnImport();
    void anImportAsksAboutANameThatExists();
    void colorsComeOnlyForTheSameMode();
    void aFileWithMoreParts();
    void exportAndImportWithTheMenu();
    void aNewNameCountsInTheThemesToo();
    void aTabKeepsItsLanguage();
    void anotherModeRecognisesAgain();

private:
    UserLanguages &languages() const { return UserLanguages::instance(); }
    LanguageEditorWindows *windows() const { return m_window->languageEditor(); }
    LanguageEditor *editor() const { return windows()->editor(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    const UserLanguage &language() const { return *languages().find(editor()->language()); }
    template <typename Field>
    Field *field(const QString &box, const QString &name) const
    {
        return editor()->findChild<QGroupBox *>(box)->findChild<Field *>(name);
    }
    void type(const QString &box, const QString &name, const QString &text) const;
    static void press(QWidget *asked, const QString &button);
    // Presses a button that asks for a name, and gives this one.
    void nameWith(QPushButton *button, const QString &name) const;
    void create(const QString &name) const;
    // Opens Styler of a box, does this in it and presses a button.
    void style(const QString &box, const std::function<void(LanguageStyleDialog &)> &action, const QString &button = "OK") const;
    // Ends the program and starts it again, with the same settings.
    void startAgain();
    int styleAt(int place) const
    {
        area()->send(SCI_COLOURISE, static_cast<Scintilla::uptr_t>(area()->send(SCI_GETENDSTYLED)), -1);  // as painting does
        return styled(SCI_GETSTYLEINDEXAT, place);
    }
    QString importFile(const QString &name, const QByteArray &bytes) const;
    static QByteArray fileWith(const QString &name, const QString &extensions, bool isDark, const QColor &keywords);
    LayeredTheme theme(const QString &name) const { return theme_files::read(text_themes::find(name)).value_or(LayeredTheme()); }
};

void TestLanguageEditor::init()
{
    start();
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_window->actionFor(Command::DefineLanguage)->trigger();
    QVERIFY(windows()->isOpen());
}

void TestLanguageEditor::press(QWidget *asked, const QString &button)
{
    for (QPushButton *each : asked->findChildren<QPushButton *>()) {
        if (each->text().remove('&') == button) {
            each->click();
            return;
        }
    }
    QFAIL(qPrintable("no button " + button));
}

void TestLanguageEditor::type(const QString &box, const QString &name, const QString &text) const
{
    if (auto *lines = field<QPlainTextEdit>(box, name); lines != nullptr) {
        lines->setPlainText(text);
        return;
    }
    auto *line = field<QLineEdit>(box, name);
    QVERIFY2(line != nullptr, qPrintable(box + " " + name));
    line->setText(text);
    emit line->textEdited(text);
}

void TestLanguageEditor::nameWith(QPushButton *button, const QString &name) const
{
    during({[&](QWidget *asked) {
               auto *dialog = qobject_cast<LanguageNameDialog *>(asked);
               QVERIFY(dialog != nullptr);
               dialog->field()->setText(name);
               press(asked, "OK");
           }},
           [&] { button->click(); });
}

void TestLanguageEditor::create(const QString &name) const
{
    nameWith(editor()->createButton(), name);
    QCOMPARE(editor()->language(), user_language_key::of(name));
}

void TestLanguageEditor::style(const QString &box, const std::function<void(LanguageStyleDialog &)> &action, const QString &button) const
{
    during({[&](QWidget *asked) {
               auto *dialog = qobject_cast<LanguageStyleDialog *>(asked);
               QVERIFY(dialog != nullptr);
               action(*dialog);
               press(asked, button);
           }},
           [&] { editor()->findChild<LanguageBox *>(box)->stylerButton()->click(); });
}

void TestLanguageEditor::startAgain()
{
    m_window->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    open();
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
}

QByteArray TestLanguageEditor::fileWith(const QString &name, const QString &extensions, bool isDark, const QColor &keywords)
{
    UserLanguage made;
    made.name = name;
    made.extensions = extensions;
    made.isForDark = isDark;
    made.lists[UserLanguage::FirstKeywords] = "apple pear";
    UserLanguageLooks looks;
    for (UserLanguageLook &look : looks) {
        look.text = isDark ? QColor(220, 220, 220) : QColor(10, 10, 10);
        look.background = isDark ? QColor(20, 20, 20) : QColor(250, 250, 240);
    }
    looks[user_style::firstKeywords].text = keywords;
    looks[user_style::firstKeywords].style = 1;
    return user_language_file::write(made, looks);
}

QString TestLanguageEditor::importFile(const QString &name, const QByteArray &bytes) const
{
    const QString path = m_folder->filePath(name);
    write(path, bytes);
    choosesFiles({path});
    return path;
}

void TestLanguageEditor::theMenuItemOpensAndClosesIt()
{
    QAction *item = m_window->actionFor(Command::DefineLanguage);
    QVERIFY(item->isChecked());
    QCOMPARE(windows()->window()->windowTitle(), "User Defined Language");
    QVERIFY(!windows()->window()->isModal());
    item->trigger();
    QVERIFY(!item->isChecked() && !windows()->isOpen());
    item->trigger();
    QVERIFY(item->isChecked());
    windows()->window()->close();
    QVERIFY(!item->isChecked());
    // The language without a name has no extensions and can't be renamed or removed.
    item->trigger();
    for (QWidget *each : std::initializer_list<QWidget *>{editor()->extensions(), editor()->renameButton(), editor()->removeButton()})
        QVERIFY(each->isHidden());
    create("Mine");
    for (QWidget *each : std::initializer_list<QWidget *>{editor()->extensions(), editor()->renameButton(), editor()->removeButton()})
        QVERIFY(!each->isHidden());
}

void TestLanguageEditor::everyFieldIsInTheLanguage()
{
    using List = UserLanguage::List;
    const std::vector<std::tuple<QString, QString, List>> fields{
        {"folding-in-comment", "open", List::CommentOpen}, {"folding-in-comment", "middle", List::CommentMiddle}, {"folding-in-comment", "close", List::CommentClose},
        {"folding-in-code-1", "open", List::Code1Open}, {"folding-in-code-1", "middle", List::Code1Middle}, {"folding-in-code-1", "close", List::Code1Close},
        {"folding-in-code-2", "open", List::Code2Open}, {"folding-in-code-2", "middle", List::Code2Middle}, {"folding-in-code-2", "close", List::Code2Close},
        {"number-style", "prefix-1", List::Prefixes1}, {"number-style", "prefix-2", List::Prefixes2}, {"number-style", "extras-1", List::Extras1},
        {"number-style", "extras-2", List::Extras2}, {"number-style", "suffix-1", List::Suffixes1}, {"number-style", "suffix-2", List::Suffixes2},
        {"number-style", "range", List::Range}, {"operators-style", "operators-1", List::Operators1}, {"operators-style", "operators-2", List::Operators2}};
    create("Mine");
    UserLanguage expected = language();
    for (const auto &[box, name, list] : fields) {
        type(box, name, box + name);
        expected.lists[list] = box + name;
        QCOMPARE(language(), expected);
    }
    for (int group = 0; group < UserLanguage::groups; ++group) {
        const QString box = QString("group-%1").arg(group + 1);
        type(box, "words", "one\ntwo");
        field<QCheckBox>(box, "prefix")->click();
        expected.lists[static_cast<List>(List::FirstKeywords + group)] = "one\ntwo";
        expected.hasPrefixMode[static_cast<std::size_t>(group)] = true;
        QCOMPARE(language(), expected);
    }
    type("comment-line-style", "open", "// ((rem REM))");
    type("comment-line-style", "continue", "\\");
    type("comment-line-style", "close", "((EOL))");
    type("comment-style", "open", "/*");
    type("comment-style", "close", "*/");
    QCOMPARE(language().lists[List::Comments], "00// 00((rem REM)) 01\\ 02((EOL)) 03/* 04*/");
    type("delimiter-1", "open", "\"");
    type("delimiter-1", "escape", "\\");
    type("delimiter-1", "close", "\"");
    type("delimiter-8", "close", ">");
    QVERIFY(language().lists[List::Delimiters].startsWith("00\" 01\\ 02\" 03"));
    QVERIFY(language().lists[List::Delimiters].endsWith("23>"));

    editor()->findChild<QGroupBox *>("line-comment-position")->findChildren<QRadioButton *>().at(2)->click();
    QCOMPARE(language().linePlace, UserLanguage::AfterWhiteSpace);
    editor()->findChild<QGroupBox *>("decimal-separator")->findChildren<QRadioButton *>().at(1)->click();
    QCOMPARE(language().decimalSeparator, UserLanguage::Comma);
    editor()->ignoreCaseBox()->click();
    QVERIFY(language().ignoresCase);

    // Another language and back: everything is in the fields, and in the file.
    const UserLanguage typed = language();
    editor()->choose(user_language_key::scratch);
    QVERIFY(field<QPlainTextEdit>("group-1", "words")->toPlainText().isEmpty());
    languages().read();
    QCOMPARE(*languages().find(user_language_key::of("Mine")), typed);
    editor()->choose(user_language_key::of("Mine"));
    QCOMPARE(field<QLineEdit>("comment-line-style", "open")->text(), "// ((rem REM))");
    QCOMPARE(field<QLineEdit>("delimiter-8", "close")->text(), ">");
    QVERIFY(editor()->findChild<QGroupBox *>("decimal-separator")->findChildren<QRadioButton *>().at(1)->isChecked());
    QCOMPARE(language(), typed);
}

void TestLanguageEditor::aTextNotFinishedStaysInItsField()
{
    create("Mine");
    type("delimiter-1", "close", "((\" EOL))");
    type("delimiter-2", "close", ")");
    for (const char *text : {"(", "((", "((a", "((a b", "((a b))"})
        type("delimiter-1", "open", text);
    const auto fields = chrono_text::language_fields::fieldsIn(language().lists[UserLanguage::Delimiters], chrono_text::language_fields::delimiterFields);
    QCOMPARE(fields[0], QStringList("((a b))"));
    QCOMPARE(fields[2], QStringList("((\" EOL))"));
    QCOMPARE(fields[5], QStringList(")"));
}

// The keyboard shortcuts keep the items that they start with, and these come and go.
void TestLanguageEditor::noPlaceAmongTheKeys()
{
    create("Mine");
    startAgain();
    chrono_text::KeyboardCommands &keys = m_window->keyboardCommands();
    const qsizetype count = keys.actions().size();
    for (const auto &action : keys.actions())
        QVERIFY2(!action.name.contains("Mine"), qPrintable(action.name));
    m_window->actionFor(Command::DefineLanguage)->trigger();
    editor()->choose(user_language_key::of("Mine"));
    nameWith(editor()->renameButton(), "Yours");
    QCOMPARE(keys.actions().size(), count);
}

void TestLanguageEditor::aChangeShowsAtOnce()
{
    m_window->languageMenuItems()->action(user_language_key::scratch)->trigger();
    QCOMPARE(document()->language(), user_language_key::scratch);
    document()->setTextFromFile("apple tree\n");
    QCOMPARE(styleAt(0), user_style::normal);
    type("group-1", "words", "apple");
    QCOMPARE(styleAt(0), user_style::firstKeywords);
    QCOMPARE(styleAt(6), user_style::normal);
    type("group-1", "words", "tree");
    QCOMPARE(styleAt(0), user_style::normal);
    QCOMPARE(styleAt(6), user_style::firstKeywords);
}

void TestLanguageEditor::createSaveAsRenameAndRemove()
{
    type("group-1", "words", "apple");
    create("One");
    QCOMPARE(language().lists[UserLanguage::FirstKeywords], "apple");  // everything of the language without a name
    type("group-1", "words", "pear");
    style("group-1", [this](LanguageStyleDialog &dialog) {
        dialog.textTransparent()->setChecked(false);
        dialog.boldBox()->setChecked(true);
    });
    nameWith(editor()->saveAsButton(), "Two");
    QCOMPARE(editor()->language(), user_language_key::of("Two"));
    QCOMPARE(language().lists[UserLanguage::FirstKeywords], "pear");
    QVERIFY(theme("chrono-light.json").languages.contains("user:Two"));
    UserLanguage dark = language();
    dark.isForDark = true;
    languages().change(user_language_key::of("Two"), dark);
    QCOMPARE(languages().names(), QStringList({"One", "Two"}));

    document()->setLanguage(user_language_key::of("Two"), true);
    nameWith(editor()->renameButton(), "Three");
    QCOMPARE(languages().names(), QStringList({"One", "Three"}));
    QVERIFY(!language().isForDark);  // the file has the look of the theme in use, a light one
    QCOMPARE(document()->language(), user_language_key::of("Three"));
    QVERIFY(!theme("chrono-light.json").languages.contains("user:Two"));
    QCOMPARE(theme("chrono-light.json").languages.at("user:Three"), theme("chrono-light.json").languages.at("user:One"));

    during({[](QWidget *asked) {
               QCOMPARE(asked->windowTitle(), "Remove the current language");
               press(asked, "No");
           }},
           [this] { editor()->removeButton()->click(); });
    QCOMPARE(languages().names().size(), 2);
    during({[](QWidget *asked) { press(asked, "Yes"); }}, [this] { editor()->removeButton()->click(); });
    QCOMPARE(languages().names(), QStringList("One"));
    QCOMPARE(document()->language(), user_language_key::scratch);
    // The one before it in the list.
    QCOMPARE(editor()->language(), user_language_key::of("One"));
    QVERIFY(!theme("chrono-light.json").languages.contains("user:Three"));
}

void TestLanguageEditor::aNameThatExists()
{
    create("One");
    during({[](QWidget *asked) {
               auto *dialog = qobject_cast<LanguageNameDialog *>(asked);
               QCOMPARE(dialog->windowTitle(), "Create New Language...");
               dialog->field()->setText("One");
               press(asked, "OK");
               QVERIFY(dialog->isVisible());
               QCOMPARE(dialog->problem()->text(), "This name is used by another language, please give another one.");
               dialog->field()->setText("  ");
               press(asked, "OK");  // without a name nothing happens
           }},
           [this] { editor()->createButton()->click(); });
    QCOMPARE(languages().names(), QStringList("One"));
    nameWith(editor()->createButton(), QString(80, 'a'));
    QCOMPARE(languages().names().constFirst().size(), UserLanguage::longestName);
}

void TestLanguageEditor::theMenuHasTheLanguages()
{
    create("Pear & Co");
    create("Apple");
    QMenu *menu = m_window->languageMenuItems()->menu();
    QStringList texts;
    for (const QAction *item : menu->actions().last(4))
        texts.append(item->text());
    QCOMPARE(texts, QStringList({"User Defined Language", "User-Defined", "Apple", "Pear && Co"}));
    menu->actions().constLast()->trigger();
    QCOMPARE(document()->language(), user_language_key::of("Pear & Co"));
    QVERIFY(menu->actions().constLast()->isChecked() && document()->isLanguageChosen());
    QCOMPARE(chrono_text::languages::longName(document()->language()), "User Defined language file - Pear & Co");
    QCOMPARE(chrono_text::languages::shownName(document()->language()), "Pear & Co");
    // A theme for the others, the comment signs and everything else know it.
    editor()->choose(user_language_key::of("Apple"));
    type("comment-line-style", "open", "// #");
    QCOMPARE(chrono_text::languages::commentsOf(user_language_key::of("Apple")).line, "//");
}

void TestLanguageEditor::stylerShowsAtOnceAndCancelTakesItBack()
{
    create("Mine");
    type("group-1", "words", "apple");
    document()->setLanguage(user_language_key::of("Mine"), true);
    document()->setTextFromFile("apple");
    const int part = user_style::firstKeywords;
    const int before = styled(SCI_STYLEGETFORE, part);
    QCOMPARE(before, styled(SCI_STYLEGETFORE, part));
    const auto change = [&](LanguageStyleDialog &dialog) {
        QVERIFY(dialog.textTransparent()->isChecked() && dialog.backgroundTransparent()->isChecked());
        QVERIFY(!dialog.textColor()->button()->isEnabled());
        dialog.textTransparent()->setChecked(false);
        QCOMPARE(styled(SCI_STYLEGETFORE, part), before);  // it starts from what it showed
        dialog.textColor()->show(QColor(255, 0, 0), true, true, std::nullopt, Qt::black);
        emit dialog.textColor()->changed();
        QCOMPARE(styled(SCI_STYLEGETFORE, part), red);
        dialog.italicBox()->setChecked(true);
        QCOMPARE(styled(SCI_STYLEGETITALIC, part), 1);
        const int size = dialog.sizeList()->findText("20");
        dialog.sizeList()->setCurrentIndex(size);
        emit dialog.sizeList()->activated(size);
        QCOMPARE(styled(SCI_STYLEGETSIZE, part), 20);
    };
    style("group-1", change, "Cancel");
    QCOMPARE(styled(SCI_STYLEGETFORE, part), before);
    QCOMPARE(styled(SCI_STYLEGETITALIC, part), 0);
    QVERIFY(!theme("chrono-light.json").languages.contains("user:Mine"));
    style("group-1", change);
    QCOMPARE(styled(SCI_STYLEGETFORE, part), red);
    QCOMPARE(styled(SCI_STYLEGETSIZE, part), 20);
}

void TestLanguageEditor::stylerKeepsItInTheTheme()
{
    create("Mine");
    document()->setLanguage(user_language_key::of("Mine"), true);
    style("comment-style", [](LanguageStyleDialog &dialog) {
        dialog.backgroundTransparent()->setChecked(false);
        dialog.backgroundColor()->show(QColor(255, 0, 0), true, true, std::nullopt, Qt::white);
        emit dialog.backgroundColor()->changed();
    });
    PartValues expected;
    expected.background = QColor(255, 0, 0);
    QCOMPARE(theme("chrono-light.json").languages.at("user:Mine").parts, (std::map<int, PartValues>{{user_style::comment, expected}}));
    QCOMPARE(styled(SCI_STYLEGETBACK, user_style::comment), red);
    // Another theme has its own.
    m_window->textStyler()->showMode(TextMode::Dark);
    QVERIFY(styled(SCI_STYLEGETBACK, user_style::comment) != red);
    m_window->textStyler()->showMode(TextMode::Light);
    QCOMPARE(styled(SCI_STYLEGETBACK, user_style::comment), red);
    // Transparent again: the layers decide.
    style("comment-style", [](LanguageStyleDialog &dialog) {
        QVERIFY(!dialog.backgroundTransparent()->isChecked());
        dialog.backgroundTransparent()->setChecked(true);
    });
    QVERIFY(!theme("chrono-light.json").languages.contains("user:Mine"));
    QCOMPARE(styled(SCI_STYLEGETBACK, user_style::comment), styled(SCI_STYLEGETBACK, STYLE_DEFAULT));
}

void TestLanguageEditor::theScratchLanguageHasALook()
{
    document()->setLanguage(user_language_key::scratch, true);
    style("default-style", [](LanguageStyleDialog &dialog) { dialog.boldBox()->setChecked(true); });
    QCOMPARE(styled(SCI_STYLEGETBOLD, user_style::normal), 1);
    QVERIFY(!theme("chrono-light.json").languages.contains(user_language_key::scratch));
    create("Mine");
    document()->setLanguage(user_language_key::of("Mine"), true);
    QCOMPARE(styled(SCI_STYLEGETBOLD, user_style::normal), 1);
}

void TestLanguageEditor::nesting()
{
    document()->setLanguage(user_language_key::scratch, true);
    document()->setTextFromFile("\"apple\"");
    type("group-1", "words", "apple");
    type("delimiter-1", "open", "\"");
    type("delimiter-1", "close", "\"");
    QCOMPARE(styleAt(1), user_style::firstDelimiter);
    const auto keyword = [](LanguageStyleDialog &dialog) { return dialog.nestingBoxes().at(UserLanguage::delimiters); };
    style("delimiter-1", [&](LanguageStyleDialog &dialog) {
        QCOMPARE(keyword(dialog)->text(), "Keyword 1");
        keyword(dialog)->click();
        QCOMPARE(styleAt(1), user_style::firstKeywords);
    }, "Cancel");
    QCOMPARE(styleAt(1), user_style::firstDelimiter);
    style("delimiter-1", [&](LanguageStyleDialog &dialog) { keyword(dialog)->click(); });
    QCOMPARE(styleAt(1), user_style::firstKeywords);
    // Only a comment and a delimiter can have something inside.
    for (const auto &[box, can] : {std::pair("comment-style", true), std::pair("comment-line-style", true), std::pair("number-style", false), std::pair("group-2", false),
                                   std::pair("operators-style", false), std::pair("folding-in-code-1", false), std::pair("default-style", false)})
        style(box, [&, can = can](LanguageStyleDialog &dialog) { QCOMPARE(keyword(dialog)->isEnabled(), can); });
}

void TestLanguageEditor::dockedAtTheRight()
{
    create("Mine");
    editor()->dockButton()->click();
    QVERIFY(windows()->isOpen() && windows()->isDocked() && !windows()->window()->isVisible());
    QVERIFY(windows()->panel()->isVisible() && editor()->isVisible());
    QCOMPARE(m_window->dockWidgetArea(windows()->panel()), Qt::RightDockWidgetArea);
    QCOMPARE(editor()->dockButton()->text(), "Undock");
    QCOMPARE(editor()->language(), user_language_key::of("Mine"));
    QVERIFY(editor()->transparencyBox()->isHidden());
    windows()->panel()->close();
    QVERIFY(!m_window->actionFor(Command::DefineLanguage)->isChecked());

    // The next start remembers where it was, not that it was open.
    startAgain();
    QVERIFY(!windows()->isOpen());
    m_window->actionFor(Command::DefineLanguage)->trigger();
    QVERIFY(windows()->isDocked());
    editor()->dockButton()->click();
    QVERIFY(windows()->window()->isVisible() && windows()->panel()->isHidden());
    QCOMPARE(editor()->dockButton()->text(), "Dock");
    QVERIFY(windows()->isOpen() && m_window->actionFor(Command::DefineLanguage)->isChecked());
}

void TestLanguageEditor::transparency()
{
    QVERIFY(!editor()->opacitySlider()->isEnabled());
    QCOMPARE(editor()->opacitySlider()->value(), 150);
    QCOMPARE(editor()->opacity(), 255);
    editor()->transparencyBox()->click();
    QVERIFY(editor()->opacitySlider()->isEnabled());
    QCOMPARE(editor()->opacity(), 150);
    editor()->opacitySlider()->setValue(1);
    QCOMPARE(editor()->opacity(), 20);
    editor()->transparencyBox()->click();
    QCOMPARE(editor()->opacity(), 255);
}

void TestLanguageEditor::closingSaves()
{
    create("Mine");
    const auto file = [this] { return read(UserLanguages::folder() + "Mine.xml"); };
    type("group-1", "words", "apple");
    QVERIFY(!file().contains("apple"));
    windows()->window()->close();
    QVERIFY(file().contains("apple"));
    m_window->actionFor(Command::DefineLanguage)->trigger();
    type("group-1", "words", "pear");
    QVERIFY(m_window->askBeforeLogOut());
    QVERIFY(file().contains("pear"));
    type("group-1", "words", "cherry");
    QVERIFY(m_window->close());
    QVERIFY(file().contains("cherry"));
}

void TestLanguageEditor::aFailedWriteLosesNothing()
{
#ifdef Q_OS_WIN
    QSKIP("Windows keeps no folder from being written by its permissions");
#else
    create("Mine");
    type("group-1", "words", "apple");
    QFile::setPermissions(UserLanguages::folder(), QFile::ReadOwner | QFile::ExeOwner);
    QVERIFY(answer("OK", [this] { windows()->window()->close(); }).contains("can't be written"));
    QCOMPARE(languages().find(user_language_key::of("Mine"))->lists[UserLanguage::FirstKeywords], "apple");
    // At the end of the program the user can stay.
    QVERIFY(answer("Cancel", [this] { m_window->close(); }).contains("lost"));
    QVERIFY(m_window->isVisible());
    QFile::setPermissions(UserLanguages::folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    QVERIFY(m_window->close());
    QVERIFY(read(UserLanguages::folder() + "Mine.xml").contains("apple"));
#endif
}

void TestLanguageEditor::aThemeThatCannotBeWritten()
{
#ifdef Q_OS_WIN
    QSKIP("Windows keeps no folder from being written by its permissions");
#else
    create("One");
    style("group-1", [](LanguageStyleDialog &dialog) { dialog.boldBox()->setChecked(true); });
    const QString themes = QFileInfo(text_themes::ownFile("chrono-light.json")).absolutePath();
    QFile::setPermissions(themes, QFile::ReadOwner | QFile::ExeOwner);
    QString sentence;
    during({[](QWidget *asked) {
                qobject_cast<LanguageNameDialog *>(asked)->field()->setText("Two");
                press(asked, "OK");
            },
            [&](QWidget *asked) {
                for (const QLabel *label : asked->findChildren<QLabel *>())
                    sentence += label->text();
                press(asked, "OK");
            }},
           [this] { editor()->saveAsButton()->click(); });
    QFile::setPermissions(themes, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    QVERIFY2(sentence.contains("Theme \"Chrono Light\"") && sentence.contains("can't be written"), qPrintable(sentence));
    QCOMPARE(languages().names(), QStringList({"One", "Two"}));
#endif
}

void TestLanguageEditor::stylerOverWhatIsNotSaved()
{
    create("Mine");
    document()->setLanguage(user_language_key::of("Mine"), true);
    m_preferences->openThemeEditor();
    choose("Keywords, group 1");
    choose(page()->textColor(), QColor(0, 0, 255));
    QCOMPARE(styled(SCI_STYLEGETFORE, user_style::firstKeywords), 0xFF0000);
    style("group-1", [](LanguageStyleDialog &dialog) { dialog.textTransparent()->setChecked(true); });
    QVERIFY(!page()->textColor()->isOn());
    QVERIFY(styled(SCI_STYLEGETFORE, user_style::firstKeywords) != 0xFF0000 || !window()->hasChanges());
    // A new name takes what isn't saved along.
    choose(page()->textColor(), QColor(0, 255, 0));
    nameWith(editor()->renameButton(), "Yours");
    QCOMPARE(document()->language(), user_language_key::of("Yours"));
    QCOMPARE(styled(SCI_STYLEGETFORE, user_style::firstKeywords), 0x00FF00);
}

void TestLanguageEditor::theThemeEditorShowsTheSame()
{
    create("Mine");
    type("group-1", "words", "apple");
    type("delimiter-1", "open", "\"");
    type("delimiter-1", "close", "\"");
    document()->setLanguage(user_language_key::of("Mine"), true);
    m_preferences->openThemeEditor();
    QCOMPARE(window()->sectionList()->currentItem()->text(), "Mine");
    QCOMPARE(window()->currentSection(), window()->sectionCount() - 1);
    const auto ownColor = [this] { return page()->textColor()->isOn() ? page()->textColor()->color() : std::nullopt; };
    choose("Keywords, group 1");
    QVERIFY(placeOf("apple").x() >= 0 && placeOf("\"some text\"").x() >= 0);
    QTest::mouseClick(page()->sample()->textArea()->viewport(), Qt::LeftButton, {}, placeOf("some text"));
    QCOMPARE(heading(), "Delimiter 1");
    choose("Keywords, group 1");
    QVERIFY(!ownColor());
    // Styler with the Theme Editor open.
    style("group-1", [](LanguageStyleDialog &dialog) {
        dialog.textTransparent()->setChecked(false);
        dialog.textColor()->show(QColor(255, 0, 0), true, true, std::nullopt, Qt::black);
        emit dialog.textColor()->changed();
    });
    QCOMPARE(ownColor(), QColor(255, 0, 0));
    QVERIFY(!window()->hasChanges());
    // And the other way around, before it is saved.
    choose(page()->textColor(), QColor(0, 0, 255));
    QCOMPARE(styled(SCI_STYLEGETFORE, user_style::firstKeywords), 0xFF0000);
    style("group-1", [](LanguageStyleDialog &dialog) { QCOMPARE(dialog.textColor()->color(), QColor(0, 0, 255)); }, "Cancel");
    QVERIFY(window()->hasChanges());
    // A change of the words is in the sample; a language that comes or goes is in the list.
    type("group-1", "words", "cherry");
    QVERIFY(placeOf("cherry").x() >= 0 && placeOf("apple").x() < 0);
    create("Another");
    QVERIFY(!window()->sectionList()->findItems("Another", Qt::MatchExactly).isEmpty());
    QCOMPARE(window()->sectionList()->currentItem()->text(), "Mine");
}

void TestLanguageEditor::aFileInTheFolderIsAnImport()
{
    QVERIFY(QDir().mkpath(UserLanguages::folder()));
    write(UserLanguages::folder() + "Fruit.xml", fileWith("Fruit", "fruit", false, QColor(255, 0, 0)));
    startAgain();
    QCOMPARE(languages().names(), QStringList("Fruit"));
    const LanguageValues values = theme("chrono-light.json").languages.at("user:Fruit");
    QCOMPARE(values.parts.at(user_style::firstKeywords).text, QColor(255, 0, 0));
    QVERIFY(!values.parts.at(user_style::firstKeywords).background);  // that of normal text in the file
    // Only the first time: what the user changed later stays.
    QVERIFY(m_window->userLanguages()->themes().keep("user:Fruit", LanguageValues()));
    startAgain();
    QVERIFY(!theme("chrono-light.json").languages.contains("user:Fruit"));
}

void TestLanguageEditor::anImportAsksAboutANameThatExists()
{
    const QByteArray file = fileWith("Fruit", "fruit", false, QColor(255, 0, 0));
    importFile("fruit.xml", file);
    during({}, [this] { editor()->importButton()->click(); });
    QCOMPARE(languages().names(), QStringList("Fruit"));
    QCOMPARE(theme("chrono-light.json").languages.at("user:Fruit").parts.at(user_style::firstKeywords).text, QColor(255, 0, 0));
    editor()->choose(user_language_key::of("Fruit"));
    type("group-1", "words", "changed");
    const auto importWith = [this](const QString &button, const QString &name) {
        during({[&](QWidget *asked) {
                   auto *dialog = qobject_cast<ExistingLanguageDialog *>(asked);
                   QVERIFY(dialog != nullptr);
                   QVERIFY(dialog->overwriteButton()->isEnabled() && !dialog->renameButton()->isEnabled());
                   if (!name.isEmpty())
                       dialog->field()->setText(name);
                   press(asked, button);
               }},
               [this] { editor()->importButton()->click(); });
    };
    importWith("Cancel", {});
    QCOMPARE(language().lists[UserLanguage::FirstKeywords], "changed");
    importWith("Rename", "Other");
    QCOMPARE(languages().names(), QStringList({"Fruit", "Other"}));
    QCOMPARE(language().lists[UserLanguage::FirstKeywords], "changed");
    // What the theme has for the text area with this language alone isn't in the file, and stays.
    LayeredTheme light = theme("chrono-light.json");
    PartValues line;
    line.background = QColor(1, 2, 3);
    light.languages["user:Fruit"].general["Current line background colour"] = line;
    QVERIFY(theme_files::save("chrono-light.json", light));
    importWith("Overwrite", {});
    QCOMPARE(theme("chrono-light.json").languages.at("user:Fruit").general.at("Current line background colour"), line);
    QCOMPARE(theme("chrono-light.json").languages.at("user:Fruit").parts.at(user_style::firstKeywords).text, QColor(255, 0, 0));
    QCOMPARE(language().lists[UserLanguage::FirstKeywords], "apple pear");
    QCOMPARE(field<QPlainTextEdit>("group-1", "words")->toPlainText(), "apple pear");
}

void TestLanguageEditor::colorsComeOnlyForTheSameMode()
{
    importFile("night.xml", fileWith("Night", "night", true, QColor(255, 0, 0)));
    editor()->importButton()->click();
    const PartValues values = theme("chrono-light.json").languages.at("user:Night").parts.at(user_style::firstKeywords);
    QVERIFY(!values.text && !values.background);
    QCOMPARE(values.style, 1);
    // The file that the program writes has the colors as they show, and says for which mode they are.
    const auto written = user_language_file::read(m_window->userLanguages()->fileOf("Night"));
    QVERIFY(written && !written->front().isDark());
    for (const UserLanguageLook &look : written->front().looks)
        QVERIFY(look.text && look.background);
}

// The same root element can hold languages, shortcuts and a theme.
void TestLanguageEditor::aFileWithMoreParts()
{
    QByteArray file = fileWith("Fruit", "fruit", false, QColor(255, 0, 0));
    file.replace("</NotepadPlus>", "<UserDefinedCommands><Command name=\"b\" Key=\"0\">firefox</Command></UserDefinedCommands></NotepadPlus>");
    importFile("both.xml", file);
    during({[](QWidget *asked) {
               auto *dialog = qobject_cast<CPartsDialog *>(asked);
               QVERIFY(dialog != nullptr);
               QStringList texts;
               for (const QLabel *label : dialog->findChildren<QLabel *>())
                   texts.append(label->text());
               QVERIFY(texts.join(' ').contains("This file has user defined languages of " + reference_program::name + "."));
               QVERIFY(dialog->box(chrono::FilePart::UserLanguages)->isChecked());
               QCOMPARE(dialog->box(chrono::FilePart::UserLanguages)->text(), "User Defined Languages");
               QVERIFY(dialog->box(chrono::FilePart::Shortcuts) != nullptr);
               dialog->box(chrono::FilePart::Shortcuts)->setChecked(false);
               dialog->actionButton()->click();
           }},
           [this] { m_window->actionFor(Command::Import)->trigger(); });
    QCOMPARE(languages().names(), QStringList("Fruit"));
}

void TestLanguageEditor::exportAndImportWithTheMenu()
{
    const QString path = m_folder->filePath("all.json");
    CImportExport &all = m_preferences->importExport();
    const auto exportAll = [&](bool hasLanguages) {
        all.setFileDialogs({{}, [&path](QWidget *, const QString &, const CSaveFileDialog::Question &) { return path; }});
        during({[&](QWidget *asked) {
                   auto *dialog = qobject_cast<CPartsDialog *>(asked);
                   QCOMPARE(dialog->box(chrono::FilePart::UserLanguages) != nullptr, hasLanguages);
                   dialog->actionButton()->click();
               }},
               [this] { m_window->actionFor(Command::Export)->trigger(); });
    };
    exportAll(false);
    create("Mine");
    type("group-1", "words", "apple");
    exportAll(true);
    const QJsonObject written = QJsonDocument::fromJson(read(path)).object();
    const QJsonObject own = written["Programs"].toObject()["Chrono Text"].toObject()["User defined languages"].toObject();
    QCOMPARE(own.keys(), QStringList("Mine"));
    QVERIFY(own["Mine"].toString().contains("apple"));

    during({[](QWidget *asked) { press(asked, "Yes"); }}, [this] { editor()->removeButton()->click(); });
    QVERIFY(languages().names().isEmpty());
    choosesFiles({path});
    during({[](QWidget *asked) {
               auto *dialog = qobject_cast<CPartsDialog *>(asked);
               for (QCheckBox *box : dialog->findChildren<QCheckBox *>())
                   box->setChecked(box == dialog->box(chrono::FilePart::UserLanguages));
               dialog->actionButton()->click();
           }},
           [this] { editor()->importButton()->click(); });
    QCOMPARE(languages().names(), QStringList("Mine"));
    QCOMPARE(languages().find(user_language_key::of("Mine"))->lists[UserLanguage::FirstKeywords], "apple");

    // The language without a name is saved first.
    editor()->choose(user_language_key::scratch);
    QVERIFY(answer("OK", [this] { editor()->exportButton()->click(); }).contains("Before exporting, save your language definition by clicking \"Save as...\""));
}

void TestLanguageEditor::aNewNameCountsInTheThemesToo()
{
    create("Mine");
    style("group-1", [](LanguageStyleDialog &dialog) { dialog.boldBox()->setChecked(true); });
    LayeredTheme other = theme("chrono-light.json");
    QVERIFY(theme_files::save("other.json", other));
    m_window->textStyler()->readThemesAgain();
    const QString path = m_folder->filePath("all.json");
    CImportExport &all = m_preferences->importExport();
    all.setFileDialogs({{}, [&path](QWidget *, const QString &, const CSaveFileDialog::Question &) { return path; }});
    during({[](QWidget *asked) { qobject_cast<CPartsDialog *>(asked)->actionButton()->click(); }}, [this] { m_window->actionFor(Command::Export)->trigger(); });
    QVERIFY(QFile::remove(text_themes::ownFile("other.json")));
    m_window->textStyler()->readThemesAgain();

    choosesFiles({path});
    during({[](QWidget *asked) {
                auto *dialog = qobject_cast<CPartsDialog *>(asked);
                for (QCheckBox *box : dialog->findChildren<QCheckBox *>())
                    box->setChecked(box == dialog->box(chrono::FilePart::UserLanguages) || box == dialog->box(chrono::FilePart::EditorThemes));
                dialog->actionButton()->click();
            },
            [](QWidget *asked) { press(asked, "Overwrite"); },  // the theme in use, which is there
            [](QWidget *asked) {
                auto *dialog = qobject_cast<ExistingLanguageDialog *>(asked);
                QVERIFY(dialog != nullptr);
                dialog->field()->setText("Yours");
                press(asked, "Rename");
            }},
           [this] { m_window->actionFor(Command::Import)->trigger(); });
    QCOMPARE(languages().names(), QStringList({"Mine", "Yours"}));
    QVERIFY(theme("other.json").languages.contains("user:Yours"));
    QVERIFY(!theme("other.json").languages.contains("user:Mine"));
}

void TestLanguageEditor::aTabKeepsItsLanguage()
{
    create("Mine");
    editor()->extensions()->setText("mine");
    emit editor()->extensions()->textEdited("mine");
    editor()->save();
    const QString path = m_folder->filePath("a.mine");
    write(path, "apple");
    QCOMPARE(m_window->fileCommands()->openPath(path)->language(), user_language_key::of("Mine"));
    QVERIFY(!document()->isLanguageChosen());
}

void TestLanguageEditor::anotherModeRecognisesAgain()
{
    importFile("day.xml", fileWith("Day", "fruit", false, QColor(255, 0, 0)));
    editor()->importButton()->click();
    importFile("night.xml", fileWith("Night", "fruit", true, QColor(255, 0, 0)));
    editor()->importButton()->click();
    const QString path = m_folder->filePath("a.fruit");
    write(path, "apple");
    m_window->fileCommands()->openPath(path);
    QCOMPARE(document()->language(), user_language_key::of("Day"));
    m_window->textStyler()->showMode(TextMode::Dark);
    QCOMPARE(document()->language(), user_language_key::of("Night"));
    document()->setLanguage(user_language_key::of("Night"), true);
    m_window->textStyler()->showMode(TextMode::Light);
    QCOMPARE(document()->language(), user_language_key::of("Night"));
}

QTEST_MAIN(TestLanguageEditor)
#include "test_language_editor.moc"
