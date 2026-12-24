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
#include "documents/encodings.h"
#include "documents/file_commands.h"
#include "documents/languages.h"
#include "documents/questions.h"
#include "documents/text_editing.h"
#include "edit_commands/document_commands.h"
#include "edit_commands/insert_text.h"
#include "main_window.h"
#include "preferences.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "search/internet_search.h"
#include "settings/appearance.h"
#include "settings_pages/search_page.h"
#include "chrono/regional_formats/c_regional_formats.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAbstractButton>
#include <QAction>
#include <QButtonGroup>
#include <QClipboard>
#include <QComboBox>
#include <QDir>
#include <QLineEdit>
#include <QMimeData>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#ifdef Q_OS_WIN
#include <io.h>
#include <sys/stat.h>
#define chmod _chmod  // which knows only the right to write
#else
#include <sys/stat.h>
#endif

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_document_commands.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.2.167: The long date of Regional Formats
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.76: Initial release

using namespace chrono_text;

// Edit › Comment/Uncomment, Insert, Copy to Clipboard, On Selection, Paste Special and Read-Only. In the texts "[" is where the selection starts and "]"
// where it ends; "|" is the caret without a selection. "¦" is a "|" of the text itself.
class TestDocumentCommands : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void comments_data();
    void comments();
    void severalCaretsGetNoComment();
    void theDate();
    void namesGoToTheClipboard();
    void theSelectedFileOpens();
    void theInternetIsSearched();
    void theSearchEngineOpensInSettings();
    void redacting();
    void htmlAndRtfComeInAsSource();
    void nullCharactersStay();
    void readOnlyKeepsTheText();
    void readOnlyIsNamedByReplace();
    void readOnlyIsKept();
    void thePermissionToWrite();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    void put(QByteArray text) const;
    QByteArray shown() const;
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    QString path(const QString &name) const { return QDir(m_folder->path()).canonicalPath() + '/' + name; }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    static QString clipboard() { return QApplication::clipboard()->text(); }
    void startWindow();

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
    std::vector<Question> m_asked;
    std::vector<QUrl> m_opened;
    QStringList m_shownFiles;
};

void TestDocumentCommands::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    startWindow();
}

void TestDocumentCommands::startWindow()
{
    m_window = std::make_unique<MainWindow>(m_settings.get(), path("backup"));
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    m_asked.clear();
    m_opened.clear();
    m_shownFiles.clear();
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_asked.push_back(question);
        return question.answers.back();
    });
    m_window->documentCommands()->setDesktop({.open = [this](const QUrl &url) { m_opened.push_back(url); return true; },
                                              .showFile = [this](const QString &file) { m_shownFiles += file; }});
}

void TestDocumentCommands::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestDocumentCommands::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(path(name)).path()));
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size());
}

