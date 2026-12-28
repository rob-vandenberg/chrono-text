#include "compare/compare_look.h"
#include "documents/text_area.h"
#include "editor_themes/derived_styles.h"
#include "documents/languages.h"
#include "editor_themes/layered_theme.h"
#include "documents/lexer_setup.h"
#include "editor_themes/own_parts.h"
#include "editor_themes/part_colors.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_conversion.h"
#include "editor_themes/theme_export.h"
#include "editor_themes/theme_json.h"
#include "editor_themes/theme_parts.h"
#include "marks/text_marks.h"

#include "chrono/look/contrast.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTest>

#include <array>
#include <map>
#include <set>

// --- Version ------------------------------------------------------------
// test_layered_themes.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: The font of MS-DOS Style; borders
// v1.3.177: The two default themes name Cascadia Mono
// v1.2.164: The themes made new are compared with the file that the program exports
// v1.2.160: Files with clear names and places
// v1.2.155: The colors that the root themes have themselves, and where a color comes from
// v1.2.154: Initial release

using namespace chrono_text;

namespace {

const QString oldFolder = QStringLiteral(CHRONO_TEXT_OLD_THEMES "/");
const QString newFolder = QStringLiteral(":/data/editor-themes/");

using Look = std::array<qint64, 6>;  // text, background, bold, italic, underline, size
using PartOfLanguage = std::pair<QString, int>;

QByteArray contentOf(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

LayeredTheme shipped(const QString &name)
{
    return theme_json::read(contentOf(newFolder + name + ".json")).value_or(LayeredTheme());
}

// The themes that there was a file for before the layers.
QStringList names()
{
    QStringList found;
    for (const QString &file : QDir(newFolder).entryList({"*.json"})) {
        if (file != text_themes::highContrastDarkDefault && file != text_themes::highContrastLightDefault)
            found += file.chopped(5);
    }
    return found;
}

// The theme as a file of the reference program: for Chrono Dark and Chrono Light the one they were before they had layers, for the others the one that
// the program itself exports.
std::optional<TextTheme> asXml(const QString &name)
{
    if (!name.startsWith("chrono-"))
        return text_themes::parse(theme_export::text(shipped(name)));
    std::optional<TextTheme> theme = text_themes::read(oldFolder + name + ".xml");
    // The old files name another font, which Windows has.
    if (theme) {
        for (ThemeStyle &style : theme->globals) {
            if (style.fontName == "Courier New")
                style.fontName = "Cascadia Mono";
        }
    }
    return theme;
}

// The looks of all styles as the text area has them.
std::vector<Look> looks(ScintillaEditBase &area, const TextTheme &theme, const QString &language)
{
    applyThemeStyles(&area, theme, language);
    std::vector<Look> all;
    for (Scintilla::uptr_t style = 0; style <= STYLE_MAX; ++style) {
        all.push_back({area.send(SCI_STYLEGETFORE, style), area.send(SCI_STYLEGETBACK, style), area.send(SCI_STYLEGETBOLD, style),
                       area.send(SCI_STYLEGETITALIC, style), area.send(SCI_STYLEGETUNDERLINE, style), area.send(SCI_STYLEGETSIZE, style)});
    }
    return all;
}

QByteArray fontOf(ScintillaEditBase &area, int style)
{
    QByteArray name(256, '\0');
    area.send(SCI_STYLEGETFONT, static_cast<Scintilla::uptr_t>(style), reinterpret_cast<Scintilla::sptr_t>(name.data()));
    return QByteArray(name.constData());
}

// A part of the whole text area, with what stands there when the theme has no color for it.
std::optional<QColor> shown(const TextTheme &theme, const QString &name, part_colors::Kind kind)
{
    const ThemeStyle *style = theme.global(name);
    const std::optional<QColor> own = style == nullptr ? std::nullopt : kind == part_colors::Text ? style->foreground : style->background;
    return own ? own : part_colors::without(theme, name, kind);
}

// The faults of the old file of Chrono Dark, whose parts had the color of another part (decision 519).
const std::set<PartOfLanguage> &corrected()
{
    static const std::set<PartOfLanguage> parts = [] {
        std::set<PartOfLanguage> all;
        const std::map<QString, std::vector<int>> numbers{{"pascal", {1, 2, 4, 5, 7, 9, 10, 11, 14}}, {"tcl", {3, 4, 5, 6, 7, 9, 10, 11, 13, 14, 15, 16, 17, 18}},
                                                          {"gui4cli", {5, 6, 10, 16}}, {"python", {12, 13}}, {"vhdl", {9, 10}}, {"yaml", {8}}};
        for (const auto &[language, each] : numbers) {
            for (const int number : each)
                all.insert({language, number});
        }
        return all;
    }();
    return parts;
}

} // namespace

class TestLayeredThemes : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }  // never the user's own themes

    void everyPartIsInTheTable();
    void theRootThemesHaveEveryPart();
    void comparedLinesCanBeRead();
    void theLayersGiveWhatIsOff();
    void aThemeWithoutColorsIsAsTheRoot();
    void aTerminalHasItsColorsInAThemeWithoutColors();
    void everyColorSaysWhereItComesFrom();
    void everyShippedThemeLooksAsBefore();
    void theProgramConvertsAsTheShippedFiles();
    void aConvertedThemeKeepsWhatItShowed();
    void aPageOfSeveralLanguagesKeepsItsColors();
    void ownWordsAndExtensionsStay();
    void everyTextOfHighContrastIsReadAtSevenToOne_data();
    void everyTextOfHighContrastIsReadAtSevenToOne();
    void aBorderIsKeptAndInherited();
};

