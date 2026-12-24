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

#include "user_folders.h"
#include "application_setup.h"
#include "completion/auto_completion.h"
#include "completion/completion_list.h"
#include "completion/known_words.h"
#include "completion/parameter_box.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings_pages/completion_page.h"
#include "chrono/look/window_colours.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDir>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QListView>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_auto_completion.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Also runs on Windows
// v1.1.153: The chosen one has the colours of the theme while the text has the focus
// v1.0.133: Uses the Chrono C++ library
// v0.2.117: Localization stands between Search and Languages
// v0.2.79: Initial release

using namespace chrono_text;

class TestAutoCompletion : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void everyDefinitionFileIsRead();
    void theChosenOneHasItsColors();
    void theParameterBoxFollowsLightAndDark();
    void theFilesOfTheUserWin();
    void typingOpensTheList();
    void whatFitsWhileTyping_data();
    void whatFitsWhileTyping();
    void enterOnlyInsertsWhatIsMeant();
    void theKeysOfTheList();
    void theListStaysInsideTheWindow();
    void wordCompletion();
    void pathCompletion();
    void theParametersOfAFunction();
    void severalForms();
    void signsAreClosed_data();
    void signsAreClosed();
    void aClosedSignIsOneStep();
    void severalCaretsGetNothing();
    void typingNeverWaits();
    void theSettings();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    AutoCompletion *completion() const { return m_window->autoCompletion(); }
    void put(QByteArray text, const QString &language = "normal") const;  // "|" is the caret
    QByteArray shown() const;
    void type(const QString &text) const;
    void key(Qt::Key key) const;
    QStringList offered() const;
    QString chosen() const;
    void run(Command command) const;
    void change(const std::function<void(CompletionRules &)> &how) const;

    std::unique_ptr<QTemporaryDir> m_config;
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestAutoCompletion::initTestCase()
{
    m_config = std::make_unique<QTemporaryDir>();
    useConfigFolder(m_config->path());
}

void TestAutoCompletion::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    area()->setFocus();
    m_window->fileCommands()->setAsker([](QWidget *, const Question &) { return Answer::No; });
}

void TestAutoCompletion::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestAutoCompletion::put(QByteArray text, const QString &language) const
{
    const qsizetype caret = text.indexOf('|');
    text.remove(caret, 1);
    document()->setLanguage(language);
    document()->setTextFromFile(text);
    area()->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(caret));
    QCoreApplication::processEvents();
}

QByteArray TestAutoCompletion::shown() const
{
    QByteArray text = document()->bytes();
    text.insert(area()->send(SCI_GETCURRENTPOS), '|');
    return text;
}

void TestAutoCompletion::type(const QString &text) const
{
    for (const QChar each : text) {
        if (each.unicode() < 128)
            QTest::keyClicks(area(), QString(each));
        else
            QTest::sendKeyEvent(QTest::Click, area(), Qt::Key_unknown, QString(each), Qt::NoModifier);
        QCoreApplication::processEvents();
    }
}

void TestAutoCompletion::key(Qt::Key key) const
{
    QTest::keyClick(area(), key);
    QCoreApplication::processEvents();
}

QStringList TestAutoCompletion::offered() const
{
    QStringList texts;
    if (completion()->list()->isVisible()) {
        for (const Suggestion &each : completion()->list()->suggestions())
            texts += each.text;
    }
    return texts;
}

QString TestAutoCompletion::chosen() const
{
    return completion()->list()->isVisible() ? completion()->list()->chosen()->text : QString();
}

void TestAutoCompletion::run(Command command) const
{
    m_window->actionFor(command)->trigger();
    QCoreApplication::processEvents();
}

void TestAutoCompletion::change(const std::function<void(CompletionRules &)> &how) const
{
    CompletionRules rules = completion()->rules();
    how(rules);
    completion()->setRules(rules);
}