QByteArray TestDocumentCommands::read(const QString &name) const
{
    QFile file(path(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

void TestDocumentCommands::put(QByteArray text) const
{
    const qsizetype caret = text.indexOf('|');
    const qsizetype start = caret >= 0 ? caret : text.indexOf('[');
    const qsizetype end = caret >= 0 ? caret : text.indexOf(']') - 1;
    for (const char sign : {'[', ']', '|'})
        text.replace(sign, "");
    document()->setTextFromFile(text.replace("\xC2\xA6", "|"));
    if (start >= 0)
        area()->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(end), start);
}

QByteArray TestDocumentCommands::shown() const
{
    QByteArray text = document()->bytes();
    const auto caret = area()->send(SCI_GETCURRENTPOS);
    const auto anchor = area()->send(SCI_GETANCHOR);
    return caret == anchor ? text.insert(caret, '|') : text.insert(caret, ']').insert(anchor, '[');
}

void TestDocumentCommands::comments_data()
{
    QTest::addColumn<QString>("language");
    QTest::addColumn<Command>("command");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("after");
    const auto row = [](const char *name, const char *language, Command command, const char *before, const char *after) {
        QTest::newRow(name) << QString(language) << command << QByteArray(before) << QByteArray(after);
    };
    using enum Command;
    row("toggle on", "cpp", ToggleLineComment, "\ta|b\n", "\t// a|b\n");
    row("toggle off", "cpp", ToggleLineComment, "\t// a|b\n", "\ta|b\n");
    row("toggle off, no blank", "cpp", ToggleLineComment, "\t//|ab\n", "\t|ab\n");
    row("toggle off, caret in the sign", "cpp", ToggleLineComment, "  /|/ ab\n", "  |ab\n");
    row("toggle each", "python", ToggleLineComment, "[a\n# b\n\n  c\n]d", "[# a\nb\n\n  # c\n]d");
    row("toggle an empty line", "cpp", ToggleLineComment, "a\n|\n", "a\n|\n");
    row("add twice", "cpp", AddLineComment, "// a|", "// // a|");
    row("remove one", "cpp", RemoveLineComment, "//   // a|", "  // a|");
    row("remove none", "cpp", RemoveLineComment, "a| // b", "a| // b");
    row("capitals", "batch", ToggleLineComment, "rem dir|", "dir|");
    row("a word that starts so", "batch", ToggleLineComment, "remove|", "REM remove|");
    row("the sign alone", "batch", RemoveLineComment, "REM|", "|");
    row("Fortran, fixed form", "fortran77", ToggleLineComment, "      X = 1|", "C       X = 1|");
    row("Fortran, back", "fortran77", ToggleLineComment, "c       X = 1|", "      X = 1|");
    row("BaanC", "baanc", AddLineComment, "[  a\n\nb]", "[\xC2\xA6   a\n\xC2\xA6\n\xC2\xA6 b]");
    row("HTML, toggle", "html", ToggleLineComment, "  a|b  \n", "  <!-- a|b -->  \n");
    row("HTML, back", "html", ToggleLineComment, "  <!-- a|b -->  \n", "  a|b  \n");
    row("CSS, each line", "css", AddLineComment, "[a\nb\n]", "[/* a */\n/* b */\n]");
    row("CSS, only one sign", "css", RemoveLineComment, "/* a|\n", "/* a|\n");
    row("no sign", "normal", ToggleLineComment, "a|", "a|");
    row("no sign, block", "json", AddBlockComment, "[a]", "[a]");

    row("block", "cpp", AddBlockComment, "a [b\nc] d", "a /* [b\nc] */ d");
    row("block, whole lines", "cpp", AddBlockComment, "[a\nb\n]c", "/* [a\nb] */\nc");
    row("block, the line", "cpp", AddBlockComment, "  a|b  ", "  /* a|b */  ");
    row("block, an empty line", "cpp", AddBlockComment, " |\n", " |\n");
    row("block, per line", "python", AddBlockComment, "[a\nb]", "[# a\n# b]");
    row("no block", "cpp", RemoveBlockComment, "/* a */ b|c /* d */", "/* a */ b|c /* d */");
    row("unblock", "cpp", RemoveBlockComment, "x /* [b\nc] */ d", "x [b\nc] d");
    row("unblock, the caret", "cpp", RemoveBlockComment, "/* a */ /*b|c*/ d", "/* a */ b|c d");
    row("unblock, the signs selected", "cpp", RemoveBlockComment, "x [/* a */ ]y", "x [a ]y");
    row("unblock, the innermost", "cpp", RemoveBlockComment, "/* a /* b| */ c */", "/* a b| c */");
    row("unblock, the outer one", "cpp", RemoveBlockComment, "/* a /* b */ c| */", "a /* b */ c|");
    row("unblock, another starts", "cpp", RemoveBlockComment, "/* a| /* b */", "a| /* b");
    row("unblock, the same signs", "smalltalk", RemoveBlockComment, "\"a\" x| \"b\"", "\"a\" x| \"b\"");
    row("unblock, quotes", "smalltalk", RemoveBlockComment, "\"a\" \"b| c\"", "\"a\" b| c");
    row("unblock, letters", "autoit", RemoveBlockComment, "#cs\na|\n#ce", "\na|\n");
    row("unblock, per line", "python", RemoveBlockComment, "# a|", "a|");
}

void TestDocumentCommands::comments()
{
    QFETCH(const QString, language);
    QFETCH(const Command, command);
    QFETCH(const QByteArray, before);
    QFETCH(QByteArray, after);
    put(before);
    document()->setLanguage(language);
    const QByteArray old = document()->bytes();
    run(command);
    QCOMPARE(shown(), after.replace("\xC2\xA6", "|"));
    QCOMPARE(document()->isUnsaved(), document()->bytes() != old);
    area()->send(SCI_UNDO);
    QCOMPARE(document()->bytes(), old);
}

void TestDocumentCommands::severalCaretsGetNoComment()
{
    put("a\nb\n");
    document()->setLanguage("cpp");
    area()->send(SCI_SETSELECTION, 0, 0);
    area()->send(SCI_ADDSELECTION, 2, 2);
    for (const Command command : {Command::ToggleLineComment, Command::AddBlockComment, Command::RemoveBlockComment})
        run(command);
    QCOMPARE(document()->bytes(), QByteArray("a\nb\n"));
}

void TestDocumentCommands::theDate()
{
    const QDateTime moment(QDate(2026, 12, 6), QTime(9, 5, 7));
    CRegionalFormats regionalFormats(QLocale("nl_NL"));
    QCOMPARE(dateAndTime(moment, regionalFormats, false, true), QString("09:05 ") + regionalFormats.date(moment.date()));
    QCOMPARE(dateAndTime(moment, regionalFormats, false, false), regionalFormats.date(moment.date()) + " 09:05");
    // The computer's long date, with the names in the language of the program.
    CRegionalFormats::setProgramLanguage("en_US");
    QCOMPARE(dateAndTime(moment, regionalFormats, true, true), QString("09:05 Sunday 6 December 2026"));
    CRegionalFormats::setProgramLanguage(QString());
    QCOMPARE(dateAndTime(moment, "dddd d MMMM yyyy, HH:mm:ss"), QString("Sunday 6 December 2026, 09:05:07"));

    QCOMPARE(m_window->textEditing()->typing().dateFormat, QString("yyyy-MM-dd HH:mm:ss"));
    TypingRules rules;
    rules.dateFormat = "'on' yyyy";
    m_window->textEditing()->setTyping(rules);
    const QByteArray on = "on " + QByteArray::number(QDate::currentDate().year());
    put("a\nb");
    area()->send(SCI_SETSELECTION, 1, 1);
    area()->send(SCI_ADDSELECTION, 3, 2);  // the b is replaced
    run(Command::InsertOwnDate);
    QCOMPARE(document()->bytes(), "a" + on + "\n" + on);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 2);
    area()->send(SCI_UNDO);
    QCOMPARE(document()->bytes(), QByteArray("a\nb"));
    put("|");
    run(Command::InsertShortDate);
    QVERIFY(document()->bytes().size() > 8 && document()->bytes().indexOf(':') < 3);

    keepTypingRules(*m_settings, rules);
    QVERIFY(keptTypingRules(m_settings.get()) == rules);
}

void TestDocumentCommands::namesGoToTheClipboard()
{
    write("one.txt", "");
    write("two.txt", "");
    m_window->fileCommands()->openPath(path("one.txt"));
    m_window->fileCommands()->openPath(path("two.txt"));
    run(Command::CopyFilePath);
    QCOMPARE(clipboard(), shownPath(path("two.txt")));
    run(Command::CopyFileName);
    QCOMPARE(clipboard(), QString("two.txt"));
    run(Command::CopyFolder);
    QCOMPARE(clipboard(), shownPath(QFileInfo(path("two.txt")).path()));
    m_window->fileCommands()->newFile();
    run(Command::CopyAllFileNames);
    QCOMPARE(clipboard(), QString("one.txt\ntwo.txt\nnew 1"));
    run(Command::CopyAllFilePaths);
    QCOMPARE(clipboard(), shownPath(path("one.txt")) + '\n' + shownPath(path("two.txt")) + "\nnew 1");
    run(Command::CopyFilePath);
    QCOMPARE(clipboard(), QString("new 1"));
    run(Command::CopyFolder);
    QVERIFY(QFileInfo(clipboard()).isDir());
}

void TestDocumentCommands::theSelectedFileOpens()
{
    write("start.txt", "x");
    write("sub/a b.txt", "found\n");
    write("sub/c.txt", "c\n");
    Document *start = m_window->fileCommands()->openPath(path("start.txt"));
    const auto use = [&](const QByteArray &text, Command command) {
        m_window->documentTabs()->setCurrent(start);
        put(text);
        run(command);
    };
    use("[ sub/a b.txt ]", Command::OpenSelectedFile);
    QCOMPARE(document()->path(), path("sub/a b.txt"));
    use("#include \"sub/c|.txt\"", Command::OpenSelectedFile);
    QCOMPARE(document()->path(), path("sub/c.txt"));
    qputenv("CHRONO_TEST_FOLDER", path("sub").toUtf8());
    use("[${CHRONO_TEST_FOLDER}/a b.txt]", Command::OpenSelectedFile);
    QCOMPARE(document()->path(), path("sub/a b.txt"));
    use("$CHRONO_TEST_FOLDER/c.txt|", Command::OpenSelectedFolder);
    QCOMPARE(m_shownFiles, QStringList({path("sub/c.txt")}));
    QVERIFY(m_opened.empty());
    use("sub|", Command::OpenSelectedFile);
    QVERIFY(m_opened.size() == 1 && m_opened[0] == QUrl::fromLocalFile(path("sub")));
    use("~|", Command::OpenSelectedFile);
    QVERIFY(m_opened.size() == 2 && m_opened[1] == QUrl::fromLocalFile(QDir::homePath()));
    QVERIFY(m_asked.empty());
    for (const Command command : {Command::OpenSelectedFile, Command::OpenSelectedFolder}) {
        use("sub/gone.txt|", command);
        QCOMPARE(m_asked.back().text, QString("\"%1\" doesn't exist.").arg(shownPath(path("sub/gone.txt"))));
    }
    QVERIFY(!QFileInfo::exists(path("sub/gone.txt")));
    use("  |  ", Command::OpenSelectedFile);
    QCOMPARE(m_asked.size(), std::size_t(2));
    QCOMPARE(document(), start);
}

void TestDocumentCommands::theInternetIsSearched()
{
    FindSettings settings;
    const auto address = [&settings](const QString &words) { return internetSearch(settings, words).toString(QUrl::FullyEncoded); };
    QCOMPARE(address("C++ & C#"), QString("https://www.google.com/search?q=C%2B%2B%20%26%20C%23"));
    settings.searchEngine = FindSettings::SearchEngine::DuckDuckGo;
    QCOMPARE(address(QString::fromUtf8("100% \xC3\xA9=?")), QString("https://duckduckgo.com/?q=100%25%20%C3%A9%3D%3F"));
    settings.searchEngine = FindSettings::SearchEngine::OwnAddress;
    settings.ownSearchAddress = "https://example.com/find/$(CURRENT_WORD)?lang=en";
    QCOMPARE(address("a/b"), QString("https://example.com/find/a%2Fb?lang=en"));
    for (const QString &wrong : {QString(), QString("example.com/$(CURRENT_WORD)"), QString("file:///etc/$(CURRENT_WORD)"), QString("https://")}) {
        settings.ownSearchAddress = wrong;
        QVERIFY(internetSearch(settings, "a").isEmpty());
    }

    put("one tw|o three");
    run(Command::SearchOnInternet);
    put("one [two\n three]");
    run(Command::SearchOnInternet);
    QCOMPARE(m_opened.size(), std::size_t(2));
    QCOMPARE(m_opened[0].toString(QUrl::FullyEncoded), QString("https://www.google.com/search?q=two"));
    QCOMPARE(m_opened[1].toString(QUrl::FullyEncoded), QString("https://www.google.com/search?q=two%20three"));
    put(" | ");
    run(Command::SearchOnInternet);
    QVERIFY(m_opened.size() == 2 && m_asked.empty());
    m_window->finder()->setSettings(settings);
    put("a|");
    run(Command::SearchOnInternet);
    QVERIFY(m_opened.size() == 2 && m_asked.size() == 1);
    QVERIFY(m_asked[0].text.contains("must start with http:// or https://"));
}

void TestDocumentCommands::theSearchEngineOpensInSettings()
{
    Appearance appearance(*m_settings, Theme::Light);
    Preferences preferences(*m_window, appearance, *m_settings);
    run(Command::ChangeSearchEngine);
    CSettingsWindow *settings = preferences.window();
    QVERIFY(settings != nullptr && settings->isVisible());
    auto *page = qobject_cast<SearchPage *>(settings->section(settings->currentSection()));
    QVERIFY(page != nullptr);
    QTRY_VERIFY(page->engineChoice()->button(1)->hasFocus());
    QVERIFY(!page->addressField()->visibleRegion().isEmpty());
    QVERIFY(page->engineChoice()->checkedId() == 1 && !page->addressField()->isEnabled());
    page->engineChoice()->button(4)->click();
    QVERIFY(page->addressField()->isEnabled());
    page->addressField()->setText("http://localhost/?q=$(CURRENT_WORD)");
    QVERIFY(page->hasChanges());
    page->save();
    const FindSettings kept = keptFindSettings(m_settings.get());
    QVERIFY(kept.searchEngine == FindSettings::SearchEngine::OwnAddress && kept.ownSearchAddress == "http://localhost/?q=$(CURRENT_WORD)");
    page->restoreDefaults();
    QVERIFY(page->engineChoice()->checkedId() == 1 && page->addressField()->text().isEmpty());
    page->revert();
    settings->close();
}

void TestDocumentCommands::redacting()
{
    put("a[b\xC3\xA9\r\n c]d");
    run(Command::RedactSelection);
    QCOMPARE(shown(), QByteArray("a[\xE2\x96\x88\xE2\x96\x88\r\n\xE2\x96\x88\xE2\x96\x88]d"));
    area()->send(SCI_UNDO);
    QCOMPARE(document()->bytes(), QByteArray("ab\xC3\xA9\r\n cd"));
    document()->setEncoding(encodings::ansi);
    put("a[bc]");
    run(Command::RedactSelection);
    QCOMPARE(shown(), QByteArray("a[##]"));
    put("ab|");
    run(Command::RedactSelection);
    QCOMPARE(document()->bytes(), QByteArray("ab"));
}

void TestDocumentCommands::htmlAndRtfComeInAsSource()
{
    auto *data = new QMimeData;
    data->setHtml("<b>a</b>\r\n");
    data->setText("a");
    data->setData("text/rtf", "{\\rtf1 a}");
    QApplication::clipboard()->setMimeData(data);
    put("x[y]z");
    run(Command::PasteHtml);
    QCOMPARE(shown(), QByteArray("x<b>a</b>\n|z"));
    put("|");
    run(Command::PasteRtf);
    QCOMPARE(shown(), QByteArray("{\\rtf1 a}|"));
    QApplication::clipboard()->setText("only text");
    put("x|");
    run(Command::PasteHtml);
    run(Command::PasteRtf);
    QCOMPARE(shown(), QByteArray("x|"));
}

void TestDocumentCommands::nullCharactersStay()
{
    const QByteArray bytes("a\0b\xFF\r\nc", 7);
    put("");
    area()->send(SCI_ADDTEXT, static_cast<Scintilla::uptr_t>(bytes.size()), reinterpret_cast<Scintilla::sptr_t>(bytes.constData()));
    area()->send(SCI_SELECTALL);
    run(Command::CopyBinary);
    QCOMPARE(document()->bytes(), bytes);
    run(Command::CutBinary);
    QCOMPARE(document()->bytes(), QByteArray());
    run(Command::PasteBinary);
    run(Command::PasteBinary);
    QCOMPARE(document()->bytes().toHex(' '), (bytes + bytes).toHex(' '));
    QApplication::clipboard()->setText("x");
    run(Command::CopyBinary);  // nothing is selected: the clipboard stays
    QCOMPARE(clipboard(), QString("x"));
}

void TestDocumentCommands::readOnlyKeepsTheText()
{
    write("a.cpp", "b red\n\ta\n\na\n");
    m_window->fileCommands()->openPath(path("a.cpp"));
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("x"));
    run(Command::ReadOnlyCurrent);
    QAction *current = m_window->actionFor(Command::ReadOnlyCurrent);
    QVERIFY(current->isChecked() && document()->isReadOnly());
    const QByteArray before = document()->bytes();
    auto *data = new QMimeData;
    data->setHtml("<b>a</b>");
    data->setText("pasted");
    data->setData("text/rtf", "{\\rtf1 a}");
    QApplication::clipboard()->setMimeData(data);
    // Every command from Undo on that changes a text.
    std::vector<Command> commands{Command::Undo, Command::Redo, Command::Cut, Command::Paste, Command::Delete, Command::Uppercase, Command::Lowercase,
                                  Command::CutBookmarkedLines, Command::ReplaceBookmarkedLines, Command::RemoveBookmarkedLines, Command::RemoveOtherLines};
    for (int command = static_cast<int>(Command::IncreaseLineIndent); command <= static_cast<int>(Command::PasteBinary); ++command) {
        const auto each = static_cast<Command>(command);
        if (each != Command::OpenSelectedFile && each != Command::OpenSelectedFolder && each != Command::SearchOnInternet && each != Command::ChangeSearchEngine)
            commands.push_back(each);
    }
    for (const bool isSelected : {false, true}) {
        for (const Command command : commands) {
            if (isSelected)
                area()->send(SCI_SETSELECTION, 9, 1);
            else
                area()->send(SCI_SETEMPTYSELECTION, 3);
            run(command);
            QVERIFY2(document()->bytes() == before, qPrintable(m_window->actionFor(command)->text()));
        }
    }
    area()->setFocus();
    for (const int key : {Qt::Key_X, Qt::Key_Delete, Qt::Key_Backspace, Qt::Key_Return, Qt::Key_Tab, Qt::Key_Backtab})
        QTest::keyClick(area(), static_cast<Qt::Key>(key));
    for (const int key : {Qt::Key_D, Qt::Key_L, Qt::Key_T, Qt::Key_V, Qt::Key_X, Qt::Key_Backspace, Qt::Key_Delete}) {
        QTest::keyClick(area(), static_cast<Qt::Key>(key), Qt::ControlModifier);
        QTest::keyClick(area(), static_cast<Qt::Key>(key), Qt::ControlModifier | Qt::ShiftModifier);
    }
    QVERIFY(document()->bytes() == before);
    for (QAction *item : m_window->findChildren<QAction *>()) {
        if (item->text().startsWith("Convert to") || item->text() == "ANSI" || item->text() == "Windows (CR LF)")
            item->trigger();
    }
    QVERIFY(document()->bytes() == before);
    QCOMPARE(document()->encoding(), QString("UTF-8"));

    // The file itself may come in again, and a save still works.
    run(Command::Save);
    QCOMPARE(read("a.cpp"), before);
    write("a.cpp", "other\n");
    m_window->fileCommands()->setAsker([](QWidget *, const Question &question) { return question.answers.front(); });
    run(Command::ReloadFromDisk);
    QCOMPARE(document()->bytes(), QByteArray("other\n"));
    run(Command::Uppercase);
    area()->send(SCI_SELECTALL);
    run(Command::Uppercase);
    QCOMPARE(document()->bytes(), QByteArray("other\n"));
    run(Command::ReadOnlyCurrent);
    QVERIFY(!current->isChecked());
    run(Command::Uppercase);
    QCOMPARE(document()->bytes(), QByteArray("OTHER\n"));
}

