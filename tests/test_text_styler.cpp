#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/languages.h"
#include "settings/appearance.h"
#include "settings/installed_fonts.h"
#include "documents/lexer_setup.h"
#include "documents/part_colors.h"
#include "documents/text_styler.h"
#include "documents/text_theme.h"
#include "main_window.h"
#include "chrono_library.h"

#include <ILexer.h>
#include <Lexilla.h>
#include <ScintillaEditBase.h>
#include <Scintilla.h>
#include <SciLexer.h>

#include <QDir>
#include <QRegularExpression>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_text_styler.cpp 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: The dark theme through Appearance, as the program does
// v1.0.142: A margin without its background has that of the margin in Chrono Dark or Chrono Light
// v1.0.133: Uses the Chrono C++ library
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.116: A missing font becomes the one given, at last Cascadia Mono
// v0.2.98: A part without a color of its own has that of normal text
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
    void aMissingFontBecomesCascadiaMono();
    void everyLanguagesLexerExists();
    void theNamedColoursAreApplied();
    void aPartWithoutAColorHasThatOfNormalText_data();
    void aPartWithoutAColorHasThatOfNormalText();
    void darkAndLightSwitchEveryTabAtOnce();
    void aWindowStartedDarkUsesTheDarkTheme();
    void theUsersOwnExtensionsComeFirst();
    void aMarginWithoutItsBackgroundHasThatOfTheStandardTheme();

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
    m_window->textStyler()->setModeThemes({"classic-light.xml", "classic-dark.xml"});  // the colours these tests know
    m_window->textStyler()->showDark(false);
}

void TestTextStyler::cleanup()
{
    m_window.reset();
    m_folder.reset();
    QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/chrono-text/themes/classic-light.xml");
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
    // The user's own classic-light.xml: the shipped one with extra words for INSTRUCTION WORD and USER KEYWORDS 1.
    QFile shipped(":/data/themes/classic-light.xml");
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
    QDir().mkpath(folder + "/themes");
    QFile own(folder + "/themes/classic-light.xml");
    QVERIFY(own.open(QIODevice::WriteOnly));
    own.write(theme);
    own.close();
    m_window->textStyler()->setTheme("classic-light.xml");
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
    m_window->textStyler()->setTheme("classic-dark.xml");
    for (Document *document : {cpp, plain}) {
        QCOMPARE(document->textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT), colour(0x3F3F3F));
        QCOMPARE(document->textArea()->send(SCI_STYLEGETFORE, STYLE_DEFAULT), colour(0xDCDCCC));
    }
}

