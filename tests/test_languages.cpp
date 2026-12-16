#include "documents/document.h"
#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/file_dialogs.h"
#include "documents/language_menu.h"
#include "documents/languages.h"
#include "main_window.h"

#include <QAction>
#include <QFile>
#include <QMenuBar>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_languages.cpp 0.1.65

// --- Version history ----------------------------------------------------
// v0.1.65: Markdown, Dart, Zig and F#
// v0.1.57: The file types of the dialogs
// v0.0.16: Initial release

using namespace chrono_text;

class TestLanguages : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theShippedFileHasEveryLanguage();
    void recognition_data();
    void recognition();
    void theMenuHasTheLettersInOrder();
    void openingAFileShowsItsLanguage();
    void aChosenLanguageSticksThroughSaveAs();
    void saveAsRecognisesAnUnchosenLanguage();
    void aChosenLanguageSurvivesARestart();

private:
    QString path(const QString &name) const { return m_folder->filePath(name); }
    void writeFile(const QString &file, const QByteArray &bytes)
    {
        QFile out(file);
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(bytes);
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<MainWindow> m_window;
};

void TestLanguages::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);  // never the user's own langs.xml
}

void TestLanguages::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_window = std::make_unique<MainWindow>();
    m_window->fileCommands()->setAsker([](QWidget *, const Question &question) { return question.answers.front(); });
}

void TestLanguages::cleanup()
{
    m_window.reset();
    m_folder.reset();
}

void TestLanguages::theShippedFileHasEveryLanguage()
{
    const auto &read = languages::extensionsFromFile();
    QCOMPARE(read.size(), std::size_t(100));
    for (const LanguageInfo &language : languages::all()) {
        const bool inFile = std::any_of(read.begin(), read.end(), [&](const auto &entry) { return entry.name == language.name; });
        QVERIFY2(inFile, qPrintable(language.name));
    }
}

void TestLanguages::recognition_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QString>("language");
    QTest::newRow("extension") << "main.cpp" << QByteArray() << "cpp";
    QTest::newRow("Markdown") << "README.md" << QByteArray() << "markdown";
    QTest::newRow("Dart") << "main.dart" << QByteArray() << "dart";
    QTest::newRow("Zig") << "build.zig.zon" << QByteArray() << "zig";
    QTest::newRow("F#") << "Program.fs" << QByteArray() << "fsharp";
    QTest::newRow("upper case") << "MAIN.PY" << QByteArray() << "python";
    QTest::newRow("later wins") << "paper.tex" << QByteArray() << "tex";
    QTest::newRow("txt by first line") << "notes.txt" << QByteArray("#!/bin/sh") << "bash";
    QTest::newRow("txt") << "notes.txt" << QByteArray("hello") << "normal";
    QTest::newRow("makefile") << "Makefile" << QByteArray() << "makefile";
    QTest::newRow("cmake") << "CMakeLists.txt" << QByteArray() << "cmake";
    QTest::newRow("pkgbuild") << "PKGBUILD" << QByteArray() << "bash";
    QTest::newRow("shebang sh") << "run" << QByteArray("\n  #!/usr/bin/env bash\n") << "bash";
    QTest::newRow("shebang python") << "tool" << QByteArray("#!/usr/bin/python3") << "python";
    QTest::newRow("shebang node") << "tool" << QByteArray("#!/usr/bin/node") << "javascript.js";
    QTest::newRow("shebang other") << "tool" << QByteArray("#!/usr/bin/awk") << "normal";
    QTest::newRow("xml") << "data" << QByteArray("\xEF\xBB\xBF<?xml version=\"1.0\"?>") << "xml";
    QTest::newRow("html") << "page" << QByteArray("<!DOCTYPE html>") << "html";
    QTest::newRow("php") << "page" << QByteArray("<? echo 1; ?>") << "php";
    QTest::newRow("nothing") << "readme" << QByteArray("hello") << "normal";
}

void TestLanguages::recognition()
{
    QFETCH(QString, name);
    QFETCH(QByteArray, text);
    QFETCH(QString, language);
    QCOMPARE(languages::recognise(path(name), text), language);
}

void TestLanguages::theMenuHasTheLettersInOrder()
{
    QMenu *menu = nullptr;
    for (QAction *top : m_window->menuBar()->actions()) {
        if (top->text() == QStringLiteral("&Language"))
            menu = top->menu();
    }
    QVERIFY(menu != nullptr);
    QStringList texts;
    for (QAction *action : menu->actions())
        texts << (action->isSeparator() ? QStringLiteral("|") : action->text());
    QCOMPARE(texts, QStringList({"None (Normal Text)", "|", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "KIXtart", "L", "M",
                                 "N", "O", "P", "R", "S", "T", "V", "XML", "YAML", "Zig", "|", "User Defined Language", "User-Defined"}));
    QVERIFY(m_window->languageMenuItems()->action("normal")->isChecked());
    QVERIFY(!menu->actions().back()->isEnabled());  // the User Defined Languages come later
}

void TestLanguages::openingAFileShowsItsLanguage()
{
    writeFile(path("script.py"), "print(1)\n");
    Document *document = m_window->fileCommands()->openPath(path("script.py"));
    QCOMPARE(document->language(), QString("python"));
    QVERIFY(m_window->languageMenuItems()->action("python")->isChecked());
    QCOMPARE(m_window->documentStatusBar()->fieldTexts().front(), QString("Python file"));
}

void TestLanguages::aChosenLanguageSticksThroughSaveAs()
{
    Document *document = m_window->documentTabs()->current();
    m_window->languageMenuItems()->action("sql")->trigger();
    QCOMPARE(m_window->documentStatusBar()->fieldTexts().front(), QString("Structured Query Language file"));
    FileDialogs dialogs;
    dialogs.chooseSavePath = [this](QWidget *, const QString &, const QString &, bool, const SaveTypes &) { return SaveChoice{path("query.py"), false}; };
    m_window->fileCommands()->setFileDialogs(dialogs);
    QVERIFY(m_window->fileCommands()->saveAs(document));
    QCOMPARE(document->language(), QString("sql"));
}

void TestLanguages::saveAsRecognisesAnUnchosenLanguage()
{
    Document *document = m_window->documentTabs()->current();
    FileDialogs dialogs;
    dialogs.chooseSavePath = [this](QWidget *, const QString &, const QString &, bool, const SaveTypes &) { return SaveChoice{path("page.html"), false}; };
    m_window->fileCommands()->setFileDialogs(dialogs);
    QVERIFY(m_window->fileCommands()->saveAs(document));
    QCOMPARE(document->language(), QString("html"));
}

void TestLanguages::aChosenLanguageSurvivesARestart()
{
    const QString backup = path("backup");
    writeFile(path("notes.txt"), "x");
    {
        MainWindow first(nullptr, backup);
        Document *document = first.fileCommands()->openPath(path("notes.txt"));
        first.languageMenuItems()->action("yaml")->trigger();
        QVERIFY(document->isLanguageChosen());
        QCloseEvent event;
        QCoreApplication::sendEvent(&first, &event);
    }
    MainWindow second(nullptr, backup);
    Document *kept = second.documentTabs()->documents().back();
    QCOMPARE(kept->language(), QString("yaml"));
    QVERIFY(kept->isLanguageChosen());
}

QTEST_MAIN(TestLanguages)
#include "test_languages.moc"