void TestDocumentCommands::readOnlyIsNamedByReplace()
{
    write("a.txt", "red");
    write("b.txt", "red");
    m_window->fileCommands()->openPath(path("a.txt"));
    run(Command::ReadOnlyCurrent);
    Document *readOnly = document();
    m_window->fileCommands()->openPath(path("b.txt"));
    m_window->finder()->setAsker([this](QWidget *, const Question &question) {
        m_asked.push_back(question);
        return question.answers.front();
    });
    run(Command::Replace);
    FindWindow *find = m_window->finder()->window();
    const auto press = [find](const QString &name) {
        for (QPushButton *button : find->findChildren<QPushButton *>()) {
            if (QString(button->text()).remove('&') == name)
                button->click();
        }
    };
    find->setText("red");
    find->findChild<QComboBox *>("replaceWith")->lineEdit()->setText("blue");
    press("Replace All in All Opened Documents");
    QCOMPARE(document()->bytes(), QByteArray("blue"));
    QCOMPARE(readOnly->bytes(), QByteArray("red"));
    QVERIFY(find->result()->toolTip().contains("a.txt: it is read-only."));

    run(Command::FindInFiles);
    find->setText("red");
    find->setFolder(m_folder->path());
    find->findChild<QComboBox *>("filters")->lineEdit()->setText("*.txt");
    m_asked.clear();
    press("Replace in Files");
    QTRY_VERIFY(m_asked.size() == 2);
    QVERIFY(m_asked[1].text.contains(shownPath(path("a.txt")) + ": it is read-only."));
    QCOMPARE(readOnly->bytes(), QByteArray("red"));
    QCOMPARE(read("a.txt"), QByteArray("red"));
}