void TestAutoCompletion::everyDefinitionFileIsRead()
{
    const QStringList names = QDir(":/data/autoCompletion").entryList();
    QCOMPARE(names.size(), 34);
    for (const QString &name : names) {
        QFile file(":/data/autoCompletion/" + name);
        QVERIFY(file.open(QIODevice::ReadOnly));
        KnownWords words;
        QVERIFY2(readDefinition(file.readAll(), words), qPrintable(name));
        QVERIFY2(!words.words.empty(), qPrintable(name));
    }
    for (const char *language : {"cpp", "javascript.js", "coffeescript", "baanc"})
        QVERIFY2(!knownWords(language).words.empty(), language);
    QVERIFY(knownWords("normal").words.empty());
    QVERIFY(knownWords("bash").find("while") != nullptr);  // without a file: its keywords
    const KnownWord *append = knownWords("cpp").find("abs");
    QVERIFY(append != nullptr && append->isFunction);
}

void TestAutoCompletion::theChosenOneHasItsColors()
{
    Appearance appearance(*m_settings, Theme::Light);  // the program's own style draws the rows
    put("wonder wonderful\n|", "normal");
    CompletionList *list = completion()->list();
    list->setColors({.text = QColor(1, 2, 3), .background = QColor(250, 240, 230), .chosenText = QColor(9, 9, 9), .chosenBackground = QColor(40, 200, 90)});
    type("wond");
    QVERIFY(list->isVisible() && area()->hasFocus());
    const QImage picture = list->grab().toImage();
    const QRect row = list->placeOfChosen();
    QCOMPARE(picture.pixelColor(row.right() - 3, row.center().y()), QColor(40, 200, 90));
    QCOMPARE(picture.pixelColor(row.right() - 3, row.center().y() + row.height()), QColor(250, 240, 230));
}

void TestAutoCompletion::theParameterBoxFollowsLightAndDark()
{
    Appearance appearance(*m_settings, Theme::Light);
    auto *box = m_window->findChild<ParameterBox *>();
    QVERIFY(box != nullptr);
    box->setColors({}, {}, {});
    for (const Theme theme : {Theme::Dark, Theme::Light}) {
        appearance.setTheme(theme);
        QCoreApplication::processEvents();
        QCOMPARE(box->palette().color(QPalette::Window), coloursOf(box).colour(ColourRole::TooltipBackground));
        QCOMPARE(box->palette().color(QPalette::WindowText), coloursOf(box).colour(ColourRole::TooltipText));
    }
    box->setColors(QColor(1, 2, 3), QColor(250, 240, 230), {});
    appearance.setTheme(Theme::Dark);
    QCoreApplication::processEvents();
    QCOMPARE(box->palette().color(QPalette::Window), QColor(250, 240, 230));
}

void TestAutoCompletion::theFilesOfTheUserWin()
{
    QDir().mkpath(ownDefinitionFolder());
    const auto write = [](const QString &name, const QByteArray &text) {
        QFile file(ownDefinitionFolder() + name);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    };
    write("rc.xml", "<Any><AutoComplete><KeyWord name='mine'/></AutoComplete></Any>");
    write("go.xml", "<Any><AutoComplete><KeyWord name='mine'/>");
    QCOMPARE(knownWords("rc").words.size(), std::size_t(1));
    QVERIFY(knownWords("go").find("mine") == nullptr);  // damaged: as if it isn't there
    QVERIFY(knownWords("go").find("func") != nullptr);
}

void TestAutoCompletion::typingOpensTheList()
{
    put("Wonder wonder wonderful 12 wo12 wonder\n|");
    type("w");
    QCOMPARE(offered(), QStringList({"wo12", "wonder", "wonderful"}));
    type("ond");
    QCOMPARE(offered(), QStringList({"wonder", "wonderful"}));
    QCOMPARE(chosen(), QString("wonder"));
    key(Qt::Key_Backspace);
    QCOMPARE(offered(), QStringList({"wonder", "wonderful"}));
    type("x");
    QVERIFY(offered().isEmpty());
    key(Qt::Key_Backspace);
    QVERIFY(offered().isEmpty());
    // The caret leaves the word.
    type("d");
    QVERIFY(!offered().isEmpty());
    key(Qt::Key_Left);
    QTRY_VERIFY(offered().isEmpty());
    QVERIFY(area()->hasFocus());
    // In the middle of a word there is nothing to complete.
    type("n");
    QVERIFY(offered().isEmpty());
}