void TestLayeredThemes::everyPartIsInTheTable()
{
    QCOMPARE(standard_colors::all().size(), std::size_t(19));
    for (const StandardColor color : standard_colors::all())
        QCOMPARE(standard_colors::named(standard_colors::nameOf(color)), color);
    // A name that is no standard color would silently count as normal text.
    const QByteArray table = contentOf(":/data/editor-theme-parts.json");
    qsizetype named = 0;
    for (const theme_parts::Language &language : theme_parts::languages()) {
        std::set<int> numbers;
        for (const theme_parts::Part &part : language.parts) {
            QVERIFY2(numbers.insert(part.number).second, qPrintable(language.name));
            named += part.standard != StandardColor::None;
        }
    }
    QCOMPARE(named, table.count("\"standard\""));
    // Every language of the menu.
    for (const LanguageInfo &info : languages::all()) {
        if (lexerSetup(info.name).lexer.isEmpty())
            continue;
        for (const QString &each : styledWith(info.name))
            QVERIFY2(theme_parts::language(each) != nullptr, qPrintable(info.name));
    }
    const QStringList ofPages{"html", "javascript", "php", "asp"};
    for (const QString &name : names()) {
        const std::optional<TextTheme> theme = asXml(name);  // with the languages that the program derives
        QVERIFY(theme.has_value());
        for (const LexerTheme &lexer : theme->lexers) {
            const theme_parts::Language *language = theme_parts::language(lexer.name);
            QVERIFY2(language != nullptr, qPrintable(lexer.name));
            for (const ThemeStyle &style : lexer.styles) {
                const bool isShared = ofPages.contains(lexer.name) && style.id >= 15 && style.id <= 20;  // one of the four has it
                const auto has = [&style](const QString &each) { return theme_parts::language(each)->part(style.id) != nullptr; };
                QVERIFY2(isShared ? std::count_if(ofPages.begin(), ofPages.end(), has) == 1 : language->part(style.id) != nullptr,
                         qPrintable(QString("%1 %2").arg(lexer.name).arg(style.id)));
            }
        }
    }
}

void TestLayeredThemes::theRootThemesHaveEveryPart()
{
    for (const bool isDark : {true, false}) {
        const LayeredTheme &root = layered_theme::root(isDark);
        QCOMPARE(root.isDark, isDark);
        // The parts that belong to no standard color and make no sense as normal text, and no others.
        const QStringList special{"CSVLint", "diff", "errorlist", "escseq", "nfo", "searchResult"};
        for (const auto &[name, values] : root.languages) {
            QVERIFY2(special.contains(name), qPrintable(name));
            for (const auto &[number, part] : values.parts)
                QVERIFY2(theme_parts::language(name)->part(number)->standard == StandardColor::None, qPrintable(QString("%1 %2").arg(name).arg(number)));
        }
        for (const StandardColor color : standard_colors::all())
            QVERIFY2(root.standard.contains(color) && root.standard.at(color).text.has_value(), qPrintable(standard_colors::nameOf(color)));
        const PartValues normal = root.general.at("Default Style");
        QVERIFY(normal.text && normal.background);
        for (const theme_parts::General &part : theme_parts::general()) {
            if (part.name != "Mark colour")  // no program part
                QVERIFY2(part.name == "Global override" || root.general.contains(part.name), qPrintable(part.name));
        }
        // The colors that the program's own themes have.
        const LayeredTheme own = shipped(isDark ? "chrono-dark" : "chrono-light");
        QCOMPARE(own.isDark, isDark);
        QCOMPARE(root.standard, own.standard);
        for (const auto &[name, values] : root.general) {
            if (own_parts::find(name) != nullptr)
                continue;
            QCOMPARE(values.text, own.general.at(name).text.has_value() && values.text ? own.general.at(name).text : values.text);
            QCOMPARE(values.background, own.general.at(name).background.has_value() && values.background ? own.general.at(name).background : values.background);
        }
    }
}