void TestDocumentCommands::readOnlyIsKept()
{
    write("a.txt", "a");
    m_window->fileCommands()->openPath(path("a.txt"));
    run(Command::ReadOnlyAll);
    m_window->fileCommands()->newFile();
    QVERIFY(!m_window->actionFor(Command::ReadOnlyCurrent)->isChecked());
    QVERIFY(m_window->close());
    startWindow();
    const std::vector<Document *> documents = m_window->documentTabs()->documents();
    QCOMPARE(documents.size(), std::size_t(2));
    QVERIFY(documents[0]->isReadOnly() && !documents[1]->isReadOnly());
    QCOMPARE(documents[0]->bytes(), QByteArray("a"));
    QVERIFY(documents[0]->textArea()->send(SCI_GETREADONLY) != 0);
    run(Command::ReadOnlyAll);
    QVERIFY(documents[1]->isReadOnly() && m_window->actionFor(Command::ReadOnlyCurrent)->isChecked());
    run(Command::ClearReadOnlyAll);
    QVERIFY(!documents[0]->isReadOnly() && !documents[1]->isReadOnly() && !m_window->actionFor(Command::ReadOnlyCurrent)->isChecked());
    QVERIFY(documents[0]->textArea()->send(SCI_GETREADONLY) == 0);
}