void TestTextStyler::aMissingFontBecomesCascadiaMono()
{
    QCOMPARE(availableFont("No Such Font Anywhere"), QString("Cascadia Mono"));
    const QString installed = InstalledFonts::instance().families().value(0);
    QCOMPARE(availableFont("No Such Font Anywhere", installed), installed);
    QCOMPARE(availableFont("No Such Font Anywhere", "Not Here Either"), QString("Cascadia Mono"));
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

void TestTextStyler::aPartWithoutAColorHasThatOfNormalText_data()
{
    QTest::addColumn<bool>("isDark");
    QTest::addColumn<bool>("isGone");  // the whole part, or only its colors
    QTest::newRow("light, switched off") << false << false;
    QTest::newRow("light, not in the theme") << false << true;
    QTest::newRow("dark, switched off") << true << false;
    QTest::newRow("dark, not in the theme") << true << true;
}

void TestTextStyler::aPartWithoutAColorHasThatOfNormalText()
{
    QFETCH(bool, isDark);
    QFETCH(bool, isGone);
    const QStringList parts{"Line number margin", "Bookmark margin", "Change History margin", "Change History modified", "Change History revert modified",
                            "Change History revert origin", "Change History saved", "Fold", "Fold active", "Fold margin", "White space symbol", "EOL custom color",
                            "Non-printing characters custom color", "Brace highlight style", "Bad brace colour", "Indent guideline style"};
    const QString name = isDark ? text_themes::darkDefault : text_themes::lightDefault;
    const TextTheme shipped = text_themes::load(name);
    const QColor loud(255, 0, 255);
    const auto withColors = [&](const std::optional<QColor> &color) {
        TextTheme theme = shipped;
        for (ThemeStyle &style : theme.globals) {
            if (!parts.contains(style.name))
                continue;
            style.writtenForeground = color;
            style.writtenBackground = color;
            style.countColours();
        }
        return theme;
    };
    TextTheme without = withColors(std::nullopt);
    if (isGone)
        std::erase_if(without.globals, [&parts](const ThemeStyle &style) { return parts.contains(style.name); });

    // What a window shows after these themes, one after the other.
    const auto pictureOf = [&](const std::vector<TextTheme> &themes) {
        m_window = std::make_unique<MainWindow>();
        TextStyler *styler = m_window->textStyler();
        styler->showDark(isDark);
        ShownSymbols symbols;
        symbols.hasSpacesAndTabs = symbols.hasLineEndings = symbols.hasNonPrinting = symbols.hasControl = symbols.hasIndentGuides = true;
        TextLook look = styler->look();
        look.symbols = symbols;
        look.symbolsLook.hasLineEndingColor = look.symbolsLook.hasOwnColor = true;
        styler->setLook(look);
        ScintillaEditBase *area = openWith("main.cpp", "void f()\n{\n\tif (x) {\n\t\ty = 1;\n\t}\n}\nint\u00A0z;\n")->textArea();
        area->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("// changed\n"));
        m_window->resize(700, 500);
        m_window->show();
        for (const TextTheme &theme : themes) {
            styler->showChanged(name, theme);
            QCoreApplication::processEvents();
        }
        area->send(SCI_SETCARETPERIOD, 0);
        return area->viewport()->grab().toImage();
    };
    const auto has = [](const QImage &picture, const QColor &color, int fromX, int toX) {
        for (int y = 0; y < picture.height(); ++y) {
            for (int x = fromX; x < toX; ++x) {
                if (picture.pixelColor(x, y) == color)
                    return true;
            }
        }
        return false;
    };
    QVERIFY(has(pictureOf({withColors(loud)}), loud, 0, 100));
    const QImage changed = pictureOf({withColors(loud), without});
    // Nothing is left of the theme before.
    QVERIFY(!has(changed, loud, 0, changed.width()));
    QCOMPARE(changed, pictureOf({without}));

    const ScintillaEditBase *area = m_window->textArea();
    int margins = 0;
    std::vector<int> starts;
    for (int margin = 0; margin < static_cast<int>(area->send(SCI_GETMARGINS)); ++margin) {
        starts.push_back(margins);
        margins += static_cast<int>(area->send(SCI_GETMARGINWIDTHN, static_cast<Scintilla::uptr_t>(margin)));
    }
    starts.push_back(margins);
    QVERIFY(margins > 40);
    // Below the last line: each margin has the background of that margin in the program's own theme.
    const QStringList marginNames{"Line number margin", "Bookmark margin", "Change History margin", "Fold margin"};
    for (int margin = 0; margin < static_cast<int>(marginNames.size()); ++margin) {
        for (int x = starts[margin]; x < starts[margin + 1]; ++x)
            QCOMPARE(changed.pixelColor(x, changed.height() - 3), part_colors::marginBackground(marginNames[margin], shipped.normalBackground(), shipped.normalText()));
    }
    constexpr std::size_t changes = 2;
    constexpr std::size_t folds = 3;
    for (const std::size_t margin : {changes, folds})
        QVERIFY(has(changed, shipped.normalText(), starts[margin], starts[margin + 1]));
    const auto style = [area, this](unsigned int message, int number) { return area->send(message, static_cast<Scintilla::uptr_t>(number)); };
    for (const int number : {STYLE_LINENUMBER, STYLE_BRACELIGHT, STYLE_BRACEBAD, STYLE_INDENTGUIDE}) {
        // The line numbers are a margin: they have the background of that margin in the program's own theme.
        if (number == STYLE_LINENUMBER) {
            const QColor margin = part_colors::marginBackground("Line number margin", shipped.normalBackground(), shipped.normalText());
            QCOMPARE(style(SCI_STYLEGETBACK, number), colour(static_cast<int>(margin.rgb() & 0xFFFFFF)));
        } else {
            QCOMPARE(style(SCI_STYLEGETBACK, number), style(SCI_STYLEGETBACK, STYLE_DEFAULT));
        }
        QCOMPARE(style(SCI_STYLEGETFORE, number), style(SCI_STYLEGETFORE, STYLE_DEFAULT));
    }
    // What has to be seen keeps a color.
    TextTheme bare = without;
    std::erase_if(bare.globals, [](const ThemeStyle &each) { return each.name != QLatin1String("Default Style"); });
    m_window->textStyler()->showChanged(name, bare);
    const quint32 background = opaque(static_cast<int>(shipped.normalBackground().rgb() & 0xFFFFFF));
    QVERIFY(element(m_window->documentTabs()->current(), SC_ELEMENT_SELECTION_BACK) != background);
    QVERIFY(element(m_window->documentTabs()->current(), SC_ELEMENT_CARET) != background);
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
    QSettings settings(m_folder->filePath("dark.ini"), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Dark);
    MainWindow dark;
    appearance.setTheme(Theme::Light);
    QCOMPARE(dark.textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT), colour(0x101010));  // Chrono Dark
}