void TestLayeredThemes::theLayersGiveWhatIsOff()
{
    const auto style = [](const LayeredTheme &theme, const QString &language, int number) {
        const TextTheme complete = layered_theme::complete(theme);
        for (const ThemeStyle &each : complete.lexer(language)->styles) {
            if (each.id == number)
                return each;
        }
        return ThemeStyle();
    };
    constexpr int comment = 1;
    constexpr int identifier = 11;
    LayeredTheme theme;
    theme.isDark = true;
    const LayeredTheme &root = layered_theme::root(true);
    // Nothing of its own: the root's.
    QCOMPARE(style(theme, "cpp", comment).foreground, root.standard.at(StandardColor::Comments).text);
    QVERIFY(!style(theme, "cpp", comment).background);
    // The theme's own standard color, for every language; the background apart.
    theme.standard[StandardColor::Comments].background = QColor(1, 2, 3);
    QCOMPARE(style(theme, "cpp", comment).foreground, root.standard.at(StandardColor::Comments).text);
    QCOMPARE(style(theme, "python", comment).background, std::optional(QColor(1, 2, 3)));
    // That of one language.
    theme.languages["cpp"].parts[comment].text = QColor(4, 5, 6);
    QCOMPARE(style(theme, "cpp", comment).foreground, std::optional(QColor(4, 5, 6)));
    QCOMPARE(style(theme, "cpp", comment).background, std::optional(QColor(1, 2, 3)));
    QCOMPARE(style(theme, "python", comment).foreground, root.standard.at(StandardColor::Comments).text);
    // A part without a standard color has that of normal text.
    QVERIFY(!style(theme, "cpp", identifier).foreground);
    QCOMPARE(layered_theme::complete(theme).normalText(), *root.general.at("Default Style").text);
    theme.general["Default Style"].text = QColor(7, 8, 9);
    QCOMPARE(layered_theme::complete(theme).normalText(), QColor(7, 8, 9));
    QCOMPARE(layered_theme::complete(theme).normalBackground(), *root.general.at("Default Style").background);
}

void TestLayeredThemes::aThemeWithoutColorsIsAsTheRoot()
{
    for (const bool isDark : {true, false}) {
        LayeredTheme theme;
        theme.isDark = isDark;
        const TextTheme complete = layered_theme::complete(theme);
        for (const auto &[name, values] : layered_theme::root(isDark).general) {
            QCOMPARE(complete.global(name)->foreground, values.text);
            QCOMPARE(complete.global(name)->background, values.background);
        }
    }
}