void TestAutoCompletion::whatFitsWhileTyping_data()
{
    QTest::addColumn<QString>("language");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QString>("typed");
    QTest::addColumn<QString>("has");
    QTest::addColumn<QString>("hasNot");
    QTest::addColumn<QString>("inserted");
    QTest::newRow("a function") << "cpp" << QByteArray("|") << "abor" << "abort" << "" << "abort";
    QTest::newRow("a sign in front") << "cpp" << QByteArray("|") << "#incl" << "#include" << "" << "#include";
    QTest::newRow("a sign inside") << "css" << QByteArray("|") << "font-fam" << "font-family" << "" << "font-family";
    QTest::newRow("a word with a dot") << "cs" << QByteArray("|") << "Console.Wr" << "Console.Write" << "" << "Console.Write";
    QTest::newRow("not in a comment") << "cpp" << QByteArray("// |") << "abor" << "" << "abort" << "";
    QTest::newRow("not between quotes") << "cpp" << QByteArray("\"|\"") << "abor" << "" << "abort" << "";
    QTest::newRow("a word in a comment") << "cpp" << QByteArray("abortion // |") << "abor" << "abortion" << "abort" << "abortion";
    QTest::newRow("capitals don't count") << "sql" << QByteArray("|") << "SEL" << "SELECT" << "" << "SELECT";
    QTest::newRow("capitals count") << "cpp" << QByteArray("Mine |") << "mi" << "" << "Mine" << "";
    QTest::newRow("a number") << "normal" << QByteArray("1234 |") << "12" << "" << "1234" << "";
    QTest::newRow("no sign alone") << "cpp" << QByteArray("a |") << "=" << "" << "==" << "";
    QTest::newRow("other scripts") << "normal" << QByteArray("école |") << "éc" << "école" << "" << "école";
}

void TestAutoCompletion::whatFitsWhileTyping()
{
    QFETCH(const QString, language);
    QFETCH(const QByteArray, before);
    QFETCH(const QString, typed);
    QFETCH(const QString, has);
    QFETCH(const QString, hasNot);
    QFETCH(const QString, inserted);
    change([](CompletionRules &rules) { rules.hasShortList = true; });
    put(before, language);
    type(typed);
    if (!has.isEmpty())
        QVERIFY2(offered().contains(has), qPrintable(offered().join(' ')));
    if (!hasNot.isEmpty())
        QVERIFY2(!offered().contains(hasNot), qPrintable(offered().join(' ')));
    if (inserted.isEmpty())
        return;
    QCOMPARE(chosen(), inserted);
    key(Qt::Key_Tab);
    QCOMPARE(shown(), QByteArray(before).replace("|", inserted.toUtf8() + "|"));
    QVERIFY(offered().isEmpty());
    // One step for Undo, and the typed text stays.
    area()->send(SCI_UNDO);
    QCOMPARE(shown(), QByteArray(before).replace("|", typed.toUtf8() + "|"));
}