void TestTextStyler::theUsersOwnExtensionsComeFirst()
{
    // The user's own classic-light.xml gives Python the extensions "h" and "pyx2".
    QFile shipped(":/data/themes/classic-light.xml");
    QVERIFY(shipped.open(QIODevice::ReadOnly));
    QByteArray theme = shipped.readAll();
    const QByteArray python = R"(<LexerType name="python" desc="Python" ext="")";
    QVERIFY(theme.contains(python));
    theme.replace(python, R"(<LexerType name="python" desc="Python" ext="h PYX2")");
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/chrono-text";
    QDir().mkpath(folder);
    QDir().mkpath(folder + "/themes");
    QFile own(folder + "/themes/classic-light.xml");
    QVERIFY(own.open(QIODevice::WriteOnly));
    own.write(theme);
    own.close();
    m_window->textStyler()->setTheme("classic-light.xml");
    QCOMPARE(openWith("header.h", "x\n")->language(), QString("python"));  // before langs.xml's C++
    QCOMPARE(openWith("tool.pyx2", "x\n")->language(), QString("python"));
    QCOMPARE(openWith("main.cpp", "x\n")->language(), QString("cpp"));
}

void TestTextStyler::aMarginWithoutItsBackgroundHasThatOfTheStandardTheme()
{
    // Chrono Dark and Chrono Light with the background tick box of the four margins off.
    const QStringList margins{"Line number margin", "Bookmark margin", "Change History margin", "Fold margin"};
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/chrono-text/themes";
    QDir().mkpath(folder);
    for (const QString &name : {QString("chrono-dark.xml"), QString("chrono-light.xml")}) {
        QFile shipped(":/data/themes/" + name);
        QVERIFY(shipped.open(QIODevice::ReadOnly));
        QString theme = QString::fromUtf8(shipped.readAll());
        for (const QString &margin : margins) {
            const QRegularExpression line("<WidgetStyle name=\"" + margin + "\"[^>]*/>");
            const QRegularExpressionMatch found = line.match(theme);
            QVERIFY(found.hasMatch());
            QString off = found.captured();
            off.remove(QRegularExpression(" colorStyle=\"\\d\""));
            off.replace("/>", "colorStyle=\"1\" />");
            theme.replace(found.capturedStart(), found.capturedLength(), off);
        }
        QFile own(folder + "/off-" + name);
        QVERIFY(own.open(QIODevice::WriteOnly));
        own.write(theme.toUtf8());
    }
    m_window->textStyler()->setModeThemes({"off-chrono-light.xml", "off-chrono-dark.xml"});
    Document *document = openWith("main.cpp", "int x;\n");
    ScintillaEditBase *area = document->textArea();
    for (const bool dark : {true, false}) {
        m_window->textStyler()->showDark(dark);
        const int expected = dark ? 0x1E1E1E : 0xFFFFFF;
        QCOMPARE(area->send(SCI_STYLEGETBACK, STYLE_DEFAULT), colour(dark ? 0x101010 : 0xFFFFFF));
        QCOMPARE(area->send(SCI_STYLEGETBACK, STYLE_LINENUMBER), colour(expected));
        QCOMPARE(area->send(SCI_GETMARGINBACKN, 1), colour(expected));  // bookmarks
        QCOMPARE(area->send(SCI_GETMARGINBACKN, 2), colour(expected));  // change history
        // Scintilla gives no way to read the fold margin's colour back: the Theme Editor shows it from this.
        const std::optional<TextTheme> theme = text_themes::read(folder + (dark ? "/off-chrono-dark.xml" : "/off-chrono-light.xml"));
        QVERIFY(theme.has_value());
        for (const QString &margin : margins)
            QVERIFY2(part_colors::isOff(*theme, margin, part_colors::Background), qPrintable(margin));
        QCOMPARE(part_colors::without(*theme, "Fold margin", part_colors::Background), std::optional(QColor(expected)));
    }
    QFile::remove(folder + "/off-chrono-dark.xml");
    QFile::remove(folder + "/off-chrono-light.xml");
}

QTEST_MAIN(TestTextStyler)
#include "test_text_styler.moc"