void TestDocumentCommands::thePermissionToWrite()
{
    QAction *item = m_window->actionFor(Command::ReadOnlyPermission);
    QVERIFY(!item->isEnabled());  // a new tab has no file
    write("a.txt", "a");
    const QByteArray name = QFile::encodeName(path("a.txt"));
    QCOMPARE(chmod(name.constData(), 0664), 0);
    m_window->fileCommands()->openPath(path("a.txt"));
    QVERIFY(item->isEnabled() && !item->isChecked());
    const auto mode = [&name] {
        struct stat now{};
        return stat(name.constData(), &now) == 0 ? now.st_mode & 07777 : 0;
    };
    item->trigger();
    QCOMPARE(mode(), 0444U);
    if (QFileInfo(path("a.txt")).isWritable())
        QSKIP("root may write everything");
    QVERIFY(item->isChecked() && document()->isReadOnlyOnDisk());
    // The text can still be changed, as with typing.
    area()->send(SCI_SELECTALL);
    run(Command::CutBinary);
    QCOMPARE(document()->bytes(), QByteArray());
    run(Command::PasteBinary);
    QCOMPARE(document()->bytes(), QByteArray("a"));
    // The long date of Regional Formats.
    CRegionalFormats formats;
    formats.setFollowsSystem(CRegionalFormats::Group::Date, false);
    CRegionalFormats::Values own = formats.values();
    own.longDateFormat = "'the year' yyyy";
    formats.setValues(own);
    m_window->setRegionalFormats(formats);
    run(Command::InsertLongDate);
    QVERIFY2(document()->bytes().contains("the year 20"), document()->bytes().constData());
    item->trigger();
#ifdef Q_OS_WIN
    QCOMPARE(mode(), 0666U);
#else
    QCOMPARE(mode(), 0664U);
#endif
    QVERIFY(!item->isChecked() && m_asked.empty());
    // A file of somebody else.
    if (QFileInfo("/etc/hostname").isFile()) {
        m_window->fileCommands()->openPath("/etc/hostname");
        QVERIFY(item->isChecked());
        item->trigger();
        QVERIFY(item->isChecked());
        QCOMPARE(m_asked.size(), std::size_t(1));
        QVERIFY(m_asked[0].text.startsWith("The permission of \"/etc/hostname\" can't be changed: "));
    }
}

QTEST_MAIN(TestDocumentCommands)
#include "test_document_commands.moc"
