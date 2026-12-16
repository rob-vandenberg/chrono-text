#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/languages.h"
#include "documents/lexer_setup.h"
#include "documents/text_styler.h"
#include "main_window.h"
#include "settings/theme.h"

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
// test_text_styler.cpp 0.1.65

// --- Version history ----------------------------------------------------
// v0.1.65: Markdown, Dart, Zig and F#
// v0.1.64: HTML, PHP and ASP in one text; escape sequences; Forth
// v0.1.61: Selected text keeps its color when text is selected in another window
// v0.0.22: The user's own extensions
// v0.0.21: The named global colours, light and dark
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
    void theNamedColoursAreApplied();
    void darkAndLightSwitchEveryTabAtOnce();
    void aWindowStartedDarkUsesTheDarkTheme();
    void theUsersOwnExtensionsComeFirst();

    void htmlWithItsScripts();
    void escapeSequencesColorTheText();
    void forthKnowsItsWords();
    void theDosStyleHasItsColor();
    void fourMoreLanguagesInEveryTheme();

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

void TestTextStyler::htmlWithItsScripts()
{
    const QByteArray text = "<p>\n<script>while(1);</script>\n<?php while(1); /* a */ ?>\n<% Dim a %>";
    for (const char *name : {"a.html", "a.php", "a.asp", "a.jsp"}) {
        Document *document = openWith(name, text);
        const auto at = [&](const char *word, int from = 0) { return styleAt(document, static_cast<int>(text.indexOf(word, from))); };
        QCOMPARE(at("p>"), SCE_H_TAG);
        QCOMPARE(at("while"), SCE_HJ_KEYWORD);
        QCOMPARE(at("while", static_cast<int>(text.indexOf("php"))), SCE_HPHP_WORD);
        QCOMPARE(at("Dim"), SCE_HBA_WORD);
        // Each part has its own colors of the theme.
        const auto back = [document](int style) { return document->textArea()->send(SCI_STYLEGETBACK, static_cast<Scintilla::uptr_t>(style)); };
        QCOMPARE(back(SCE_HJ_KEYWORD), colour(0xF2F4FF));
        QCOMPARE(back(SCE_HPHP_WORD), colour(0xFEFCF5));
        QCOMPARE(back(SCE_HBA_WORD), colour(0xC4F9FD));
        for (const int style : {SCE_HJ_DEFAULT, SCE_HPHP_DEFAULT, SCE_HPHP_COMMENT, SCE_HBA_DEFAULT})
            QCOMPARE(document->textArea()->send(SCI_STYLEGETEOLFILLED, static_cast<Scintilla::uptr_t>(style)), 1);
    }
}

void TestTextStyler::escapeSequencesColorTheText()
{
    Document *document = openWith("a.ans", "\x1b[31mred\x1b[0m");
    document->setLanguage("escseq");
    QCOMPARE(styleAt(document, 5), SCE_ESCSEQ_RED_DEFAULT);
    document->setLanguage("errorlist");
    QCOMPARE(styleAt(document, 5), SCE_ERR_ES_RED);
}

void TestTextStyler::forthKnowsItsWords()
{
    Document *document = openWith("a.forth", "BEGIN DUP UNTIL");
    document->setLanguage("forth");
    QCOMPARE(styleAt(document, 0), SCE_FORTH_CONTROL);
    QCOMPARE(styleAt(document, 6), SCE_FORTH_KEYWORD);
}

void TestTextStyler::fourMoreLanguagesInEveryTheme()
{
    struct Example {
        const char *file;
        const char *text;
        const char *lexer;
        int style;  // of the first sign
    };
    const std::vector<Example> examples{{"a.md", "# Birds", "markdown", SCE_MARKDOWN_HEADER1}, {"a.dart", "class Bird {}", "dart", SCE_DART_KW_PRIMARY},
                                        {"a.zig", "const a = 1;", "zig", SCE_ZIG_KW_PRIMARY}, {"a.fsx", "let a = 1", "fsharp", SCE_FSHARP_KEYWORD}};
    for (const Example &each : examples) {
        Document *document = openWith(each.file, each.text);
        QCOMPARE(lexerOf(document), QByteArray(each.lexer));
        QCOMPARE(styleAt(document, 0), each.style);
        QCOMPARE(document->textArea()->send(SCI_STYLEGETFORE, static_cast<Scintilla::uptr_t>(each.style)), colour(0x0000FF));
        QCOMPARE(document->textArea()->send(SCI_STYLEGETBOLD, static_cast<Scintilla::uptr_t>(each.style)), 1);
    }
    // Every shipped theme gives them the colors of its own keywords.
    for (const QString &name : text_themes::names()) {
        const TextTheme theme = text_themes::load(name);
        const auto colorOf = [&theme](const QString &language, int id) {
            const LexerTheme *lexer = theme.lexer(language);
            const auto found = std::find_if(lexer->styles.begin(), lexer->styles.end(), [id](const ThemeStyle &style) { return style.id == id; });
            return found->foreground;
        };
        const std::optional<QColor> keyword = colorOf("cpp", SCE_C_WORD);
        for (const Example &each : examples) {
            QVERIFY2(theme.lexer(each.lexer) != nullptr && theme.lexer(each.lexer)->isDerived, qPrintable(name));
            QVERIFY2(colorOf(each.lexer, each.style) == keyword, qPrintable(name));
        }
    }
}