void TestAutoCompletion::enterOnlyInsertsWhatIsMeant()
{
    put("word words\n|");
    type("wor");
    key(Qt::Key_Return);
    QCOMPARE(shown(), QByteArray("word words\nword|"));
    // A complete word: a new line, also when a longer one fits.
    put("word words\n|");
    type("word");
    QCOMPARE(offered(), QStringList({"word", "words"}));
    key(Qt::Key_Return);
    QCOMPARE(shown(), QByteArray("word words\nword\n|"));
    QVERIFY(offered().isEmpty());
    // Chosen with the arrows it is meant.
    put("word words\n|");
    type("word");
    key(Qt::Key_Down);
    key(Qt::Key_Return);
    QCOMPARE(shown(), QByteArray("word words\nwords|"));
    // Right after the typed character, before the list was drawn.
    put("word words\n|");
    QTest::keyClicks(area(), "word");
    QTest::keyClick(area(), Qt::Key_Return);
    QCOMPARE(shown(), QByteArray("word words\nword\n|"));
    change([](CompletionRules &rules) { rules.insertsWithEnter = false; });
    put("word words\n|");
    type("wor");
    key(Qt::Key_Return);
    QCOMPARE(shown(), QByteArray("word words\nwor\n|"));
    change([](CompletionRules &rules) { rules.insertsWithTab = false; });
    put("word words\n|");
    type("wor");
    key(Qt::Key_Tab);
    QCOMPARE(shown(), QByteArray("word words\nwor\t|"));
}

void TestAutoCompletion::theKeysOfTheList()
{
    QByteArray words;
    for (int index = 10; index < 60; ++index)
        words += "word" + QByteArray::number(index) + ' ';
    put(words + "|");
    type("wo");
    QCOMPARE(chosen(), QString("word10"));
    key(Qt::Key_Up);
    QCOMPARE(chosen(), QString("word10"));
    key(Qt::Key_Down);
    QCOMPARE(chosen(), QString("word11"));
    key(Qt::Key_PageDown);
    QCOMPARE(chosen(), QString("word20"));
    key(Qt::Key_PageUp);
    QCOMPARE(chosen(), QString("word11"));
    key(Qt::Key_Escape);
    QVERIFY(offered().isEmpty());
    QCOMPARE(shown(), words + "wo|");
    type("r");
    auto *view = completion()->list()->findChild<QListView *>();
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->visualRect(view->model()->index(2, 0)).center());
    QCOMPARE(shown(), words + "word12|");
    QVERIFY(area()->hasFocus());
    // Another tab has nothing open.
    type(" wo");
    QVERIFY(!offered().isEmpty());
    m_window->actionFor(Command::New)->trigger();
    QVERIFY(offered().isEmpty());
}

void TestAutoCompletion::theListStaysInsideTheWindow()
{
    for (const QByteArray &before : {QByteArray("|"), QByteArray(400, ' ') + "|", QByteArray(60, '\n') + "|", QByteArray(60, '\n') + QByteArray(400, ' ') + "|"}) {
        for (const QSize &size : {QSize(900, 600), QSize(420, 260)}) {
            m_window->resize(size);
            put(before, "cpp");
            area()->send(SCI_SCROLLCARET);
            type("abs(a");
            QVERIFY(!offered().isEmpty());
            QVERIFY(completion()->box()->isVisible());
            const QRect list = completion()->list()->geometry();
            const QRect box = completion()->box()->geometry();
            QVERIFY(m_window->rect().contains(list));
            QVERIFY(m_window->rect().contains(box));
            QVERIFY(!list.intersects(box));
            const QPoint caret = area()->viewport()->mapTo(m_window.get(), QPoint(static_cast<int>(area()->send(SCI_POINTXFROMPOSITION, 0, area()->send(SCI_GETCURRENTPOS))),
                                                                                  static_cast<int>(area()->send(SCI_POINTYFROMPOSITION, 0, area()->send(SCI_GETCURRENTPOS))) + 5));
            QVERIFY(!list.contains(caret) && !box.contains(caret));
            key(Qt::Key_Escape);
            QVERIFY(completion()->box()->isVisible());
            key(Qt::Key_Escape);
            QVERIFY(!completion()->box()->isVisible());
        }
    }
}