void TestLayeredThemes::aTerminalHasItsColorsInAThemeWithoutColors()
{
    for (const bool isDark : {true, false}) {
        LayeredTheme theme;
        theme.isDark = isDark;
        const TextTheme complete = layered_theme::complete(theme);
        const auto text = [&complete](const QString &language, int number) {
            const std::vector<ThemeStyle> &styles = complete.lexer(language)->styles;
            return std::find_if(styles.begin(), styles.end(), [number](const ThemeStyle &style) { return style.id == number; })->foreground.value_or(complete.normalText());
        };
        const auto isRed = [](const QColor &color) { return color.red() > 2 * color.green() && color.red() > 2 * color.blue(); };
        const auto isGreen = [](const QColor &color) { return color.green() > 2 * color.red() && color.green() > 2 * color.blue(); };
        QVERIFY(isRed(text("escseq", 2)) && isGreen(text("escseq", 3)));
        QVERIFY(isRed(text("errorlist", 41)) && isGreen(text("errorlist", 42)));
        QVERIFY(isRed(text("errorlist", 12)) && isGreen(text("errorlist", 11)));
        QVERIFY(text("diff", 5).red() > 150 && text("diff", 6).green() > 130);
        // The files and the matches in the search results stand out.
        QVERIFY(text("searchResult", 2) != complete.normalText());
        const std::vector<ThemeStyle> &terminal = complete.lexer("escseq")->styles;
        constexpr int boldRed = 92;
        QCOMPARE(std::find_if(terminal.begin(), terminal.end(), [](const ThemeStyle &style) { return style.id == boldRed; })->fontStyle, std::optional(1));
        // Each can be read on the background of the theme.
        const auto light = [](const QColor &color) {
            const auto part = [](double value) { return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4); };
            return 0.2126 * part(color.redF()) + 0.7152 * part(color.greenF()) + 0.0722 * part(color.blueF());
        };
        constexpr double least = 4.5;
        const auto isReadable = [&](const QString &language, int number) {
            const double one = light(text(language, number)) + 0.05;
            const double other = light(complete.normalBackground()) + 0.05;
            return std::max(one, other) / std::min(one, other) >= least;
        };
        for (int number = 1; number <= 8; ++number)
            QVERIFY2(isReadable("escseq", number), qPrintable(QString::number(number)));
        for (const int number : {10, 11, 12, 13, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55})
            QVERIFY2(isReadable("errorlist", number), qPrintable(QString::number(number)));
        for (const int number : {5, 6})
            QVERIFY(isReadable("diff", number));
        const std::vector<ThemeStyle> &results = complete.lexer("searchResult")->styles;
        QVERIFY(std::find_if(results.begin(), results.end(), [](const ThemeStyle &style) { return style.id == 4; })->background.has_value());
    }
}

void TestLayeredThemes::everyColorSaysWhereItComesFrom()
{
    using layered_theme::Source;
    constexpr int comment = 1;
    constexpr int identifier = 11;
    LayeredTheme theme;
    const auto from = [&theme](const QString &language, int number, std::optional<QColor> PartValues::*color = &PartValues::text) { return layered_theme::sourceOf(theme, language, number, color); };
    QCOMPARE(from("cpp", comment), Source::Program);
    QCOMPARE(from("cpp", identifier), Source::Program);
    QCOMPARE(from("escseq", 2), Source::Program);
    theme.general["Default Style"].text = QColor(1, 2, 3);
    QCOMPARE(from("cpp", identifier), Source::NormalText);
    QCOMPARE(from("cpp", comment), Source::Program);
    QCOMPARE(from("escseq", 2), Source::Program);
    QCOMPARE(from("cpp", comment, &PartValues::background), Source::Program);
    theme.general["Default Style"].background = QColor(1, 2, 3);
    QCOMPARE(from("cpp", comment, &PartValues::background), Source::NormalText);
    theme.standard[StandardColor::Comments].text = QColor(4, 5, 6);
    QCOMPARE(from("cpp", comment), Source::StandardColor);
    theme.languages["cpp"].parts[comment].text = QColor(7, 8, 9);
    QCOMPARE(from("cpp", comment), Source::Itself);
    QCOMPARE(from("python", comment), Source::StandardColor);
}

