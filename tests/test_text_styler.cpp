#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/languages.h"
#include "documents/lexer_setup.h"
#include "documents/text_styler.h"
#include "main_window.h"

#include <ILexer.h>
#include <Lexilla.h>
#include <ScintillaEditBase.h>
#include <Scintilla.h>
#include <SciLexer.h>

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_text_styler.cpp 0.0.20

// --- Version history ----------------------------------------------------
// v0.0.20: Initial release

using namespace chrono_text;

class TestTextStyler : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void cppIsColouredAsTheThemeSays();
    void keywordsGetTheirStyles();
    void theThemesExtraWordsAndSubstylesCount();
    void normalTextHasTheDefaultStyleEverywhere();
    void choosingALanguageColoursAtOnce();
    void theDarkThemeColoursEveryTab();
    void aMissingFontBecomesNotoSansMono();
    void everyLanguagesLexerExists();

private:
    Document *openWith(const QString &name, const QByteArray &text);
    static Scintilla::sptr_t colour(int rgb) { return ((rgb >> 16) & 0xFF) | (rgb & 0xFF00) | ((rgb & 0xFF) << 16); }
    // The text area colours what it draws; a test that draws nothing asks for it.
    static int styleAt(Document *document, int position)
    {
        document->textArea()->send(SCI_COLOURISE, 0, -1);
        return static_cast<int>(document->textArea()->send(SCI_GETSTYLEINDEXAT, static_cast<Scintilla::uptr_t>(position)));
    }
    static QByteArray lexerOf(Document *document)
    {
        QByteArray name(64, '\0');
        name.resize(static_cast<qsizetype>(document->textArea()->send(SCI_GETLEXERLANGUAGE, 0, reinterpret_cast<Scintilla::sptr_t>(name.data()))));
        return name;
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<MainWindow> m_window;
};

void TestTextStyler::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);  // never the user's own themes
}

void TestTextStyler::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_window = std::make_unique<MainWindow>();
}

void TestTextStyler::cleanup()
{
    m_window.reset();
    m_folder.reset();
    QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/chrono-text/stylers.xml");
}

Document *TestTextStyler::openWith(const QString &name, const QByteArray &text)
{
    QFile file(m_folder->filePath(name));
    if (!file.open(QIODevice::WriteOnly))
        return nullptr;
    file.write(text);
    file.close();
    return m_window->fileCommands()->openPath(file.fileName());
}

void TestTextStyler::cppIsColouredAsTheThemeSays()
{
    Document *document = openWith("main.cpp", "int x; // note\n");
    ScintillaEditBase *area = document->textArea();
    QCOMPARE(lexerOf(document), QByteArray("cpp"));
    QCOMPARE(area->send(SCI_STYLEGETFORE, SCE_C_WORD), colour(0x0000FF));
    QCOMPARE(area->send(SCI_STYLEGETBOLD, SCE_C_WORD), Scintilla::sptr_t(1));
    QCOMPARE(area->send(SCI_STYLEGETFORE, SCE_C_COMMENTLINE), colour(0x008000));
    QCOMPARE(area->send(SCI_STYLEGETFORE, SCE_C_WORD2), colour(0x8000FF));
    QCOMPARE(area->send(SCI_STYLEGETBACK, STYLE_DEFAULT), colour(0xFFFFFF));
    QCOMPARE(area->send(SCI_STYLEGETSIZE, STYLE_DEFAULT), Scintilla::sptr_t(10));
}

void TestTextStyler::keywordsGetTheirStyles()
{
    Document *document = openWith("main.cpp", "if (x) return; int y;\n");
    QCOMPARE(styleAt(document, 0), SCE_C_WORD);      // "if" is instre1
    QCOMPARE(styleAt(document, 15), SCE_C_WORD2);    // "int" is type1
    QCOMPARE(styleAt(document, 4), SCE_C_IDENTIFIER);
}

