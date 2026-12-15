#include "documents/text_theme.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QXmlStreamReader>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_text_theme.cpp 0.0.19

// --- Version history ----------------------------------------------------
// v0.0.19: Initial release

using namespace chrono_text;

class TestTextTheme : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void allThemesAreShippedAndRead();
    void theDefaultThemeHasTheReferenceColours();
    void theDarkThemeHasItsDefaultStyle();
    void colorStyleDecidesWhichColoursCount();
    void theUsersOwnStylersWins();
    void theShippedDataHoldsNoForbiddenName();
};

void TestTextTheme::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);  // never the user's own themes
}

void TestTextTheme::allThemesAreShippedAndRead()
{
    const QStringList shipped = QDir(QStringLiteral(":/data/themes")).entryList({"*.xml"});
    QCOMPARE(shipped.size(), 23);
    for (const QString &name : shipped) {
        const std::optional<TextTheme> theme = text_themes::read(QStringLiteral(":/data/themes/") + name);
        QVERIFY2(theme.has_value(), qPrintable(name));
        QVERIFY2(theme->global(QStringLiteral("Default Style")) != nullptr, qPrintable(name));
    }
}

void TestTextTheme::theDefaultThemeHasTheReferenceColours()
{
    const TextTheme theme = text_themes::load(text_themes::lightDefault);
    const LexerTheme *cpp = theme.lexer(QStringLiteral("cpp"));
    QVERIFY(cpp != nullptr);
    const auto style = [cpp](const QString &name) {
        const auto found = std::find_if(cpp->styles.begin(), cpp->styles.end(), [&](const ThemeStyle &s) { return s.name == name; });
        return found == cpp->styles.end() ? ThemeStyle() : *found;
    };
    const ThemeStyle instruction = style(QStringLiteral("INSTRUCTION WORD"));
    QCOMPARE(instruction.id, 5);
    QCOMPARE(instruction.foreground, std::optional<QColor>(QColor(0x00, 0x00, 0xFF)));
    QCOMPARE(instruction.fontStyle, std::optional<int>(1));
    QCOMPARE(instruction.keywordClass, QString("instre1"));
    QCOMPARE(style(QStringLiteral("COMMENT")).foreground, std::optional<QColor>(QColor(0x00, 0x80, 0x00)));
    const ThemeStyle *defaultStyle = theme.global(QStringLiteral("Default Style"));
    QCOMPARE(defaultStyle->id, 32);
    QCOMPARE(defaultStyle->fontName, QString("Courier New"));
    QCOMPARE(defaultStyle->fontSize, std::optional<int>(10));
}

void TestTextTheme::theDarkThemeHasItsDefaultStyle()
{
    const TextTheme theme = text_themes::load(text_themes::darkDefault);
    const ThemeStyle *defaultStyle = theme.global(QStringLiteral("Default Style"));
    QVERIFY(defaultStyle != nullptr);
    QCOMPARE(defaultStyle->foreground, std::optional<QColor>(QColor(0xDC, 0xDC, 0xCC)));
    QCOMPARE(defaultStyle->background, std::optional<QColor>(QColor(0x3F, 0x3F, 0x3F)));
    QCOMPARE(defaultStyle->fontName, QString("Consolas"));
}

void TestTextTheme::colorStyleDecidesWhichColoursCount()
{
    QTemporaryDir folder;
    QFile file(folder.filePath("t.xml"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("<?xml version=\"1.0\"?><Theme><LexerStyles><LexerType name=\"cpp\" ext=\"CPPX inl\">"
               "<WordsStyle name=\"A\" styleID=\"5\" fgColor=\"FF8000\" bgColor=\"FFFFFF\" colorStyle=\"1\" fontStyle=\"\">extra  words</WordsStyle>"
               "</LexerType></LexerStyles><GlobalStyles><WidgetStyle name=\"Caret colour\" styleID=\"2069\" fgColor=\"8000FF\" bgColor=\"000000\"/>"
               "</GlobalStyles></Theme>");
    file.close();
    const std::optional<TextTheme> theme = text_themes::read(file.fileName());
    QVERIFY(theme.has_value());
    const ThemeStyle &style = theme->lexer("cpp")->styles.front();
    QCOMPARE(style.foreground, std::optional<QColor>(QColor(0xFF, 0x80, 0x00)));
    QVERIFY(!style.background.has_value());
    QVERIFY(!style.fontStyle.has_value());
    QCOMPARE(style.extraWords, QString("extra words"));
    QCOMPARE(theme->lexer("cpp")->extensions, QStringList({"cppx", "inl"}));
    QCOMPARE(theme->global("Caret colour")->foreground, std::optional<QColor>(QColor(0x80, 0x00, 0xFF)));
}

void TestTextTheme::theUsersOwnStylersWins()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/chrono-text";
    QDir().mkpath(folder);
    QFile own(folder + "/stylers.xml");
    QVERIFY(own.open(QIODevice::WriteOnly));
    own.write("<?xml version=\"1.0\"?><Theme><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"112233\" bgColor=\"445566\"/>"
              "</GlobalStyles></Theme>");
    own.close();
    QCOMPARE(text_themes::find(text_themes::lightDefault), own.fileName());
    const TextTheme theme = text_themes::load(text_themes::lightDefault);
    QCOMPARE(theme.global("Default Style")->foreground, std::optional<QColor>(QColor(0x11, 0x22, 0x33)));
    QVERIFY(QFile::remove(own.fileName()));
    QCOMPARE(text_themes::find(text_themes::lightDefault), QString(":/data/themes/stylers.xml"));
}

void TestTextTheme::theShippedDataHoldsNoForbiddenName()
{
    const QString patternFile = QStringLiteral(CHRONO_TEXT_NAME_PATTERNS);
    if (patternFile.isEmpty())
        QSKIP("No name patterns given when configuring");
    QFile patterns(patternFile);
    QVERIFY(patterns.open(QIODevice::ReadOnly));
    QList<QRegularExpression> names;
    for (const QString &line : QString::fromUtf8(patterns.readAll()).split('\n')) {
        if (!line.trimmed().isEmpty() && !line.startsWith('#'))
            names.append(QRegularExpression(line, QRegularExpression::CaseInsensitiveOption));
    }
    QVERIFY(!names.isEmpty());
    QStringList files{QStringLiteral(CHRONO_TEXT_DATA "/langs.xml")};
    for (const QString &name : QDir(QStringLiteral(CHRONO_TEXT_DATA "/themes")).entryList({"*.xml"}))
        files.append(QStringLiteral(CHRONO_TEXT_DATA "/themes/") + name);
    QCOMPARE(files.size(), 24);
    for (const QString &path : files) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QString text = QString::fromUtf8(file.readAll());
        // The format's root element is the one place its name may stand.
        QXmlStreamReader reader(text);
        reader.readNextStartElement();
        const QString root = reader.name().toString();
        text.replace("<" + root, "<").replace("</" + root, "</");
        for (const QRegularExpression &name : names)
            QVERIFY2(!name.match(text).hasMatch(), qPrintable(QDir(path).dirName()));
    }
}

QTEST_MAIN(TestTextTheme)
#include "test_text_theme.moc"