void TestLayeredThemes::everyShippedThemeLooksAsBefore()
{
    ScintillaEditBase area;
    qint64 compared = 0;
    qint64 comparedInArea = 0;
    std::map<QString, std::set<PartOfLanguage>> corrections;
    std::set<PartOfLanguage> derived;
    std::map<PartOfLanguage, int> notInTheTheme;
    QCOMPARE(names().size(), 25);
    for (const QString &name : names()) {
        TextTheme before = *asXml(name);
        // The program itself gave MS-DOS Style its font, where the file named none.
        for (LexerTheme &lexer : before.lexers) {
            if (lexer.name != "nfo")
                continue;
            for (ThemeStyle &style : lexer.styles) {
                if (style.fontName.isEmpty())
                    style.fontName = "Lucida Console";
                style.fontSize = style.fontSize.value_or(10);
            }
        }
        const TextTheme now = layered_theme::complete(shipped(name));
        for (const theme_parts::Language &language : theme_parts::languages()) {
            std::set<int> named;
            for (const QString &each : lexerSetup(language.name).lexer.isEmpty() ? QStringList(language.name) : styledWith(language.name)) {
                if (const LexerTheme *lexer = before.lexer(each)) {
                    for (const ThemeStyle &style : lexer->styles)
                        named.insert(style.id);
                }
            }
            const std::vector<Look> old = looks(area, before, language.name);
            std::map<int, QByteArray> fonts;
            for (const int style : named)
                fonts[style] = fontOf(area, style);
            const std::vector<Look> look = looks(area, now, language.name);
            for (std::size_t style = 0; style < look.size(); ++style) {
                const PartOfLanguage part{language.name, static_cast<int>(style)};
                if (derived_styles::has(language.name)) {
                    if (look[style] != old[style])
                        derived.insert(part);
                    // Bold, italic, underline and the size stay.
                    QVERIFY2(std::equal(look[style].begin() + 2, look[style].end(), old[style].begin() + 2), qPrintable(QString("%1: %2 %3").arg(name, part.first).arg(part.second)));
                    continue;
                }
                const bool isNamed = named.contains(part.second);
                if (isNamed && language.part(part.second) != nullptr)
                    compared += 2;
                if (look[style] == old[style] && (!isNamed || fontOf(area, part.second) == fonts[part.second]))
                    continue;
                if (name == "chrono-dark" && corrected().contains(part))
                    corrections[language.name].insert(part);
                else if (!isNamed)
                    ++notInTheTheme[part];
                else
                    QFAIL(qPrintable(QString("%1: %2 %3").arg(name, part.first).arg(part.second)));
            }
        }
        // The parts of the whole text area.
        std::set<QString> parts;
        for (const theme_parts::General &part : theme_parts::general())
            parts.insert(part.name);
        for (const own_parts::Part &part : own_parts::all())
            parts.insert(part.name);
        for (const QString &part : parts) {
            const bool isCorrected = name == "chrono-dark" && (part == "Smart Highlighting" || part == "Find matches highlight all");
            for (const part_colors::Kind kind : {part_colors::Text, part_colors::Background}) {
                ++comparedInArea;
                if (!isCorrected)
                    QVERIFY2(shown(now, part, kind) == shown(before, part, kind), qPrintable(name + ": " + part));
            }
        }
        // What the text area itself got for the caret, the selection and the like.
        applyThemeStyles(&area, before, "cpp");
        std::vector<qint64> elements;
        const std::array all{SC_ELEMENT_CARET_LINE_BACK, SC_ELEMENT_SELECTION_BACK, SC_ELEMENT_SELECTION_INACTIVE_BACK, SC_ELEMENT_SELECTION_SECONDARY_BACK,
                             SC_ELEMENT_SELECTION_ADDITIONAL_BACK, SC_ELEMENT_CARET, SC_ELEMENT_CARET_ADDITIONAL, SC_ELEMENT_FOLD_LINE, SC_ELEMENT_WHITE_SPACE};
        for (const int element : all)
            elements.push_back(area.send(SCI_GETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(element)));
        applyThemeStyles(&area, now, "cpp");
        for (std::size_t index = 0; index < all.size(); ++index)
            QVERIFY2(area.send(SCI_GETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(all[index])) == elements[index], qPrintable(QString("%1: element %2").arg(name).arg(all[index])));
    }
    qInfo("%lld colors of languages and %lld of the text area compared", static_cast<long long>(compared), static_cast<long long>(comparedInArea));
    for (const auto &[language, parts] : corrections) {
        QStringList numbers;
        for (const PartOfLanguage &part : parts)
            numbers += QString::number(part.second);
        qInfo("Corrected in Chrono Dark: %s %s", qPrintable(language), qPrintable(numbers.join(", ")));
    }
    qInfo("Other colors in %zu parts of the derived languages, in one theme or more", derived.size());
    int count = 0;
    QStringList parts;
    for (const auto &[part, times] : notInTheTheme) {
        count += times;
        parts += QString("%1 %2 (%3)").arg(part.first).arg(part.second).arg(times);
    }
    qInfo("%d parts that their theme doesn't name have their standard color now: %s", count, qPrintable(parts.join(", ")));
}