void TestAutoCompletion::wordCompletion()
{
    change([](CompletionRules &rules) { rules.suggests = false; });
    put("wonderful water |");
    type("wo");
    QVERIFY(offered().isEmpty());
    run(Command::WordCompletion);
    QCOMPARE(shown(), QByteArray("wonderful water wonderful|"));
    put("wonderful water w|");
    run(Command::WordCompletion);
    QCOMPARE(offered(), QStringList({"water", "wonderful"}));
    type("o");
    QCOMPARE(offered(), QStringList({"wonderful"}));
    type(" w");
    QVERIFY(offered().isEmpty());
    // Nothing fits: nothing changes.
    put("wonderful x|");
    run(Command::WordCompletion);
    QCOMPARE(shown(), QByteArray("wonderful x|"));
    put("|", "cpp");
    run(Command::FunctionCompletion);
    QVERIFY(offered().size() > 1000);
    key(Qt::Key_Escape);
    document()->setReadOnly(true);
    run(Command::FunctionCompletion);
    QVERIFY(offered().isEmpty());
    document()->setReadOnly(false);
}

void TestAutoCompletion::pathCompletion()
{
    QDir folder(m_folder->path());
    QVERIFY(folder.mkpath("paths/inner one/deep"));
    for (const char *name : {"paths/index.txt", "paths/inner one/file.txt", "paths/.hidden", "paths/me.txt"}) {
        QFile file(folder.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    const QByteArray start = folder.filePath("paths").toUtf8();
    put("open " + start + "/in|");
    run(Command::PathCompletion);
    QCOMPARE(offered(), QStringList({"index.txt", "inner one/"}));
    key(Qt::Key_Down);
    key(Qt::Key_Return);
    QCOMPARE(shown(), "open " + start + "/inner one/|");
    run(Command::PathCompletion);
    QCOMPARE(offered(), QStringList({"deep/", "file.txt"}));
    // Typing on narrows, and a folder typed to its end shows what is in it.
    type("de");
    QCOMPARE(offered(), QStringList({"deep/"}));
    put(start + "|");
    run(Command::PathCompletion);
    type("/");
    QStringList all{"index.txt", "inner one/", "me.txt"};
#ifdef Q_OS_WIN
    all.prepend(".hidden");  // a name with a dot hides nothing there
#endif
    QCOMPARE(offered(), all);
    // From the folder of the file.
    QVERIFY(m_window->fileCommands()->openPath(folder.filePath("paths/me.txt")));
    area()->setFocus();
    type("\"ind");
    key(Qt::Key_Escape);
    run(Command::PathCompletion);
    QCOMPARE(offered(), QStringList({"index.txt"}));
    key(Qt::Key_Tab);
    QCOMPARE(shown(), QByteArray("\"index.txt|"));
    area()->send(SCI_SETSAVEPOINT);
}

void TestAutoCompletion::theParametersOfAFunction()
{
    const ParameterBox *box = completion()->box();
    put("|", "cpp");
    type("strncpy(");
    QVERIFY(box->isVisible());
    const QString first = box->text();
    QVERIFY2(first.contains("strncpy(<b>"), qPrintable(first));
    type("a, ");
    QVERIFY(box->text() != first);
    QVERIFY2(box->text().contains(", <b>"), qPrintable(box->text()));
    // A function inside it, and back.
    const QString second = box->text();
    type("abs(");
    QVERIFY(box->text().contains("abs("));
    type("1)");
    QCOMPARE(box->text(), second);
    type(")");
    QVERIFY(!box->isVisible());
    // By command, and the caret moves.
    put("strncpy(a, \"x,(\", |3);", "cpp");
    run(Command::ParametersHint);
    QVERIFY(box->isVisible());
    const QString third = box->text();
    key(Qt::Key_Home);
    QTRY_VERIFY(!box->isVisible());
    QVERIFY(third.contains(", <b>") && third != second);
    change([](CompletionRules &rules) { rules.showsParameters = false; });
    put("|", "cpp");
    type("strncpy(");
    QVERIFY(!box->isVisible());
}

void TestAutoCompletion::severalForms()
{
    const ParameterBox *box = completion()->box();
    const QString language = QStringLiteral("sql");
    const KnownWords &words = knownWords(language);
    const auto several = std::find_if(words.words.begin(), words.words.end(), [](const KnownWord &word) { return word.isFunction && word.forms.size() > 2; });
    QVERIFY(several != words.words.end());
    put("|", "sql");
    type(several->name + "(");
    QVERIFY(box->isVisible());
    const QString first = box->text();
    run(Command::ParametersNext);
    QVERIFY(box->text() != first);
    run(Command::ParametersPrevious);
    QCOMPARE(box->text(), first);
    run(Command::ParametersPrevious);  // from the first to the last
    QVERIFY(box->text() != first);
}

void TestAutoCompletion::signsAreClosed_data()
{
    QTest::addColumn<QString>("language");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QString>("typed");  // "~" is Backspace
    QTest::addColumn<QByteArray>("after");
    QTest::newRow("a pair") << "normal" << QByteArray("|") << "(" << QByteArray("(|)");
    QTest::newRow("typed over") << "normal" << QByteArray("|") << "(a)" << QByteArray("(a)|");
    QTest::newRow("inside each other") << "normal" << QByteArray("|") << "([{a}])" << QByteArray("([{a}])|");
    QTest::newRow("removed") << "normal" << QByteArray("|") << "(~" << QByteArray("|");
    QTest::newRow("only right between them") << "normal" << QByteArray("|") << "(a~~" << QByteArray("|");
    QTest::newRow("a typed sign stays") << "normal" << QByteArray("(|)") << "~" << QByteArray("|)");
    QTest::newRow("an own closing sign") << "normal" << QByteArray("(a|)") << ")" << QByteArray("(a)|)");
    QTest::newRow("a quote") << "normal" << QByteArray("|") << "\"a\"" << QByteArray("\"a\"|");
    QTest::newRow("in a word") << "normal" << QByteArray("don|") << "'t" << QByteArray("don't|");
    QTest::newRow("right before a word") << "normal" << QByteArray("|word") << "\"" << QByteArray("\"|word");
    QTest::newRow("an open quote") << "normal" << QByteArray("\"a |") << "\"" << QByteArray("\"a \"|");
    QTest::newRow("an own pair") << "normal" << QByteArray("|") << "%a" << QByteArray("%a|&");
    QTest::newRow("a tag") << "html" << QByteArray("|") << "<b>" << QByteArray("<b>|</b>");
    QTest::newRow("a tag with more") << "xml" << QByteArray("<part number=\"1\"|") << ">" << QByteArray("<part number=\"1\">|</part>");
    QTest::newRow("a tag without an end") << "html" << QByteArray("<br|") << ">" << QByteArray("<br>|");
    QTest::newRow("a tag that is closed") << "xml" << QByteArray("<a/|") << ">" << QByteArray("<a/>|");
    QTest::newRow("an end tag") << "html" << QByteArray("<b></b|") << ">" << QByteArray("<b></b>|");
    QTest::newRow("a comment") << "html" << QByteArray("<!-- <b| -->") << ">" << QByteArray("<!-- <b>| -->");
    QTest::newRow("no tags in this language") << "cpp" << QByteArray("a<b|") << ">" << QByteArray("a<b>|");
}

void TestAutoCompletion::signsAreClosed()
{
    QFETCH(const QString, language);
    QFETCH(const QByteArray, before);
    QFETCH(const QString, typed);
    QFETCH(const QByteArray, after);
    change([](CompletionRules &rules) {
        rules.suggests = false;
        rules.closes.fill(true);
        rules.closesTags = true;
        rules.ownPairs[1] = {"%", "&"};
    });
    put(before, language);
    for (const QChar each : typed) {
        if (each == u'~')
            key(Qt::Key_Backspace);
        else
            type(each);
    }
    QCOMPARE(shown(), after);
}

void TestAutoCompletion::aClosedSignIsOneStep()
{
    change([](CompletionRules &rules) { rules.closes[0] = true; });
    put("a |");
    type("(");
    area()->send(SCI_UNDO);
    QCOMPARE(shown(), QByteArray("a |"));
    type("[");
    QCOMPARE(shown(), QByteArray("a [|"));  // each kind of its own
    // Around the selection, which stays.
    put("a word|");
    area()->send(SCI_SETSEL, 2, 6);
    type("(");
    QCOMPARE(document()->bytes(), QByteArray("a (word)"));
    QCOMPARE(area()->send(SCI_GETSELECTIONSTART), 3);
    QCOMPARE(area()->send(SCI_GETSELECTIONEND), 7);
    area()->send(SCI_UNDO);
    QCOMPARE(document()->bytes(), QByteArray("a word"));
    QVERIFY(!document()->isUnsaved());
}

void TestAutoCompletion::severalCaretsGetNothing()
{
    change([](CompletionRules &rules) { rules.closes.fill(true); });
    put("word a |");
    area()->send(SCI_SETSELECTION, 4, 4);
    area()->send(SCI_ADDSELECTION, 7, 7);
    type("(w");
    QCOMPARE(document()->bytes(), QByteArray("word(w a (w"));
    QVERIFY(offered().isEmpty());
}

void TestAutoCompletion::typingNeverWaits()
{
    for (const int megabytes : {9, 200}) {
        QByteArray text;
        text.reserve(static_cast<qsizetype>(megabytes) * 1'000'000 + 100);
        for (int index = 0; text.size() < static_cast<qsizetype>(megabytes) * 1'000'000; ++index)
            text += "word" + QByteArray::number(index % 100'000) + (index % 12 == 0 ? '\n' : ' ');
        document()->setTextFromFile(text);
        text.clear();
        area()->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(area()->send(SCI_GETLENGTH)));
        area()->send(SCI_SCROLLCARET);
        QCoreApplication::processEvents();
        for (const char *typed : {" ", "w", "o", "r", "d", "9", " ", "x", "y", "z"}) {
            QElapsedTimer timer;
            timer.start();
            type(typed);
            const qint64 passed = timer.elapsed();
            qInfo("%d MB, \"%s\": %lld ms", megabytes, typed, passed);
            QVERIFY(passed < 1000);
        }
        type(" word9");
        QVERIFY(!offered().isEmpty());
    }
    document()->setTextFromFile({});
}

void TestAutoCompletion::theSettings()
{
    QVERIFY(completion()->rules() == CompletionRules());
    Appearance appearance(*m_settings, Theme::Light);
    Preferences preferences(*m_window, appearance, *m_settings);
    preferences.open();
    auto *page = qobject_cast<CompletionPage *>(preferences.window()->section(10));
    QVERIFY(page != nullptr && !page->hasChanges());
    page->typingBoxes()[2]->click();
    page->kindChoice()->button(1)->click();
    page->fromField()->setValue(3);
    page->closingBoxes()[1]->click();
    page->closingBoxes()[5]->click();
    page->pairFields()[2].open->setText("<");
    page->pairFields()[2].close->setText(">");
    CompletionRules expected;
    expected.hasShortList = true;
    expected.kind = CompletionRules::Kind::Words;
    expected.fromCharacter = 3;
    expected.closes[1] = true;
    expected.closesTags = true;
    expected.ownPairs[2] = {"<", ">"};
    QVERIFY(completion()->rules() == expected);
    QVERIFY(page->hasChanges());
    preferences.window()->apply();
    QVERIFY(!page->hasChanges());
    QVERIFY(keptCompletionRules(m_settings.get()) == expected);
    page->typingBoxes()[0]->click();
    QVERIFY(!page->fromField()->isEnabled());
    page->revert();
    QVERIFY(completion()->rules() == expected);
    page->restoreDefaults();
    QVERIFY(completion()->rules() == CompletionRules());
    page->revert();
    preferences.window()->close();
    area()->setFocus();
    // From the third character.
    put("wonderful |");
    type("wo");
    QVERIFY(offered().isEmpty());
    type("n");
    QCOMPARE(offered(), QStringList({"wonderful"}));
}

QTEST_MAIN(TestAutoCompletion)

#include "test_auto_completion.moc"