void TestTextStyler::theDosStyleHasItsColor()
{
    Document *document = openWith("a.nfo", "words");
    QCOMPARE(document->textArea()->send(SCI_STYLEGETFORE, 0), colour(0x2E2E2E));
    QCOMPARE(document->textArea()->send(SCI_STYLEGETSIZE, 0), 10);
    QByteArray font(64, '\0');
    font.resize(static_cast<qsizetype>(document->textArea()->send(SCI_STYLEGETFONT, 0, reinterpret_cast<Scintilla::sptr_t>(font.data()))));
    QCOMPARE(QString::fromUtf8(font), availableFont("Lucida Console"));
    document->setLanguage("normal");
    QCOMPARE(document->textArea()->send(SCI_STYLEGETFORE, 0), colour(0x000000));
}

void TestTextStyler::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);  // never the user's own themes
}

void TestTextStyler::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_window = std::make_unique<MainWindow>();
    m_window->textStyler()->showDark(false);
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

// Scintilla answers a colour with its alpha as a 32-bit number.
static quint32 element(Document *document, int which)
{
    return static_cast<quint32>(document->textArea()->send(SCI_GETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(which)));
}

static quint32 opaque(int rgb)
{
    return static_cast<quint32>(((rgb >> 16) & 0xFF) | (rgb & 0xFF00) | ((rgb & 0xFF) << 16)) | 0xFF000000U;
}

void TestTextStyler::theNamedColoursAreApplied()
{
    Document *document = m_window->documentTabs()->current();
    QCOMPARE(document->textArea()->send(SCI_GETCARETLINEVISIBLE), Scintilla::sptr_t(1));
    QCOMPARE(element(document, SC_ELEMENT_CARET_LINE_BACK), opaque(0xE8E8FF));
    QCOMPARE(element(document, SC_ELEMENT_SELECTION_BACK), opaque(0xC0C0C0));
    QCOMPARE(element(document, SC_ELEMENT_SELECTION_INACTIVE_BACK), opaque(0xC0C0C0));
    QCOMPARE(element(document, SC_ELEMENT_SELECTION_SECONDARY_BACK), opaque(0xC0C0C0));
    QCOMPARE(element(document, SC_ELEMENT_SELECTION_ADDITIONAL_BACK), opaque(0xC0C0C0));
    QCOMPARE(element(document, SC_ELEMENT_CARET), opaque(0x8000FF));
    QCOMPARE(element(document, SC_ELEMENT_CARET_ADDITIONAL), opaque(0x404040));
    QCOMPARE(element(document, SC_ELEMENT_WHITE_SPACE), opaque(0xFFB56A));
    QCOMPARE(document->textArea()->send(SCI_STYLEGETBACK, STYLE_LINENUMBER), colour(0xE4E4E4));
}

void TestTextStyler::darkAndLightSwitchEveryTabAtOnce()
{
    Document *cpp = openWith("main.cpp", "int x;\n");
    Document *plain = openWith("notes.txt", "x\n");
    QCOMPARE(m_window->documentTabs()->count(), 2);
    m_window->textStyler()->showDark(true);
    for (Document *document : {cpp, plain}) {
        QCOMPARE(document->textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT), colour(0x3F3F3F));
        QCOMPARE(element(document, SC_ELEMENT_CARET), opaque(0x8FAF9F));
    }
    m_window->textStyler()->showDark(false);
    QCOMPARE(cpp->textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT), colour(0xFFFFFF));
    QCOMPARE(cpp->textArea()->send(SCI_STYLEGETFORE, SCE_C_WORD), colour(0x0000FF));
}

void TestTextStyler::aWindowStartedDarkUsesTheDarkTheme()
{
    const bool before = usesDarkColours();
    useDarkColours(true);
    MainWindow dark;
    useDarkColours(before);
    QCOMPARE(dark.textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT), colour(0x3F3F3F));
}

void TestTextStyler::theUsersOwnExtensionsComeFirst()
{
    // The user's own stylers.xml gives Python the extensions "h" and "pyx2".
    QFile shipped(":/data/themes/stylers.xml");
    QVERIFY(shipped.open(QIODevice::ReadOnly));
    QByteArray theme = shipped.readAll();
    const QByteArray python = R"(<LexerType name="python" desc="Python" ext="")";
    QVERIFY(theme.contains(python));
    theme.replace(python, R"(<LexerType name="python" desc="Python" ext="h PYX2")");
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/chrono-text";
    QDir().mkpath(folder);
    QFile own(folder + "/stylers.xml");
    QVERIFY(own.open(QIODevice::WriteOnly));
    own.write(theme);
    own.close();
    m_window->textStyler()->setTheme("stylers.xml");
    QCOMPARE(openWith("header.h", "x\n")->language(), QString("python"));  // before langs.xml's C++
    QCOMPARE(openWith("tool.pyx2", "x\n")->language(), QString("python"));
    QCOMPARE(openWith("main.cpp", "x\n")->language(), QString("cpp"));
}

QTEST_MAIN(TestTextStyler)
#include "test_text_styler.moc"