void TestLayeredThemes::theProgramConvertsAsTheShippedFiles()
{
    for (const QString &name : names()) {
        const TextTheme before = *asXml(name);
        const LayeredTheme converted = theme_conversion::layered(before);
        const LayeredTheme file = shipped(name);
        if (name == "chrono-dark") {
            // Its old file was corrected first, and that makes another color the most used one for numbers: every other part shows the same.
            const TextTheme one = layered_theme::complete(converted);
            const TextTheme other = layered_theme::complete(file);
            int count = 0;
            for (const LexerTheme &lexer : before.lexers) {
                for (const ThemeStyle &style : lexer.styles) {
                    if (lexer.isDerived || corrected().contains({lexer.name, style.id}))
                        continue;
                    const auto find = [&](const TextTheme &theme) {
                        const std::vector<ThemeStyle> &styles = theme.lexer(lexer.name)->styles;
                        return std::pair(&styles, std::find_if(styles.begin(), styles.end(), [&style](const ThemeStyle &each) { return each.id == style.id; }));
                    };
                    const auto [styles, found] = find(one);
                    const auto [otherStyles, otherFound] = find(other);
                    if (found == styles->end() && otherFound == otherStyles->end())
                        continue;  // one of a page, which another of its languages has
                    ++count;
                    QVERIFY2(found->foreground.value_or(one.normalText()) == otherFound->foreground.value_or(other.normalText())
                                 && found->background.value_or(one.normalBackground()) == otherFound->background.value_or(other.normalBackground())
                                 && found->fontStyle == otherFound->fontStyle,
                             qPrintable(QString("%1 %2").arg(lexer.name).arg(style.id)));
                }
            }
            QVERIFY(count > 1700);
            continue;
        }
        if (name == "chrono-light")
            QVERIFY(converted == file);
        else  // an exported file has every color written out, so its layers can differ, and nothing that it shows
            QCOMPARE(theme_export::text(converted), theme_export::text(file));
    }
}

void TestLayeredThemes::aConvertedThemeKeepsWhatItShowed()
{
    const QByteArray start = "<?xml version=\"1.0\"?><Theme><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"EEEEEE\" bgColor=\"112233\"/>";
    // A dark theme with nothing but normal text, and one whose line with the caret is switched off: that line stays unmarked.
    for (const QByteArray &more : {QByteArray(), QByteArray("<WidgetStyle name=\"Current line background colour\" styleID=\"0\" bgColor=\"445566\" colorStyle=\"0\"/>")}) {
        const std::optional<TextTheme> before = text_themes::parse(start + more + "</GlobalStyles></Theme>");
        QVERIFY(before.has_value());
        const LayeredTheme converted = theme_conversion::layered(*before);
        QVERIFY(converted.isDark);
        const TextTheme now = layered_theme::complete(converted);
        QCOMPARE(now.global("Current line background colour")->background, std::optional(QColor(0x11, 0x22, 0x33)));
        for (const auto &[name, values] : layered_theme::root(true).general) {
            for (const part_colors::Kind kind : {part_colors::Text, part_colors::Background}) {
                if (const std::optional<QColor> color = shown(*before, name, kind))
                    QVERIFY2(shown(now, name, kind) == color, qPrintable(name));
            }
        }
    }
    // A light one, by its colors.
    const std::optional<TextTheme> light = text_themes::parse("<Theme><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"000080\" bgColor=\"FFFFF0\"/></GlobalStyles></Theme>");
    QVERIFY(!theme_conversion::layered(*light).isDark);
}

void TestLayeredThemes::aPageOfSeveralLanguagesKeepsItsColors()
{
    // The question mark of PHP stands under JavaScript in some files, and there it counted.
    const std::optional<TextTheme> before = text_themes::parse(
        "<Theme><LexerStyles><LexerType name=\"javascript\" desc=\"\" ext=\"\"><WordsStyle name=\"X\" styleID=\"18\" fgColor=\"010203\"/></LexerType>"
        "<LexerType name=\"html\" desc=\"\" ext=\"\"><WordsStyle name=\"X\" styleID=\"18\" fgColor=\"FF0000\" bgColor=\"0000FF\"/></LexerType></LexerStyles>"
        "<GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"000000\" bgColor=\"FFFFFF\"/></GlobalStyles></Theme>");
    QVERIFY(before.has_value());
    ScintillaEditBase area;
    const Look old = looks(area, *before, "html")[18];
    QCOMPARE(looks(area, layered_theme::complete(theme_conversion::layered(*before)), "html")[18], old);
}