void TestTextStyler::theThemesExtraWordsAndSubstylesCount()
{
    // The user's own stylers.xml: the shipped one with extra words for INSTRUCTION WORD and USER KEYWORDS 1.
    QFile shipped(":/data/themes/stylers.xml");
    QVERIFY(shipped.open(QIODevice::ReadOnly));
    QByteArray theme = shipped.readAll();
    const QByteArray instruction = R"(fontStyle="1" fontSize="" keywordClass="instre1" />)";
    const QByteArray userWords = R"(styleID="128" fgColor="0000FF" bgColor="FFFFFF" fontName="" fontStyle="1" fontSize="" keywordClass="substyle1" />)";
    const qsizetype cpp = theme.indexOf(R"(<LexerType name="cpp")");
    QVERIFY(cpp > 0);
    const qsizetype first = theme.indexOf(instruction, cpp);
    QVERIFY(first > 0);
    theme.replace(first, instruction.size(), R"(fontStyle="1" fontSize="" keywordClass="instre1">zork</WordsStyle>)");
    const qsizetype second = theme.indexOf(userWords, cpp);
    QVERIFY(second > 0);
    theme.replace(second, userWords.size(), R"(styleID="128" fgColor="0000FF" bgColor="FFFFFF" fontName="" fontStyle="1" fontSize="" keywordClass="substyle1">blorp</WordsStyle>)");
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/chrono-text";
    QDir().mkpath(folder);
    QFile own(folder + "/stylers.xml");
    QVERIFY(own.open(QIODevice::WriteOnly));
    own.write(theme);
    own.close();
    m_window->textStyler()->setTheme("stylers.xml");
    Document *document = openWith("main.cpp", "zork blorp other\n");
    QCOMPARE(styleAt(document, 0), SCE_C_WORD);
    QCOMPARE(styleAt(document, 5), 128);
    QCOMPARE(document->textArea()->send(SCI_STYLEGETFORE, 128), colour(0x0000FF));
    QCOMPARE(styleAt(document, 11), SCE_C_IDENTIFIER);
}

void TestTextStyler::normalTextHasTheDefaultStyleEverywhere()
{
    Document *document = openWith("notes.txt", "int x;\n");
    QCOMPARE(lexerOf(document), QByteArray());
    QCOMPARE(styleAt(document, 0), 0);
    QCOMPARE(document->textArea()->send(SCI_STYLEGETFORE, SCE_C_WORD), colour(0x000000));
}

void TestTextStyler::choosingALanguageColoursAtOnce()
{
    Document *document = openWith("notes.txt", "def f(): pass\n");
    document->setLanguage("python", true);
    QCOMPARE(lexerOf(document), QByteArray("python"));
    QCOMPARE(styleAt(document, 0), SCE_P_WORD);
}

void TestTextStyler::theDarkThemeColoursEveryTab()
{
    Document *cpp = openWith("main.cpp", "int x;\n");
    Document *plain = m_window->documentTabs()->documents().front();
    m_window->textStyler()->setTheme("DarkModeDefault.xml");
    for (Document *document : {cpp, plain}) {
        QCOMPARE(document->textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT), colour(0x3F3F3F));
        QCOMPARE(document->textArea()->send(SCI_STYLEGETFORE, STYLE_DEFAULT), colour(0xDCDCCC));
    }
}

void TestTextStyler::aMissingFontBecomesNotoSansMono()
{
    QCOMPARE(availableFont("No Such Font Anywhere"), QString("Noto Sans Mono"));
}

void TestTextStyler::everyLanguagesLexerExists()
{
    int coloured = 0;
    for (const LanguageInfo &language : languages::all()) {
        const QString lexer = lexerSetup(language.name).lexer;
        if (lexer.isEmpty())
            continue;  // Normal Text and MS-DOS Style are not coloured
        Scintilla::ILexer5 *created = CreateLexer(lexer.toUtf8().constData());
        QVERIFY2(created != nullptr, qPrintable(language.name));
        created->Release();
        ++coloured;
    }
    QCOMPARE(coloured, int(languages::all().size()) - 2);
}

QTEST_MAIN(TestTextStyler)
#include "test_text_styler.moc"
