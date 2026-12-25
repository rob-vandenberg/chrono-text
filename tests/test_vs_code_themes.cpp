#include "theme_editor_fixture.h"

#include "chrono/dialog/c_window_blocker.h"
#include "chrono/look/contrast.h"
#include "chrono/look/window_colours.h"
#include "chrono/sections_window/pages/c_general_section.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_json.h"
#include "editor_themes/theme_parts.h"
#include "editor_themes/vs_code_colors.h"
#include "editor_themes/vs_code_editor_colors.h"
#include "editor_themes/vs_code_export.h"
#include "editor_themes/vs_code_table.h"
#include "editor_themes/vs_code_ui_colors.h"
#include "import_export/color_choices.h"
#include "import_export/export_window.h"
#include "import_export/import_and_export.h"
#include "import_export/import_window.h"
#include "import_export/imported_file.h"
#include "import_export/part_tick.h"
#include "keyboard_commands.h"

#include <QButtonGroup>
#include <QFileDialog>

// --- Version ------------------------------------------------------------
// test_vs_code_themes.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

using chrono::ColourRole;
using chrono::ColourTable;

namespace {

// With comments, commas too many, a color with an opacity, a later row that wins, and rows for one language.
const QByteArray night = R"({
    // a theme for the night
    "type": "dark",
    "colors": {
        "editorWidget.background": "#0A1A2A",
        "editor.background": "#102030", /* blue */
        "editor.foreground": "#E0E0F0",
        "editor.selectionBackground": "#FFFFFF80",
        "editorCursor.foreground": "#FFCC00",
        "editorLineNumber.foreground": "#8090A0",
        "sideBar.background": "#0A1A2A",
        "focusBorder": "#3366CC",
        "foreground": "#0B1B2B",
    },
    "tokenColors": [
        {"scope": "comment", "settings": {"foreground": "#111111"}},
        {"scope": ["comment", "punctuation.definition.comment"], "settings": {"foreground": "#66AA66", "fontStyle": "italic"}},
        {"scope": "keyword, storage", "settings": {"foreground": "#CC88FF", "background": "#770000"}},
        {"scope": "string", "settings": {"foreground": "#FFAA88"}},
        {"scope": "string.regexp", "settings": {"foreground": "#FF6666"}},
        {"scope": "string.python", "settings": {"foreground": "#00FF88"}},
        {"scope": "source.css entity.name.tag", "settings": {"foreground": "#ABCDEF"}},
        {"scope": "markup.inserted", "settings": {"foreground": "#00DD00"}},
        {"scope": "comment string", "settings": {"foreground": "#010101"}},
    ],
})";
const QByteArray onlyText = R"({"type": "light", "tokenColors": [{"scope": "keyword", "settings": {"foreground": "#0000AA"}}]})";
const QByteArray onlyUi = R"({"type": "light", "colors": {"editorWidget.background": "#F0E8D8", "button.background": "#886622"}})";

QString words(const ColourTable &colors, const chrono::TextOnBackgrounds &each, ColourRole background)
{
    return QString("%1 %2 on %3 %4").arg(chrono::colourRoleKey(each.text), colors.colour(each.text).name(), chrono::colourRoleKey(background), colors.colour(background).name());
}

// "#rrggbb" or "rgba(r, g, b, a)", as a browser writes them; nothing where VS Code has no color.
std::optional<QColor> shownColor(const QJsonValue &value)
{
    const QString text = value.toString();
    if (text.isEmpty())
        return std::nullopt;
    if (text.startsWith('#'))
        return QColor(text);
    const QStringList parts = text.section('(', 1).chopped(1).split(',');
    QColor color(parts[0].toInt(), parts[1].toInt(), parts[2].toInt());
    color.setAlphaF(parts[3].toFloat());
    return color;
}

void checkTexts(const ColourTable &colors)
{
    for (const chrono::TextOnBackgrounds &each : chrono::textsOnBackgrounds()) {
        for (const ColourRole background : each.isDisabled ? QList<ColourRole>() : each.backgrounds)
            QVERIFY2(chrono::contrast(colors.colour(each.text), colors.colour(background)) >= 3, qPrintable(words(colors, each, background)));
    }
}

} // namespace

// The color themes of VS Code: their import into the editor themes and into Custom, and their export.
class TestVsCodeThemes : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void init()
    {
        start();
        QVERIFY(m_files.isValid());
        // As main() does.
        connect(m_appearance.get(), &Appearance::themeChanged, m_window.get(), [this] { styler()->showMode(textModeOf(m_window.get())); });
        write(at("Night.jsonc"), night);
        write(at("Text.json"), onlyText);
        write(at("Interface.json"), onlyUi);
    }
    void cleanup() { finish(); }

    void aThemeIsKnownByItsContent();
    void theColorsAreThoseOfVsCode_data();
    void theColorsAreThoseOfVsCode();
    void aChangedColorChangesWhatFollowsIt();
    void anIncludedFileIsBelowTheTheme();
    void theEditorColors();
    void theClosestRowOfTheSyntaxCounts();
    void theBorders();
    void whatVsCodeLeavesToTheSyntax();
    void theLanguagesWithoutStandardColors();
    void theUiColors();
    void aTextOnDarkAndLightBackgroundsCanBeRead();
    void exportedAndImportedAgainIsTheSame();
    void moreThemes();
    void importInTheThemeEditor();
    void cancelInTheThemeEditorPutsEverythingBack();
    void aThemeOfTheOtherModeIsReplaced();
    void theSameThemeAgainIsChosen();
    void anImportedThemeThatIsDeletedChoosesNothing();
    void importedThemesAreNotLostWithNewAndDelete();
    void uiColorsOfPreferencesAreNotOfTheThemeEditor();
    void uiColorsThatCannotBeKept();
    void importInPreferences();
    void importInTheMenuFile();
    void theTickBoxesFollowTheFiles();
    void exportInTheMenuFile();

private:
    QString at(const QString &name) const { return m_files.filePath(name); }
    static QColor windowColor() { return QApplication::palette().color(QPalette::Window); }
    TextStyler *styler() const { return m_window->textStyler(); }
    // Imports a file in the Preferences window.
    void importHere(const QString &name, ColorChoices choices = {});

    QTemporaryDir m_files;
};