void TestLayeredThemes::ownWordsAndExtensionsStay()
{
    const std::optional<TextTheme> before = text_themes::parse(
        "<Theme><LexerStyles><LexerType name=\"cpp\" desc=\"C++\" ext=\"inl CPPX\"><WordsStyle name=\"INSTRUCTION WORD\" styleID=\"5\" fgColor=\"FF0000\" keywordClass=\"instre1\">"
        "mine  &lt;yours&gt;</WordsStyle></LexerType></LexerStyles></Theme>");
    QVERIFY(before.has_value());
    const std::optional<LayeredTheme> read = theme_json::read(theme_json::write(theme_conversion::layered(*before)));
    QVERIFY(read.has_value());
    const TextTheme now = layered_theme::complete(*read);
    QCOMPARE(now.lexer("cpp")->extensions, QStringList({"inl", "cppx"}));
    const std::vector<ThemeStyle> &styles = now.lexer("cpp")->styles;
    const auto instruction = std::find_if(styles.begin(), styles.end(), [](const ThemeStyle &style) { return style.id == 5; });
    QCOMPARE(instruction->keywordClass, QString("instre1"));
    QCOMPARE(instruction->extraWords, QString("mine <yours>"));
}

void TestLayeredThemes::everyTextOfHighContrastIsReadAtSevenToOne_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<bool>("isDark");
    QTest::newRow("dark") << "chrono-high-contrast" << true;
    QTest::newRow("light") << "chrono-high-contrast-light" << false;
}

// In every theme that comes with the program: the signs, and every letter on every background of a compared line.
void TestLayeredThemes::comparedLinesCanBeRead()
{
    QStringList weak;
    const QStringList files = QDir(":/data/editor-themes").entryList({"*.json"});
    QVERIFY(files.size() > 20);
    for (const QString &file : files) {
        const TextTheme theme = layered_theme::complete(shipped(QFileInfo(file).completeBaseName()));
        const bool isHighContrast = file.contains("high-contrast");
        TextArea area;
        applyTextTheme(&area, theme, "cpp");
        const auto lettersOf = [&area](int style) {
            const auto rgb = area.send(SCI_STYLEGETFORE, static_cast<Scintilla::uptr_t>(style));
            return QColor(static_cast<int>(rgb & 0xFF), static_cast<int>((rgb >> 8) & 0xFF), static_cast<int>((rgb >> 16) & 0xFF));
        };
        std::vector<double> onPaper;
        for (int style = 0; style < STYLE_DEFAULT; ++style)
            onPaper.push_back(chrono::contrast(lettersOf(style), theme.normalBackground()));
        CompareLook look(&area);
        look.show(theme, isHighContrast);
        const compare_look::Colors &colors = look.colors();
        std::vector<QColor> backgrounds(colors.background.begin(), colors.background.end());
        backgrounds.push_back(colors.words);
        for (std::size_t mark = 0; mark < colors.sign.size(); ++mark) {
            if (chrono::contrast(colors.sign[mark], colors.background[mark]) < (isHighContrast ? 7 : 4.5))
                weak << QString("%1: sign %2, %3 on %4").arg(file).arg(mark).arg(colors.sign[mark].name(), colors.background[mark].name());
            // Beside the paper it is plain that the line has a mark.
            if (colors.background[mark] == theme.normalBackground())
                weak << QString("%1: mark %2 can't be seen").arg(file).arg(mark);
        }
        for (int style = 0; style < STYLE_DEFAULT; ++style) {
            const QColor letters = lettersOf(style);
            for (const QColor &background : backgrounds) {
                // What the theme itself has pale stays as pale.
                if (chrono::contrast(letters, background) < std::min(isHighContrast ? 7.0 : 4.5, onPaper[static_cast<std::size_t>(style)]) - 0.05)
                    weak << QString("%1: style %2, %3 on %4").arg(file).arg(style).arg(letters.name(), background.name());
            }
        }
    }
    QVERIFY2(weak.isEmpty(), qPrintable(weak.join('\n')));
}

// The text on its own background and on that of the caret line; on the selection it can still be read.
void TestLayeredThemes::everyTextOfHighContrastIsReadAtSevenToOne()
{
    QFETCH(QString, name);
    QFETCH(bool, isDark);
    const TextTheme theme = layered_theme::complete(shipped(name));
    QCOMPARE(theme.isDark, isDark);
    QCOMPARE(theme.normalBackground(), isDark ? QColor(0, 0, 0) : QColor(255, 255, 255));
    const auto backgroundOf = [&theme](const char *name) { return *theme.global(name)->background; };
    const QColor caretLine = backgroundOf("Current line background colour");
    const QColor selection = backgroundOf("Selected text colour");
    // Plain to see beside the text and in the line with the caret, with a text color of its own.
    QVERIFY(chrono::contrast(selection, theme.normalBackground()) >= 3 && chrono::contrast(selection, caretLine) >= 3);
    QVERIFY(theme.hasSelectionText);
    qint64 compared = 0;
    QStringList weak;
    std::map<QString, QColor> letters;  // every color that text without a background of its own can have, with one place that has it
    const auto check = [&](const ThemeStyle &style, const QString &where) {
        const QColor text = style.foreground.value_or(theme.normalText());
        const QColor behind = style.background.value_or(theme.normalBackground());
        const QString message = QString("%1 %2: %3 on %4").arg(where, style.name, text.name(), behind.name());
        if (chrono::contrast(text, behind) < 7 || (!style.background && chrono::contrast(text, caretLine) < 7))
            weak += message;
        ++compared;
    };
    letters.emplace("Normal text", theme.normalText());
    for (const LexerTheme &lexer : theme.lexers) {
        for (const ThemeStyle &style : lexer.styles) {
            check(style, lexer.name);
            if (style.background.value_or(theme.normalBackground()) == theme.normalBackground())
                letters.emplace(lexer.name + ' ' + style.name, style.foreground.value_or(theme.normalText()));
        }
    }
    QVERIFY(compared > 1000);
    for (const char *name : {"Default Style", "Line number margin", "Brace highlight style", "Bad brace colour", "Selected text colour", "Caret colour", "URL hovered",
                             "White space symbol", "EOL custom color", "Non-printing characters custom color", "Fold", "Fold active"}) {
        const ThemeStyle *style = theme.global(name);
        QVERIFY2(style != nullptr, name);
        check(*style, "All languages");
    }
    QVERIFY2(weak.isEmpty(), qPrintable(weak.join('\n')));
    // The marks lie between the text and its background, at the strength that the text area gives them: every color of the code on them.
    for (const char *name : {"Smart Highlighting", "Find Mark Style", "Mark Style 1", "Mark Style 2", "Mark Style 3", "Mark Style 4", "Mark Style 5", "Find matches highlight all",
                             "Tags match highlighting", "Tags attribute"}) {
        const QColor mark = backgroundOf(name);
        const auto part = [](int above, int below) { return below + (above - below) * text_marks::transparency / 255; };
        const QColor behind = theme.normalBackground();
        const QColor shown(part(mark.red(), behind.red()), part(mark.green(), behind.green()), part(mark.blue(), behind.blue()));
        QVERIFY2(shown != behind, name);
        for (const auto &[where, text] : letters)
            QVERIFY2(chrono::contrast(text, shown) >= 7, qPrintable(QString("%1: %2, %3 on %4").arg(name, where, text.name(), shown.name())));
    }
    // Their frames stand out, and so do those of the matching brackets and the current line.
    for (const char *name : {"Smart Highlighting", "Find Mark Style", "Mark Style 1", "Mark Style 2", "Mark Style 3", "Mark Style 4", "Mark Style 5", "Find matches highlight all",
                             "Tags match highlighting", "Tags attribute", "Brace highlight style", "Current line background colour"}) {
        const std::optional<QColor> border = theme.borderOf(name);
        QVERIFY2(border.has_value(), name);
        QVERIFY2(chrono::contrast(*border, theme.normalBackground()) >= 3 && chrono::contrast(*border, caretLine) >= 3, name);
    }
    for (int number = 1; isDark && number <= 5; ++number)
        QVERIFY(chrono::contrast(QColor(255, 255, 255), backgroundOf(qPrintable(QString("Tab color dark mode %1").arg(number)))) >= 7);
}

void TestLayeredThemes::aBorderIsKeptAndInherited()
{
    const QString part = "Mark Style 1";
    LayeredTheme theme = shipped("chrono-dark");
    QVERIFY(!layered_theme::complete(theme).borderOf(part));
    theme.general[part].border = QColor("#12AB34");
    const std::optional<LayeredTheme> again = theme_json::read(theme_json::write(theme));
    QVERIFY(again.has_value());
    QCOMPARE(again->general.at(part).border, theme.general[part].border);
    QCOMPARE(layered_theme::complete(*again).borderOf(part), std::optional(QColor("#12AB34")));
    // The background is what it was.
    QCOMPARE(layered_theme::complete(*again).global(part)->background, layered_theme::complete(shipped("chrono-dark")).global(part)->background);
    // The format of other programs has none.
    QVERIFY(!theme_export::text(theme).contains("12AB34"));
}

QTEST_MAIN(TestLayeredThemes)
#include "test_layered_themes.moc"