void TestVsCodeThemes::aThemeIsKnownByItsContent()
{
    QVERIFY(vs_code_theme::read(night)->isDark());
    QVERIFY(!vs_code_theme::read(onlyText)->isDark());
    // Without a type the background says it.
    QVERIFY(!vs_code_theme::read(R"({"colors": {"editor.background": "#FFFFFF"}})")->isDark());
    QVERIFY(vs_code_theme::read(R"({"colors": {"editor.background": "#000"}})")->isDark());
    for (const auto &[type, kind] : {std::pair("dark", VsCodeKind::Dark), std::pair("light", VsCodeKind::Light), std::pair("hc", VsCodeKind::HighContrastDark),
                                     std::pair("hcDark", VsCodeKind::HighContrastDark), std::pair("hc-black", VsCodeKind::HighContrastDark),
                                     std::pair("hcLight", VsCodeKind::HighContrastLight), std::pair("hc-light", VsCodeKind::HighContrastLight)})
        QVERIFY2(vs_code_theme::read(QByteArray("{'type': '").append(type).append("', 'colors': {'foreground': '#808080'}}").replace('\'', '"'))->kind == kind, type);
    QCOMPARE(vs_code_theme::read(R"({"colors": {"a": "#1234"}})")->colors.at("a"), QColor(0x11, 0x22, 0x33, 0x44));
    for (const QByteArray &other : {QByteArray(), QByteArray("{}"), QByteArray("[1]"), QByteArray(R"({"colors": {"a": "red"}})"), QByteArray(R"({"Settings": {}})"),
                                    theme_json::write(*theme_files::shipped(text_themes::darkDefault)), night.left(400)})
        QVERIFY2(!vs_code_theme::read(other), other.left(60).constData());
}

void TestVsCodeThemes::theColorsAreThoseOfVsCode_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<VsCodeKind>("kind");
    QTest::newRow("dark") << QByteArray() << VsCodeKind::Dark;
    QTest::newRow("light") << QByteArray() << VsCodeKind::Light;
    QTest::newRow("hc-black") << QByteArray() << VsCodeKind::HighContrastDark;
    QTest::newRow("hc-light") << QByteArray() << VsCodeKind::HighContrastLight;
    QTest::newRow("made-up") << read(QFINDTESTDATA("data/vs-code-made-up-theme.json")) << VsCodeKind::Dark;
}

// What VS Code itself shows with a theme that has no colors, and with one that has some, measured there.
void TestVsCodeThemes::theColorsAreThoseOfVsCode()
{
    QFETCH(const QByteArray, theme);
    QFETCH(const VsCodeKind, kind);
    const VsCodeColors colors(theme.isEmpty() ? VsCodeTheme{.kind = kind, .colors = {}, .rows = {}} : *vs_code_theme::read(theme));
    const QJsonObject shown = QJsonDocument::fromJson(read(QFINDTESTDATA("data/vs-code-shows.json"))).object()[QLatin1String(QTest::currentDataTag())].toObject();
    QVERIFY(shown.size() > 100);
    for (const QString &name : vs_code_table::defaults().keys()) {
        QVERIFY2(shown.contains(name), qPrintable(name));
        const std::optional<QColor> expected = shownColor(shown[name]);
        const std::optional<QColor> color = colors.color(name);
        const QString message = name + ' ' + shown[name].toString("nothing") + ' ' + (color ? color->name(QColor::HexArgb) : QString("nothing"));
        QVERIFY2(expected.has_value() == color.has_value(), qPrintable(message));
        if (!expected)
            continue;
        QVERIFY2(std::abs(expected->alpha() - color->alpha()) <= 2, qPrintable(message));
        // One step of 255, which is what the rounding of a browser takes; a color that can't be seen has none.
        if (expected->alpha() > 0) {
            for (const auto part : {&QColor::red, &QColor::green, &QColor::blue})
                QVERIFY2(std::abs(((*expected).*part)() - ((*color).*part)()) <= 1, qPrintable(message));
        }
    }
}

void TestVsCodeThemes::aChangedColorChangesWhatFollowsIt()
{
    VsCodeTheme theme;
    theme.colors["foreground"] = QColor("#40FF80");
    theme.colors["editor.background"] = QColor("#203040");
    const VsCodeColors colors(theme);
    const auto isLike = [&colors](const char *name, const char *color) { return colors.color(name) && QColor(colors.color(name)->rgb()) == QColor(color); };
    QVERIFY(isLike("descriptionForeground", "#40FF80") && colors.color("descriptionForeground")->alpha() < 255);
    QVERIFY(isLike("editorGutter.background", "#203040"));
    QVERIFY(isLike("tab.activeBackground", "#203040"));
    // In the text area and in the windows.
    QCOMPARE(vs_code_editor_colors::from(theme).general.at("Fold margin").background, QColor("#203040"));
    QCOMPARE(vs_code_ui_colors::from(theme).colour(ColourRole::SelectedTab), QColor("#203040"));
    QCOMPARE(vs_code_ui_colors::from(theme).colour(ColourRole::Text), QColor("#40FF80"));
}

void TestVsCodeThemes::anIncludedFileIsBelowTheTheme()
{
    write(at("base.json"), R"({"type": "light", "colors": {"editor.background": "#FFFFF0", "editor.foreground": "#101010"},
        "tokenColors": [{"scope": "comment", "settings": {"foreground": "#008000"}}, {"scope": "string", "settings": {"foreground": "#800000"}}]})");
    write(at("above.json"), R"({"include": "./base.json", "colors": {"editor.foreground": "#202020"},
        "tokenColors": [{"scope": "comment", "settings": {"foreground": "#007070"}}]})");
    const std::optional<VsCodeTheme> theme = vsCodeThemeIn(at("above.json"));
    QVERIFY(theme && theme->kind == VsCodeKind::Light);
    const LayeredTheme colors = vs_code_editor_colors::from(*theme);
    QCOMPARE(colors.general.at("Default Style").background, QColor("#FFFFF0"));
    QCOMPARE(colors.general.at("Default Style").text, QColor("#202020"));
    QCOMPARE(colors.standard.at(StandardColor::Comments).text, QColor("#007070"));
    QCOMPARE(colors.standard.at(StandardColor::Strings).text, QColor("#800000"));
    // Also in File > Import and in Preferences, and when a file says nothing else.
    write(at("only.json"), R"({"include": "./base.json"})");
    for (const char *name : {"above.json", "only.json"}) {
        const ImportedFile found = findParts(at(name), m_window->keyboardCommands());
        QVERIFY2(found.parts.size() == 1 && found.parts.front().colors, name);
        QCOMPARE(vs_code_editor_colors::from(*found.parts.front().colors).standard.at(StandardColor::Strings).text, QColor("#800000"));
    }
    // Without the other file the theme is what it says itself, and two that name each other come to an end.
    QVERIFY(QFile::remove(at("base.json")));
    QCOMPARE(vsCodeThemeIn(at("above.json"))->colors.size(), std::size_t(1));
    write(at("base.json"), R"({"include": "./above.json", "colors": {"foreground": "#111111"}})");
    QVERIFY(vsCodeThemeIn(at("above.json"))->colors.contains("foreground"));
}

void TestVsCodeThemes::theEditorColors()
{
    const LayeredTheme theme = vs_code_editor_colors::from(*vs_code_theme::read(night));
    QVERIFY(theme.isDark && theme.changedTheme.isEmpty());
    QCOMPARE(theme.general.at("Default Style").text, QColor("#E0E0F0"));
    QCOMPARE(theme.general.at("Default Style").background, QColor("#102030"));
    // Half white over the background.
    QCOMPARE(theme.general.at("Selected text colour").background, QColor("#889098"));
    QCOMPARE(theme.general.at("Caret colour").text, QColor("#FFCC00"));
    QCOMPARE(theme.standard.at(StandardColor::Comments).text, QColor("#66AA66"));
    QCOMPARE(theme.standard.at(StandardColor::Keywords).text, QColor("#CC88FF"));
    QCOMPARE(theme.standard.at(StandardColor::Types).text, QColor("#CC88FF"));  // storage has storage.type
    QCOMPARE(theme.standard.at(StandardColor::Strings).text, QColor("#FFAA88"));
    QCOMPARE(theme.standard.at(StandardColor::RegularExpressions).text, QColor("#FF6666"));
    // What the file lacks is as in VS Code: a tag without a row is normal text, and a margin has the background of the text.
    QCOMPARE(theme.standard.at(StandardColor::Tags).text, QColor("#E0E0F0"));
    for (const char *margin : {"Line number margin", "Bookmark margin", "Change History margin", "Fold margin"})
        QCOMPARE(theme.general.at(margin).background, QColor("#102030"));
    QCOMPARE(theme.general.at("Line number margin").text, QColor("#8090A0"));
    // The background in a row for the syntax isn't one of VS Code.
    QVERIFY(theme.standard.at(StandardColor::Keywords).background.value_or(QColor("#102030")) == QColor("#102030"));
    const TextTheme complete = layered_theme::complete(theme);
    // Only the tab colors are those of the program.
    for (const auto &[name, values] : layered_theme::root(true).general)
        QCOMPARE(theme.general.contains(name), !name.startsWith("Tab color"));
    // One language alone, and the italic of the comments.
    const auto look = [&complete](const char *language, StandardColor standard) {
        const theme_parts::Language *known = theme_parts::language(language);
        for (const ThemeStyle &style : complete.lexer(language)->styles) {
            if (known->part(style.id)->standard == standard)
                return style;
        }
        return ThemeStyle();
    };
    QCOMPARE(look("python", StandardColor::Strings).foreground, QColor("#00FF88"));
    QCOMPARE(look("cpp", StandardColor::Strings).foreground, QColor("#FFAA88"));
    QCOMPARE(look("css", StandardColor::Tags).foreground, QColor("#ABCDEF"));
    QCOMPARE(look("cpp", StandardColor::Comments).fontStyle, 2);
}

void TestVsCodeThemes::theClosestRowOfTheSyntaxCounts()
{
    const auto standardOf = [](const QByteArray &rows) { return vs_code_editor_colors::from(*vs_code_theme::read(R"({"type": "light", "tokenColors": [)" + rows + "]}")).standard; };
    const QByteArray keyword = R"({"scope": "keyword", "settings": {"foreground": "#0000F0"}})";
    const QByteArray control = R"({"scope": "keyword.control", "settings": {"foreground": "#A000D0"}})";
    const QByteArray around = R"({"scope": ["meta.preprocessor", "markup.heading", "storage"], "settings": {"foreground": "#606060"}})";
    auto standard = standardOf(around + ',' + control + ',' + keyword);
    QCOMPARE(standard.at(StandardColor::Keywords).text, QColor("#A000D0"));
    QCOMPARE(standard.at(StandardColor::Preprocessor).text, QColor("#A000D0"));
    QCOMPARE(standard.at(StandardColor::Operators).text, QColor("#0000F0"));
    // A row for the scope above counts below it, and only then the scope around it.
    standard = standardOf(around + ',' + keyword);
    QCOMPARE(standard.at(StandardColor::Keywords).text, QColor("#0000F0"));
    QCOMPARE(standard.at(StandardColor::Preprocessor).text, QColor("#0000F0"));
    standard = standardOf(around);
    QCOMPARE(standard.at(StandardColor::Preprocessor).text, QColor("#606060"));
    QCOMPARE(standard.at(StandardColor::Headings).text, QColor("#606060"));
    standard = standardOf(around + R"(, {"scope": "keyword.control.directive", "settings": {"foreground": "#101010"}}, {"scope": "entity.name.section", "settings": {"foreground": "#202020"}},
        {"scope": "storage.modifier", "settings": {"foreground": "#303030"}}, {"scope": "string", "settings": {"foreground": "#404040"}},
        {"scope": "string.quoted.double", "settings": {"foreground": "#505050"}}, {"scope": "comment", "settings": {"foreground": "#707070"}},
        {"scope": "comment.line", "settings": {"foreground": "#808080"}}, {"scope": "entity.name.type", "settings": {"foreground": "#909090"}},
        {"scope": "entity.name.type.class", "settings": {"foreground": "#A0A0A0"}})");
    QCOMPARE(standard.at(StandardColor::Preprocessor).text, QColor("#101010"));
    QCOMPARE(standard.at(StandardColor::Headings).text, QColor("#202020"));
    QCOMPARE(standard.at(StandardColor::Keywords).text, QColor("#303030"));
    QCOMPARE(standard.at(StandardColor::Strings).text, QColor("#505050"));
    QCOMPARE(standard.at(StandardColor::Comments).text, QColor("#808080"));
    QCOMPARE(standard.at(StandardColor::Classes).text, QColor("#A0A0A0"));
    // An escape sequence stands in a string.
    QCOMPARE(standard.at(StandardColor::EscapeSequences).text, QColor("#505050"));
    // A row with only bold or italic leaves the color to the next scope, and a style of a scope after the color doesn't count.
    const LayeredTheme styled = vs_code_editor_colors::from(*vs_code_theme::read(R"({"type": "light", "tokenColors": [
        {"scope": ["constant.character.escape", "keyword.control.directive"], "settings": {"fontStyle": "bold"}}, {"scope": "string", "settings": {"foreground": "#404040"}},
        {"scope": "keyword", "settings": {"foreground": "#0000F0"}}, {"scope": "storage", "settings": {"fontStyle": "italic"}}]})"));
    QCOMPARE(styled.standard.at(StandardColor::EscapeSequences).text, QColor("#404040"));
    QCOMPARE(styled.standard.at(StandardColor::Preprocessor).text, QColor("#0000F0"));
    const theme_parts::Language *cpp = theme_parts::language("cpp");
    const TextTheme shown = layered_theme::complete(styled);
    const auto styleOf = [&](StandardColor color) {
        for (const ThemeStyle &style : shown.lexer("cpp")->styles) {
            if (cpp->part(style.id)->standard == color)
                return style.fontStyle.value_or(0);
        }
        return -1;
    };
    QCOMPARE(styleOf(StandardColor::Preprocessor), 1);
    QCOMPARE(styleOf(StandardColor::Keywords), 0);
}

void TestVsCodeThemes::theBorders()
{
    const QString line = "Current line background colour";
    const auto of = [](const QByteArray &colors) { return *vs_code_theme::read(R"({"type": "dark", "colors": {"editor.background": "#101112")" + colors + "}}"); };
    const auto lineOf = [&](const QByteArray &colors) { return vs_code_editor_colors::from(of(colors)).general.at(line); };
    const QColor behind("#101112");
    // The frame of VS Code counts only when the file says nothing of the line.
    QCOMPARE(lineOf("").border, QColor("#282828"));
    QCOMPARE(lineOf("").background, behind);
    QVERIFY(!lineOf(R"(, "editor.lineHighlightBackground": "#203040")").border);
    QCOMPARE(lineOf(R"(, "editor.lineHighlightBackground": "#203040")").background, QColor("#203040"));
    const QByteArray framed = R"(, "editor.lineHighlightBorder": "#405060")";
    QCOMPARE(lineOf(framed).border, QColor("#405060"));
    QCOMPARE(lineOf(framed).background, behind);
    const QByteArray both = framed + R"(, "editor.lineHighlightBackground": "#203040")";
    QCOMPARE(lineOf(both).border, QColor("#405060"));
    QCOMPARE(lineOf(both).background, QColor("#203040"));
    const LayeredTheme plain = vs_code_editor_colors::from(of(""));
    QCOMPARE(plain.general.at("Brace highlight style").border, QColor("#888888"));
    QVERIFY(!plain.general.at("Find Mark Style").border && !plain.general.at("Smart Highlighting").border);
    // Written and read again it is the same, also where there is no frame and VS Code would draw one.
    LayeredTheme unframed = vs_code_editor_colors::from(of(both + R"(, "editor.findMatchBorder": "#708090")"));
    unframed.general["Brace highlight style"].border.reset();
    const VsCodeTheme written = *vs_code_theme::read(vs_code_export::text(unframed));
    QCOMPARE(written.colors.at("editorBracketMatch.border").alpha(), 0);
    const LayeredTheme again = vs_code_editor_colors::from(written);
    QVERIFY(!again.general.at("Brace highlight style").border);
    QCOMPARE(again.general.at("Find Mark Style").border, QColor("#708090"));
    QCOMPARE(again.general.at(line).border, QColor("#405060"));
    QCOMPARE(again.general.at(line).background, QColor("#203040"));
}

void TestVsCodeThemes::whatVsCodeLeavesToTheSyntax()
{
    // VS Code has no color for selected text and matching brackets: they keep those of the syntax.
    const TextTheme without = layered_theme::complete(vs_code_editor_colors::from(*vs_code_theme::read(night)));
    QVERIFY(!without.hasSelectionText);
    QVERIFY(!without.global("Brace highlight style")->foreground);
    const TextTheme with = layered_theme::complete(vs_code_editor_colors::from(*vs_code_theme::read(
        R"({"type": "dark", "colors": {"editor.selectionForeground": "#FEDCBA", "editorBracketMatch.foreground": "#ABCDEF"}})")));
    QVERIFY(with.hasSelectionText);
    QCOMPARE(with.global("Selected text colour")->foreground, QColor("#FEDCBA"));
    QCOMPARE(with.global("Brace highlight style")->foreground, QColor("#ABCDEF"));
}

void TestVsCodeThemes::theLanguagesWithoutStandardColors()
{
    const LayeredTheme theme = vs_code_editor_colors::from(*vs_code_theme::read(night));
    // VS Code's own red of the terminal, a row for what was added, and normal text for what was deleted.
    QCOMPARE(theme.languages.at("errorlist").parts.at(41).text, QColor("#CD3131"));
    QCOMPARE(theme.languages.at("diff").parts.at(6).text, QColor("#00DD00"));
    QCOMPARE(theme.languages.at("diff").parts.at(5).text, QColor("#E0E0F0"));
    // No part shows a color of the program's own theme.
    for (const auto &[language, values] : layered_theme::root(true).languages) {
        for (const auto &[number, part] : values.parts) {
            const QString where = QString("%1 %2").arg(language).arg(number);
            if (part.text)
                QVERIFY2(theme.languages.at(language).parts.at(number).text, qPrintable(where));
            if (part.background)
                QVERIFY2(theme.languages.at(language).parts.at(number).background, qPrintable(where));
        }
    }
}

void TestVsCodeThemes::theUiColors()
{
    const VsCodeTheme theme = *vs_code_theme::read(night);
    const ColourTable colors = vs_code_ui_colors::from(theme);
    QVERIFY(colors.isDark());
    QCOMPARE(colors.colour(ColourRole::WindowBackground), QColor("#0A1A2A"));
    QCOMPARE(colors.colour(ColourRole::FocusRing), QColor("#3366CC"));
    // VS Code's own color of a field in a dark theme.
    QCOMPARE(colors.colour(ColourRole::FieldBackground), QColor("#3C3C3C"));
    QCOMPARE(colors.colour(ColourRole::SidebarBackground), QColor("#0A1A2A"));
    // The text of the file is as dark as its background.
    checkTexts(colors);
    QVERIFY(!vs_code_ui_colors::areIn(*vs_code_theme::read(onlyText)) && vs_code_editor_colors::areIn(*vs_code_theme::read(onlyText)));
    QVERIFY(vs_code_ui_colors::areIn(*vs_code_theme::read(onlyUi)) && !vs_code_editor_colors::areIn(*vs_code_theme::read(onlyUi)));
}

void TestVsCodeThemes::aTextOnDarkAndLightBackgroundsCanBeRead()
{
    checkTexts(vs_code_ui_colors::from(*vs_code_theme::read(R"({"type": "light", "colors": {"foreground": "#333333", "editorWidget.background": "#F8F8F8",
        "sideBar.background": "#202020", "sideBar.foreground": "#DDDDDD", "input.background": "#101010", "titleBar.activeBackground": "#300030",
        "list.hoverBackground": "#FFFFFF", "tab.activeBackground": "#000000", "list.activeSelectionBackground": "#808080"}})")));
}

void TestVsCodeThemes::exportedAndImportedAgainIsTheSame()
{
    for (const QString &name : text_themes::names()) {
        const LayeredTheme theme = *theme_files::shipped(name);
        const std::optional<VsCodeTheme> first = vs_code_theme::read(vs_code_export::text(theme));
        QVERIFY2(first && first->isDark() == theme.isDark, qPrintable(name));
        const LayeredTheme again = vs_code_editor_colors::from(*first);
        const TextTheme before = layered_theme::complete(theme);
        const TextTheme after = layered_theme::complete(again);
        for (const StandardColor color : standard_colors::all()) {
            const QString part = standard_colors::nameOf(color);
            QVERIFY2(after.global(part)->foreground == before.global(part)->foreground.value_or(before.normalText()), qPrintable(name + ' ' + part));
        }
        // In every language too, where the parts with one standard color look the same.
        for (const theme_parts::Language &language : theme_parts::languages()) {
            if (language.name == "javascript")  // written as javascript.js
                continue;
            for (const StandardColor color : standard_colors::all()) {
                std::vector<std::pair<QColor, int>> looks;
                std::vector<std::pair<QColor, int>> looksAfter;
                for (const auto &[from, to] : {std::pair(&before, &looks), std::pair(&after, &looksAfter)}) {
                    for (const ThemeStyle &style : from->lexer(language.name)->styles) {
                        if (const theme_parts::Part *known = language.part(style.id); known != nullptr && known->standard == color)
                            to->emplace_back(style.foreground.value_or(from->normalText()), style.fontStyle.value_or(0));
                    }
                }
                if (std::all_of(looks.begin(), looks.end(), [&looks](const auto &each) { return each == looks.front(); }))
                    QVERIFY2(looks == looksAfter, qPrintable(name + ' ' + language.name + ' ' + standard_colors::nameOf(color)));
            }
        }
        // What was added and deleted, and the colors of a terminal, but for those that can't be read.
        const auto colorIn = [](const TextTheme &from, const char *language, int number) {
            const std::vector<ThemeStyle> &styles = from.lexer(language)->styles;
            return std::find_if(styles.begin(), styles.end(), [number](const ThemeStyle &each) { return each.id == number; })->foreground.value_or(from.normalText());
        };
        for (const int number : {5, 6})
            QVERIFY2(colorIn(before, "diff", number) == colorIn(after, "diff", number), qPrintable(QString("%1 diff %2").arg(name).arg(number)));
        for (int number = 40; number <= 55; ++number) {
            if (number == (theme.isDark ? 40 : 47))
                continue;  // black in a dark theme and white in a light one are those of the background
            const QColor color = colorIn(before, "errorlist", number);
            if (chrono::contrast(color, before.normalBackground()) >= 3)
                QVERIFY2(color == colorIn(after, "errorlist", number), qPrintable(QString("%1 errorlist %2").arg(name).arg(number)));
        }
        const auto behindIn = [isDark = theme.isDark](const TextTheme &from) {
            const std::vector<ThemeStyle> &styles = from.lexer("escseq")->styles;
            return std::find_if(styles.begin(), styles.end(), [isDark](const ThemeStyle &each) { return each.name == (isDark ? "DEFAULT on BLACK" : "DEFAULT on WHITE"); })->background;
        };
        QVERIFY2(behindIn(before).has_value() && behindIn(before) == behindIn(after), qPrintable(name));
        for (const char *part : {"Default Style", "Line number margin", "Caret colour", "Selected text colour", "Current line background colour", "Indent guideline style",
                                 "Brace highlight style", "White space symbol", "Edge colour", "Smart Highlighting", "Find matches highlight all"}) {
            // A text color for selected text that the theme doesn't use is not written: VS Code would show it.
            const bool isUnused = QByteArray(part) == "Selected text colour" && !before.hasSelectionText;
            if (isUnused)
                QVERIFY2(!after.hasSelectionText, qPrintable(name));
            else if (before.global(part)->foreground && QByteArray(part) != "Smart Highlighting" && QByteArray(part) != "Find matches highlight all" && QByteArray(part) != "Current line background colour")
                QVERIFY2(after.global(part)->foreground == before.global(part)->foreground, qPrintable(name + ' ' + part));
            if (before.global(part)->background && !QByteArrayList({"Caret colour", "Indent guideline style", "White space symbol", "Edge colour"}).contains(part))
                QVERIFY2(after.global(part)->background == before.global(part)->background, qPrintable(name + ' ' + part));
        }
        // The second time nothing at all is lost; only a color of a terminal that could not be read was changed the first time.
        const std::optional<VsCodeTheme> second = vs_code_theme::read(vs_code_export::text(again));
        QCOMPARE(second->colors.size(), first->colors.size());
        for (const auto &[key, color] : first->colors) {
            const bool isMadeReadable = key.startsWith("terminal.") && chrono::contrast(color, before.normalBackground()) < 3;
            QVERIFY2(isMadeReadable || second->colors.at(key) == color, qPrintable(name + ' ' + key));
        }
        const LayeredTheme third = vs_code_editor_colors::from(*second);
        QVERIFY2(third.standard == again.standard, qPrintable(name));
        const TextTheme last = layered_theme::complete(third);
        for (const LexerTheme &lexer : after.lexers) {
            if (lexer.name == "escseq")  // pairs of the colors of a terminal, compared above
                continue;
            for (const ThemeStyle &style : lexer.styles) {
                const auto same = std::find_if(last.lexer(lexer.name)->styles.begin(), last.lexer(lexer.name)->styles.end(), [&style](const ThemeStyle &each) { return each.id == style.id; });
                QVERIFY2(same->foreground == style.foreground && same->fontStyle.value_or(0) == style.fontStyle.value_or(0), qPrintable(name + ' ' + lexer.name + ' ' + style.name));
            }
        }
    }
    for (const ColourTable &colors : {ColourTable::dark(), ColourTable::light(), ColourTable::highContrastDark(), ColourTable::highContrastLight()}) {
        VsCodeTheme theme;
        theme.kind = colors.isDark() ? VsCodeKind::Dark : VsCodeKind::Light;
        vs_code_ui_colors::addTo(theme, colors);
        const ColourTable again = vs_code_ui_colors::from(*vs_code_theme::read(vs_code_theme::write(theme)));
        VsCodeTheme second;
        vs_code_ui_colors::addTo(second, again);
        for (const auto &[name, color] : theme.colors) {
            // But for a text that can't be read.
            if (second.colors.at(name) != color)
                QVERIFY2(name.endsWith("oreground") || name == "foreground", qPrintable(name + ' ' + color.name() + ' ' + second.colors.at(name).name()));
        }
        checkTexts(again);
    }
}

// The themes in the folder that CHRONO_TEXT_MORE_THEMES names, for whoever wants to try others.
void TestVsCodeThemes::moreThemes()
{
    const QDir folder(qEnvironmentVariable("CHRONO_TEXT_MORE_THEMES", "/nonexistent"));
    if (!folder.exists())
        QSKIP("no folder with other themes");
    for (const QString &file : folder.entryList({"*.json", "*.jsonc"})) {
        const std::optional<VsCodeTheme> theme = vsCodeThemeIn(folder.filePath(file));
        QVERIFY2(theme.has_value(), qPrintable(file));
        checkTexts(vs_code_ui_colors::from(*theme));
        const LayeredTheme editor = vs_code_editor_colors::from(*theme);
        QCOMPARE(editor.general.at("Default Style").background, theme->colors.at("editor.background"));
        QVERIFY(editor.standard.size() > 8);
    }
}

void TestVsCodeThemes::importInTheThemeEditor()
{
    choosesFiles({at("Night.jsonc")});
    window()->importButton()->click();
    // It shows at once, and no file is written yet.
    QCOMPARE(window()->edited().name(), QString("Night.json"));
    QCOMPARE(window()->themeList()->currentData().toString(), QString("Night.json"));
    QCOMPARE(styler()->theme().normalBackground(), QColor("#102030"));
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::Custom);
    QCOMPARE(windowColor(), QColor("#0A1A2A"));
    QVERIFY(window()->applyButton()->isEnabled());
    QVERIFY(!QFile::exists(text_themes::ownFile("Night.json")) && !QFile::exists(Appearance::customFile()));
    window()->okButton()->click();
    QVERIFY(QFile::exists(text_themes::ownFile("Night.json")) && QFile::exists(Appearance::customFile()));
    QTRY_VERIFY(window() == nullptr);
    // The theme for dark mode is used, because Custom is dark.
    QCOMPARE(styler()->modeThemes().dark, QString("Night.json"));
    QCOMPARE(styler()->themeInUse(), QString("Night.json"));
    QCOMPARE(m_settings->value("editor/dark-mode-colors").toString(), QString("Night.json"));
    QCOMPARE(m_settings->value("appearance/theme").toString(), QString("custom"));
}

void TestVsCodeThemes::cancelInTheThemeEditorPutsEverythingBack()
{
    const QString theme = window()->edited().name();
    const QColor before = windowColor();
    const chrono_text::Theme mode = m_appearance->theme();
    choosesFiles({at("Night.jsonc"), at("Interface.json")});
    window()->importButton()->click();
    // One set of UI colors: the last file that has them.
    QCOMPARE(windowColor(), QColor("#F0E8D8"));
    // Preferences shows the choices that change here, so it asks first.
    answer("Cancel", [this] { m_preferences->open(); });
    QVERIFY(m_preferences->window() == nullptr);
    answer("Discard", [this] { window()->cancelButton()->click(); });
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(windowColor(), before);
    QCOMPARE(m_appearance->theme(), mode);
    QVERIFY(!m_appearance->hasCustom() && !styler()->themeNames().contains("Night.json"));
    QCOMPARE(styler()->themeInUse(), theme);
    m_preferences->openThemeEditor();
    // The UI colors alone are a change too.
    choosesFiles({at("Interface.json")});
    window()->importButton()->click();
    QCOMPARE(window()->edited().name(), theme);
    QVERIFY(answer("Discard", [this] { window()->cancelButton()->click(); }).contains("Save the UI colors you imported?"));
    QCOMPARE(windowColor(), before);
}

void TestVsCodeThemes::aThemeOfTheOtherModeIsReplaced()
{
    // Light ones with the names of a shipped dark theme and of an own one.
    LayeredTheme dark;
    dark.isDark = true;
    dark.general["Default Style"].background = QColor("#101010");
    QVERIFY(theme_files::save("Mine.json", dark));
    styler()->readThemesAgain();
    QCOMPARE(theme_files::isDark("Monokai.json"), true);
    for (const QString name : {"Monokai.json", "Mine.json"}) {
        write(at(name), R"({"type": "light", "colors": {"editor.background": "#FFFEF0", "editor.foreground": "#102030"}})");
        choosesFiles({at(name)});
        answer("Overwrite", [this] { window()->importButton()->click(); });
        window()->applyButton()->click();
        QVERIFY(!window()->hasChanges());
        QCOMPARE(theme_files::isDark(name), false);
        QVERIFY(!theme_files::read(text_themes::ownFile(name))->isDark);
        QCOMPARE(styler()->modeThemes().light, name);
        QVERIFY(text_themes::names(false).contains(name) && !text_themes::names(true).contains(name));
        QCOMPARE(text_themes::load(name).normalBackground(), QColor("#FFFEF0"));
    }
    // The shipped one comes back as it was.
    window()->themeList()->setCurrentIndex(window()->themeList()->findData("Monokai.json"));
    emit window()->themeList()->activated(window()->themeList()->currentIndex());
    QCOMPARE(window()->edited().name(), QString("Monokai.json"));
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    window()->applyButton()->click();
    QVERIFY(!QFile::exists(text_themes::ownFile("Monokai.json")));
    QCOMPARE(theme_files::isDark("Monokai.json"), true);
}

void TestVsCodeThemes::theSameThemeAgainIsChosen()
{
    const QString before = styler()->modeThemes().dark;
    choosesFiles({at("Night.jsonc")});
    window()->importButton()->click();
    window()->applyButton()->click();
    styler()->setModeThemes({.light = styler()->modeThemes().light, .dark = before});
    answer("Overwrite", [this] { window()->importButton()->click(); });
    QVERIFY(window()->applyButton()->isEnabled());
    window()->applyButton()->click();
    QCOMPARE(styler()->modeThemes().dark, QString("Night.json"));
    QCOMPARE(m_settings->value("editor/dark-mode-colors").toString(), QString("Night.json"));
}

void TestVsCodeThemes::anImportedThemeThatIsDeletedChoosesNothing()
{
    const ModeThemes before = styler()->modeThemes();
    choosesFiles({at("Text.json")});
    window()->importButton()->click();
    answer("Delete Theme", [this] { window()->deleteButton()->click(); });
    QVERIFY(!window()->hasChanges() && !window()->hasImported());
    window()->okButton()->click();
    QCOMPARE(styler()->modeThemes(), before);
}

void TestVsCodeThemes::importedThemesAreNotLostWithNewAndDelete()
{
    const QString night = text_themes::ownFile("Night.json");
    const QString other = text_themes::ownFile("Text.json");
    choosesFiles({at("Night.jsonc"), at("Text.json")});
    window()->importButton()->click();
    // Cancel leaves everything as it is.
    answer("Cancel", [this] { window()->deleteButton()->click(); });
    QVERIFY(window()->edited().hasOtherImported() && !QFile::exists(night) && !QFile::exists(other));
    answer("Cancel", [this] { window()->newButton()->click(); });
    QVERIFY(window()->edited().hasOtherImported() && !QFile::exists(night) && !QFile::exists(other));
    // Discard takes all of them back, and there is nothing left to delete.
    answer("Discard", [this] { window()->deleteButton()->click(); });
    QVERIFY(!window()->hasImported() && !window()->hasChanges() && !QFile::exists(night) && !QFile::exists(other));
}

void TestVsCodeThemes::uiColorsOfPreferencesAreNotOfTheThemeEditor()
{
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_appearance->setTheme(chrono_text::Theme::Dark);
    m_appearance->save();
    m_preferences->open();
    importHere("Interface.json");
    QVERIFY(m_appearance->isCustomNew());
    // They have to be saved first, as other imported settings.
    answer("Cancel", [this] { m_preferences->openThemeEditor(); });
    QVERIFY(window() == nullptr && m_appearance->isCustomNew());
    CSettingsWindow *preferences = m_preferences->window();
    answer("Discard", [preferences] { preferences->cancelButton()->click(); });
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::Dark);
}

void TestVsCodeThemes::uiColorsThatCannotBeKept()
{
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_appearance->setTheme(chrono_text::Theme::Dark);
    m_appearance->save();
    m_preferences->open();
    CSettingsWindow *preferences = m_preferences->window();
    importHere("Interface.json");
    m_appearance->setScale(110);
    // A file stands where the folder should come.
    const QString folder = QFileInfo(Appearance::customFile()).absolutePath();
    QVERIFY(!QFileInfo::exists(folder));
    write(folder, "");
    answer("OK", [preferences] { preferences->applyButton()->click(); });
    QCOMPARE(m_settings->value("appearance/theme").toString(), QString("dark"));
    QCOMPARE(Appearance::kept(*m_settings).scale, 110);
    QVERIFY(preferences->hasChanges());
    answer("Discard", [preferences] { preferences->cancelButton()->click(); });
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::Dark);
    QVERIFY(QFile::remove(folder));
    m_appearance->setScale(100);
    m_appearance->save();
}

void TestVsCodeThemes::importHere(const QString &name, ColorChoices choices)
{
    QTimer::singleShot(0, this, [path = at(name), choices] {
        auto *dialog = qobject_cast<QFileDialog *>(CWindowBlocker::current());
        QVERIFY(dialog != nullptr);
        QVERIFY(dialog->nameFilters().first().contains("(*.json *.jsonc)"));
        dialog->selectFile(path);
        dialog->findChild<QCheckBox *>("editorColors")->setChecked(choices.editorColors);
        dialog->findChild<QCheckBox *>("uiColors")->setChecked(choices.uiColors);
        static_cast<QDialog *>(dialog)->accept();
    });
    m_preferences->window()->importButton()->click();
}

void TestVsCodeThemes::importInPreferences()
{
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_preferences->open();
    CSettingsWindow *preferences = m_preferences->window();
    auto *general = preferences->findChild<CGeneralSection *>();
    const auto button = [&general](CGeneralProgram::Theme theme) { return general->themeButtons()->button(static_cast<int>(theme)); };
    QAbstractButton *custom = button(CGeneralProgram::Theme::Custom);
    QVERIFY(custom != nullptr && !custom->isEnabled());
    const ModeThemes modes = styler()->modeThemes();
    const QColor before = windowColor();
    importHere("Night.jsonc");
    QVERIFY(custom->isEnabled() && custom->isChecked());
    QCOMPARE(windowColor(), QColor("#0A1A2A"));
    QCOMPARE(styler()->modeThemes().dark, QString("Night.json"));
    QCOMPARE(styler()->theme().normalBackground(), QColor("#102030"));
    QVERIFY(preferences->hasChanges() && !QFile::exists(Appearance::customFile()));
    answer("Discard", [preferences] { preferences->cancelButton()->click(); });
    QCOMPARE(windowColor(), before);
    QCOMPARE(styler()->modeThemes(), modes);
    QVERIFY(!m_appearance->hasCustom());
    QTRY_VERIFY(m_preferences->window() == nullptr);

    // Only the UI colors, and kept; then others in their place, and the former ones back.
    m_preferences->open();
    preferences = m_preferences->window();
    general = preferences->findChild<CGeneralSection *>();
    QVERIFY(!button(CGeneralProgram::Theme::Custom)->isEnabled());
    importHere("Night.jsonc", {.editorColors = false, .uiColors = true});
    QCOMPARE(styler()->modeThemes(), modes);
    preferences->applyButton()->click();
    QVERIFY(!preferences->hasChanges() && QFile::exists(Appearance::customFile()));
    importHere("Interface.json");
    QCOMPARE(windowColor(), QColor("#F0E8D8"));
    QVERIFY(preferences->hasChanges());
    answer("Discard", [preferences] { preferences->cancelButton()->click(); });
    QCOMPARE(windowColor(), QColor("#0A1A2A"));
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::Custom);
}

void TestVsCodeThemes::importInTheMenuFile()
{
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_preferences->importAndExport().setFileChooser([this](QWidget *, const QString &, ImportChoices &) { return QStringList{at("Night.jsonc")}; });
    QTimer::singleShot(0, this, [] {
        auto *importing = qobject_cast<ImportWindow *>(CWindowBlocker::current());
        QVERIFY(importing != nullptr);
        ColorTicks *ticks = importing->colorTicks();
        QVERIFY(ticks->editorColors()->isEnabled() && ticks->editorColors()->isChecked() && ticks->uiColors()->isEnabled() && ticks->uiColors()->isChecked());
        ticks->editorColors()->setChecked(false);
        ticks->uiColors()->setChecked(false);
        QVERIFY(!importing->importButton()->isEnabled());
        ticks->editorColors()->setChecked(true);
        ticks->uiColors()->setChecked(true);
        importing->importButton()->click();
    });
    m_window->actionFor(Command::Import)->trigger();
    // The Preferences window has it as a change.
    CSettingsWindow *preferences = m_preferences->window();
    QVERIFY(preferences != nullptr && preferences->hasChanges());
    QCOMPARE(windowColor(), QColor("#0A1A2A"));
    preferences->okButton()->click();
    QCOMPARE(m_settings->value("appearance/theme").toString(), QString("custom"));
    QVERIFY(QFile::exists(text_themes::ownFile("Night.json")));
}

void TestVsCodeThemes::theTickBoxesFollowTheFiles()
{
    QFileDialog dialog(nullptr, QString(), m_files.path());
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setFileMode(QFileDialog::ExistingFiles);
    ColorChoices choices{false, false};
    addColorChoices(dialog, choices);
    QVERIFY(choices.editorColors && choices.uiColors);
    auto *editorColors = dialog.findChild<QCheckBox *>("editorColors");
    auto *uiColors = dialog.findChild<QCheckBox *>("uiColors");
    QCOMPARE(editorColors->text(), QString("Editor colors"));
    QCOMPARE(uiColors->text(), QString("UI colors"));
    QVERIFY(editorColors->isChecked() && !editorColors->isEnabled() && uiColors->isChecked() && !uiColors->isEnabled());
    const auto shows = [&](const char *file, bool hasEditor, bool hasUi) {
        dialog.selectFile(at(file));
        emit dialog.currentChanged(at(file));
        return QTest::qWaitFor([&] { return editorColors->isEnabled() == hasEditor && uiColors->isEnabled() == hasUi; }, 2000);
    };
    QVERIFY(shows("Text.json", true, false));
    QVERIFY(shows("Interface.json", false, true));
    QVERIFY(shows("Night.jsonc", true, true));
    uiColors->click();
    QVERIFY(choices.editorColors && !choices.uiColors);
}

void TestVsCodeThemes::exportInTheMenuFile()
{
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    QTimer::singleShot(0, this, [this] {
        auto *exporting = qobject_cast<ExportWindow *>(CWindowBlocker::current());
        QVERIFY(exporting != nullptr && exporting->kindList(0) == nullptr);
        exporting->ticks()[0]->box()->setChecked(false);
        exporting->ticks()[1]->box()->setChecked(false);
        QComboBox *kinds = exporting->kindList(2);
        QCOMPARE(kinds->count(), 3);
        QCOMPARE(kinds->itemText(2), QString("VS Code theme (*.json)"));
        kinds->setCurrentIndex(1);
        QCOMPARE(exporting->fileNames(), QStringList({"Chrono Light.xml", "Chrono Dark.xml"}));
        kinds->setCurrentIndex(2);
        QCOMPARE(exporting->fileNames(), QStringList({"Chrono Light.json", "Chrono Dark.json"}));
        exporting->folderField()->setText(m_files.path());
        exporting->exportButton()->click();
    });
    m_window->actionFor(Command::Export)->trigger();
    const QJsonObject light = QJsonDocument::fromJson(read(at("Chrono Light.json"))).object();
    QCOMPARE(light.keys(), QStringList({"colors", "tokenColors", "type"}));
    QCOMPARE(light["type"].toString(), QString("light"));
    QVERIFY(vsCodeThemeIn(at("Chrono Dark.json"))->isDark());
    // In the Theme Editor too.
    m_preferences->openThemeEditor();
    window()->setFileDialogs({{}, [this](QWidget *, const QString &) { return ThemeExport(at("One.json"), ThemeExport::Kind::VsCode); }});
    window()->exportButton()->click();
    QVERIFY(vsCodeThemeIn(at("One.json")).has_value());
}

QTEST_MAIN(TestVsCodeThemes)
#include "test_vs_code_themes.moc"
