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


#include "documents/text_styler.h"

#include "chrono/look/window_colours.h"
#include "chrono_library.h"

#include "view/folding.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/escape_sequence_lexer.h"
#include "documents/languages.h"
#include "documents/lexer_setup.h"
#include "documents/line_spacing.h"
#include "editor_themes/own_parts.h"
#include "editor_themes/part_colors.h"
#include "printing/print_settings.h"
#include "search_results/found_text.h"
#include "search_results/result_look.h"
#include "settings/installed_fonts.h"
#include "user_languages/language_key.h"
#include "user_languages/user_language.h"
#include "user_languages/user_language_lexer.h"
#include "user_languages/user_languages.h"
#include <ILexer.h>
#include <Lexilla.h>
#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QRegularExpression>

#include <algorithm>
#include <map>
#include <array>

// --- Version ------------------------------------------------------------
// text_styler.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages have a lexer of our own and a look in every theme
// v2.0.189: Activate theme after import in File > Import...; library 7.1.105
// v2.0.188: Preview in File > Import...; library 7.1.104
// v1.3.186: Every part of the text area can differ per language
// v1.3.179: The line numbers keep the font and size of normal text when those come from Preferences
// v1.3.177: A theme that looks the same as the one before shows its own fields in Preferences
// v1.2.160: Files with clear names and places
// v1.2.155: The themes for the dark or for the light mode; a line without escape sequences is normal text
// v1.0.149: MS-DOS Style keeps 10 points while it has no size of its own, also with a font of its own
// v1.0.148: Line spacing in place of line height; installedFont; ownTheme
// v1.0.147: A theme's font size is used within 4 to 72 points, those of the Size field
// v1.0.142: A margin without a background of its own has that of the margin in the program's own theme
// v0.2.121: One level of text area scaling for every tab
// v0.2.116: A font that is missing becomes the one given, at last Cascadia Mono
// v0.2.115: The font, size and line height of Settings
// v0.2.114: The height of the lines; fonts that were installed while the program runs; the plain Cascadia in place of one with more signs
// v0.2.101: A color that is switched off shows what is behind it, or the standard color
// v0.2.99: The line below folded lines and text typed with an input method have the colors of the theme
// v0.2.98: What a theme gives no color has that of normal text
// v0.2.92: A large file has no colors and no folding
// v0.2.83: Documents with two text areas
// v0.2.80: Whether a language can fold
// v0.2.72: The list of search results
// v0.1.66: Import and Export
// v0.1.65: The font of MS-DOS Style
// v0.1.64: HTML, PHP, ASP and JSP have the styles of one another and of the JavaScript inside them; the DOS style has its color
// v0.1.63: The user's own keywords and extensions
// v0.1.62: A theme that gets another name
// v0.1.61: Tells that there are other themes; a theme file from elsewhere can do no harm
// v0.1.60: The theme that is being edited shows in every tab
// v0.1.59: Tells that another theme is in use
// v0.1.58: Changes of a theme show at once, without reading the texts again; one value for all styles
// v0.1.56: A backslash in SQL
// v0.1.45: Tells that the theme changed
// v0.0.40: How the text area looks apart from its theme (TextLook)
// v0.0.32: The themes for light and dark mode can be chosen; a theme leaves nothing behind in the next
// v0.0.22: The theme's extra extensions are used in recognition
// v0.0.21: The named global colours, and the light or dark theme
// v0.0.20: Initial release

namespace chrono_text {

namespace {

constexpr int defaultStyle = STYLE_DEFAULT;
// The global styles that are Scintilla styles (03 section 3.4): line numbers, brace highlight, bad brace, indent guide.
constexpr std::array<int, 4> numberedGlobals{STYLE_LINENUMBER, STYLE_BRACELIGHT, STYLE_BRACEBAD, STYLE_INDENTGUIDE};
constexpr int boldBit = 1;
constexpr int italicBit = 2;
constexpr int underlineBit = 4;

// Scintilla wants blue-green-red.
Scintilla::sptr_t scintillaColour(const QColor &colour)
{
    return colour.red() | (colour.green() << 8) | (colour.blue() << 16);
}

void applyStyle(ScintillaEditBase *area, int id, const ThemeStyle &style)
{
    // A number that is no style would make the text area ask for that many styles.
    if (id < 0 || id > STYLE_MAX)
        return;
    const auto number = static_cast<Scintilla::uptr_t>(id);
    if (style.foreground)
        area->send(SCI_STYLESETFORE, number, scintillaColour(*style.foreground));
    if (style.background)
        area->send(SCI_STYLESETBACK, number, scintillaColour(*style.background));
    if (!style.fontName.isEmpty()) {
        const QByteArray font = availableFont(style.fontName).toUtf8();
        area->send(SCI_STYLESETFONT, number, reinterpret_cast<Scintilla::sptr_t>(font.constData()));
    }
    if (style.fontStyle) {
        area->send(SCI_STYLESETBOLD, number, (*style.fontStyle & boldBit) != 0);
        area->send(SCI_STYLESETITALIC, number, (*style.fontStyle & italicBit) != 0);
        area->send(SCI_STYLESETUNDERLINE, number, (*style.fontStyle & underlineBit) != 0);
    }
    if (style.fontSize && *style.fontSize > 0)
        area->send(SCI_STYLESETSIZE, number, std::clamp(*style.fontSize, PrintSettings::leastSize, PrintSettings::mostSize));
}

// What a margin without a background of its own shows behind the text area's background (part_colors::marginBackground).
QColor marginBehind(ScintillaEditBase *area, const QString &margin, part_colors::Kind kind = part_colors::Background)
{
    const auto behind = static_cast<QRgb>(area->send(SCI_STYLEGETBACK, STYLE_DEFAULT));
    const auto letters = static_cast<QRgb>(area->send(SCI_STYLEGETFORE, STYLE_DEFAULT));
    return part_colors::marginBackground(margin, QColor(qBlue(behind), qGreen(behind), qRed(behind)), QColor(qBlue(letters), qGreen(letters), qRed(letters)), kind);
}

// A colour Scintilla draws fully opaque (03 section 5).
Scintilla::sptr_t opaque(const QColor &colour)
{
    return scintillaColour(colour) | (Scintilla::sptr_t(0xFF) << 24);
}

// The named global colours of 03 section 5 whose features exist: the current line, the selections, the carets, the
// fold margin and the white space symbols.
void applyNamedColours(ScintillaEditBase *area, const TextTheme &theme)
{
    using part_colors::Background;
    using part_colors::Text;
    // What must be seen has the standard colour of the program when the user switched its own off.
    const auto orStandard = [&theme](const ThemeStyle &style, part_colors::Kind kind) {
        return part_colors::isOff(style, kind) ? std::optional(part_colors::standard(theme, style.name, kind)) : kind == Text ? style.foreground : style.background;
    };
    const auto setElement = [area](int element, const std::optional<QColor> &colour) {
        if (colour)
            area->send(SCI_SETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(element), opaque(*colour));
    };
    // The caret and the selection can always be seen: a colour the theme does not name is Scintilla's own again, never
    // that of the theme before.
    for (const int element : {SC_ELEMENT_CARET_LINE_BACK, SC_ELEMENT_SELECTION_BACK, SC_ELEMENT_SELECTION_INACTIVE_BACK,
                              SC_ELEMENT_SELECTION_SECONDARY_BACK, SC_ELEMENT_SELECTION_ADDITIONAL_BACK, SC_ELEMENT_CARET, SC_ELEMENT_CARET_ADDITIONAL, SC_ELEMENT_FOLD_LINE, SC_ELEMENT_WHITE_SPACE})
        area->send(SCI_RESETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(element));
    if (const ThemeStyle *line = theme.global(QStringLiteral("Current line background colour"))) {
        setElement(SC_ELEMENT_CARET_LINE_BACK, line->background);
    }
    if (const ThemeStyle *selected = theme.global(QStringLiteral("Selected text colour"))) {
        // The selected text keeps its own colour; the selection keeps its colour without the focus too, and when text was
        // selected in another window later ("secondary").
        for (const int element : {SC_ELEMENT_SELECTION_BACK, SC_ELEMENT_SELECTION_INACTIVE_BACK, SC_ELEMENT_SELECTION_SECONDARY_BACK})
            setElement(element, orStandard(*selected, Background));
    }
    if (const ThemeStyle *extra = theme.global(QStringLiteral("Multi-selected text color")))
        setElement(SC_ELEMENT_SELECTION_ADDITIONAL_BACK, orStandard(*extra, Background));
    if (const ThemeStyle *caret = theme.global(QStringLiteral("Caret colour")))
        setElement(SC_ELEMENT_CARET, orStandard(*caret, Text));
    if (const ThemeStyle *carets = theme.global(QStringLiteral("Multi-edit carets color")))
        setElement(SC_ELEMENT_CARET_ADDITIONAL, orStandard(*carets, Text));
    // The margin is drawn in two colours, and both are backgrounds. Without one of its own it has that of the margin
    // in the program's own theme (part_colors::marginBackground).
    const QString foldName = QStringLiteral("Fold margin");
    const ThemeStyle *fold = theme.global(foldName);
    area->send(SCI_SETFOLDMARGINCOLOUR, 1, scintillaColour(fold != nullptr && fold->background ? *fold->background : marginBehind(area, foldName)));
    area->send(SCI_SETFOLDMARGINHICOLOUR, 1, scintillaColour(fold != nullptr && fold->foreground ? *fold->foreground : marginBehind(area, foldName, Text)));
    // Without a colour of their own the symbols have that of the letters.
    if (const QString spaces = QStringLiteral("White space symbol"); !part_colors::isOff(theme, spaces, Text))
        setElement(SC_ELEMENT_WHITE_SPACE, theme.textOf(spaces));
    setElement(SC_ELEMENT_FOLD_LINE, own_parts::ownText(theme, own_parts::foldedLine));
    for (int indicator = INDICATOR_IME; indicator <= INDICATOR_IME_MAX; ++indicator)
        area->send(SCI_INDICSETFORE, static_cast<Scintilla::uptr_t>(indicator), scintillaColour(own_parts::text(theme, own_parts::inputMethod)));
}

// The words of a keyword list: those of langs.xml, then the theme's extra words for it (03 section 4.1), then the user's own.
QByteArray wordsOf(const TextTheme &theme, const QString &language, const QString &list)
{
    QString words = languages::keywords(language, list);
    // The lexers of these compare in small letters, and the lists have capitals.
    if (language == QLatin1String("forth") || language == QLatin1String("vhdl"))
        words = words.toLower();
    if (const LexerTheme *lexer = theme.lexer(language)) {
        for (const ThemeStyle &style : lexer->styles) {
            if (style.keywordClass == list && !style.extraWords.isEmpty())
                words += QLatin1Char(' ') + style.extraWords;
        }
    }
    words += QLatin1Char(' ') + own_words::wordsForLexer(language, list);
    return words.trimmed().toUtf8();
}

void setLexer(ScintillaEditBase *area, const TextTheme &theme, const QString &language)
{
    if (user_language_key::isOne(language)) {
        area->send(SCI_SETILEXER, 0, reinterpret_cast<Scintilla::sptr_t>(user_language_lexer::make(UserLanguages::instance().rules(language))));
        area->send(SCI_STARTSTYLING, 0);  // from the start again: the rules can be others for the same text
        folding::setCanFold(area, true);
        return;
    }
    const LexerSetup setup = lexerSetup(language);
    Scintilla::ILexer5 *lexer = setup.lexer.isEmpty() ? nullptr : CreateLexer(setup.lexer.toUtf8().constData());
    if (setup.lexer == QLatin1String("escseq"))
        lexer = escape_sequence_lexer::around(lexer);
    area->send(SCI_SETILEXER, 0, reinterpret_cast<Scintilla::sptr_t>(lexer));
    folding::setCanFold(area, lexer != nullptr && std::any_of(setup.properties.begin(), setup.properties.end(), [](const auto &property) { return property.first == QStringLiteral("fold"); }));
    if (lexer == nullptr)
        return;
    for (const auto &[name, value] : setup.properties)
        area->send(SCI_SETPROPERTY, reinterpret_cast<Scintilla::uptr_t>(name.toUtf8().constData()),
                   reinterpret_cast<Scintilla::sptr_t>(value.toUtf8().constData()));
    std::map<int, QByteArray> lists;  // two languages can share one
    for (const KeywordSource &source : setup.keywords)
        lists[source.wordList] += wordsOf(theme, source.language, source.list) + ' ';
    for (const auto &[number, words] : lists)
        area->send(SCI_SETKEYWORDS, static_cast<Scintilla::uptr_t>(number), reinterpret_cast<Scintilla::sptr_t>(words.constData()));
    // Sub-styles (03 section 4.3): allocated in order, the theme's style 128 being the first.
    area->send(SCI_FREESUBSTYLES);
    QByteArray bases(256, '\0');
    bases.resize(static_cast<qsizetype>(area->send(SCI_GETSUBSTYLEBASES, 0, reinterpret_cast<Scintilla::sptr_t>(bases.data()))));
    for (const SubstyleSource &source : setup.substyles) {
        if (!bases.contains(static_cast<char>(source.baseStyle)))
            continue;
        const auto count = static_cast<Scintilla::sptr_t>(source.lists.size());
        const auto first = area->send(SCI_ALLOCATESUBSTYLES, static_cast<Scintilla::uptr_t>(source.baseStyle), count);
        for (Scintilla::sptr_t index = 0; first >= 0 && index < count; ++index) {
            const QByteArray words = wordsOf(theme, source.language, source.lists[static_cast<std::size_t>(index)]);
            area->send(SCI_SETIDENTIFIERS, static_cast<Scintilla::uptr_t>(first + index), reinterpret_cast<Scintilla::sptr_t>(words.constData()));
        }
    }
}

// Whether the lexers get the same words from both themes. Those of the user don't get any from a theme.
bool hasSameWords(const TextTheme &one, const TextTheme &other)
{
    const auto same = [](const ThemeStyle &a, const ThemeStyle &b) { return a.keywordClass == b.keywordClass && a.extraWords == b.extraWords; };
    const auto ofProgram = [](const TextTheme &theme) {
        std::vector<const LexerTheme *> lexers;
        for (const LexerTheme &lexer : theme.lexers) {
            if (!user_language_key::isOne(lexer.name))
                lexers.push_back(&lexer);
        }
        return lexers;
    };
    const std::vector<const LexerTheme *> ones = ofProgram(one);
    const std::vector<const LexerTheme *> others = ofProgram(other);
    return std::equal(ones.begin(), ones.end(), others.begin(), others.end(), [&same](const LexerTheme *a, const LexerTheme *b) {
        return a->name == b->name && std::equal(a->styles.begin(), a->styles.end(), b->styles.begin(), b->styles.end(), same);
    });
}

bool looksSame(const TextTheme &one, const TextTheme &other, const QString &language)
{
    const QStringList styled = styledWith(language);
    return std::all_of(styled.begin(), styled.end(), [&](const QString &each) {
        const LexerTheme *a = one.lexer(each);
        const LexerTheme *b = other.lexer(each);
        return a == nullptr || b == nullptr ? a == b : a->styles == b->styles;
    });
}

// What the tabs show of a theme as it is written.
TextTheme shownAs(const TextTheme &written, const AllStyles &allStyles, const TextFont &font)
{
    return text_font::applied(all_styles::applied(text_font::completed(written, font), allStyles), font);
}

std::map<QString, TextTheme> shownInLanguages(const TextTheme &written, const AllStyles &allStyles, const TextFont &font)
{
    std::map<QString, TextTheme> themes;
    for (const LexerTheme &language : written.lexers) {
        if (!language.globals.empty())
            themes[language.name] = shownAs(written.of(language.name), allStyles, font);
    }
    return themes;
}

} // namespace

QString installedFont(const QString &name)
{
    InstalledFonts &fonts = InstalledFonts::instance();
    if (name.isEmpty())
        return {};
    if (fonts.isInstalled(name))
        return name;
    static const QRegularExpression withMoreSigns(QStringLiteral("^(Cascadia (?:Code|Mono)) (?:PL|NF)$"), QRegularExpression::CaseInsensitiveOption);
    if (const QString plain = withMoreSigns.match(name).captured(1); !plain.isEmpty() && fonts.isInstalled(plain))
        return plain;
    return {};
}

QString availableFont(const QString &name, const QString &instead)
{
    if (const QString installed = installedFont(name); !installed.isEmpty())
        return installed;
    // Cascadia Mono comes with the program.
    return InstalledFonts::instance().isInstalled(instead) ? instead : QStringLiteral("Cascadia Mono");
}

void applyThemeStyles(ScintillaEditBase *area, const TextTheme &theme, const QString &language)
{
    // 1 and 2: the Default Style, then every style reset to it.
    area->send(SCI_STYLERESETDEFAULT);
    if (const ThemeStyle *base = theme.global(QStringLiteral("Default Style"))) {
        ThemeStyle complete = *base;
        if (complete.fontName.isEmpty())
            complete.fontName = QStringLiteral("Noto Sans Mono");
        complete.fontStyle = complete.fontStyle.value_or(0);
        applyStyle(area, defaultStyle, complete);
    }
    area->send(SCI_STYLECLEARALL);
    // 3: the language's styles, in file order.
    const LexerSetup setup = lexerSetup(language);
    if (!setup.lexer.isEmpty()) {
        for (const QString &each : styledWith(language)) {
            if (const LexerTheme *lexer = theme.lexer(each)) {
                for (const ThemeStyle &style : lexer->styles)
                    applyStyle(area, style.id, style);
            }
        }
        for (const int style : setup.filledStyles)
            area->send(SCI_STYLESETEOLFILLED, static_cast<Scintilla::uptr_t>(style), 1);
    }
    // Those of the user have the same numbers everywhere. The white space between the words looks as the words without a look of their own.
    const bool isOfUser = user_language_key::isOne(language);
    if (const LexerTheme *own = isOfUser ? theme.lexer(language) : nullptr) {
        for (const ThemeStyle &style : own->styles) {
            applyStyle(area, style.id, style);
            if (style.id == user_style::normal)
                applyStyle(area, user_style::whiteSpace, style);
        }
    }
    // The list of search results gets its styles from the program.
    const bool isResults = language == result_look::language;
    if (const LexerTheme *results = isResults ? theme.lexer(language) : nullptr) {
        for (const ThemeStyle &style : results->styles) {
            if (style.id != result_style::currentLine)
                applyStyle(area, style.id, style);
        }
        for (const int header : {result_style::search, result_style::file})
            area->send(SCI_STYLESETEOLFILLED, static_cast<Scintilla::uptr_t>(header), 1);
    }
    // Text without a lexer, the DOS style, has one style of its own in the theme.
    if (const LexerTheme *plain = setup.lexer.isEmpty() && !isResults && !isOfUser ? theme.lexer(language) : nullptr; plain != nullptr && !plain->styles.empty()) {
        const ThemeStyle &style = plain->styles.front();
        applyStyle(area, defaultStyle, style);
        applyStyle(area, 0, style);
    }
    // 4: the global styles that are Scintilla styles. Scintilla gives the line numbers the background of the desktop: without one of their own they
    // have that of every margin without one.
    area->send(SCI_STYLESETBACK, STYLE_LINENUMBER, scintillaColour(marginBehind(area, QStringLiteral("Line number margin"))));
    for (const ThemeStyle &style : theme.globals) {
        if (std::find(numberedGlobals.begin(), numberedGlobals.end(), style.id) != numberedGlobals.end())
            applyStyle(area, style.id, style);
    }
    // 5: the named global colours.
    applyNamedColours(area, theme);
    // 6: the height of the lines, which follows the fonts above.
    line_spacing::set(area, theme.lineSpacing());
}

void applyTextTheme(ScintillaEditBase *area, const TextTheme &theme, const QString &language)
{
    // The lexer colours the text as it is drawn, a screen at a time, so a very large file opens without a wait.
    setLexer(area, theme, language);
    applyThemeStyles(area, theme, language);
}

TextMode textModeOf(const QWidget *window)
{
    return textModeOf(coloursOf(window));
}

TextMode textModeOf(const ColourTable &colors)
{
    if (colors.isHighContrast())
        return colors.isDark() ? TextMode::HighContrastDark : TextMode::HighContrastLight;
    return colors.isDark() ? TextMode::Dark : TextMode::Light;
}

const QString &defaultThemeOf(TextMode mode)
{
    static const ModeThemes defaults;
    return defaults.of(mode);
}

const QString &ModeThemes::of(TextMode mode) const
{
    switch (mode) {
    case TextMode::Light:
        break;
    case TextMode::Dark:
        return dark;
    case TextMode::HighContrastLight:
        return highContrastLight;
    case TextMode::HighContrastDark:
        return highContrastDark;
    }
    return light;
}

TextStyler::TextStyler(DocumentTabs *tabs, TextMode mode, ModeThemes themes, TextLook look, AllStyles allStyles, TextFont textFont)
    : QObject(tabs)
    , m_tabs(tabs)
    , m_mode(mode)
    , m_themes(std::move(themes))
    , m_allStyles(allStyles)
    , m_textFont(std::move(textFont))
    , m_written(text_themes::load(themeInUse(), defaultThemeOf(mode)))
    , m_theme(shownAs(m_written, m_allStyles, m_textFont))
    , m_ofLanguages(shownInLanguages(m_written, m_allStyles, m_textFont))
    , m_look(std::move(look))
    , m_scaling(new TextScaling(tabs))
{
    m_tabs->setBorder(m_look.margins.border);
    useOwnExtensions();
    useDarkLanguages();
    connect(m_tabs, &DocumentTabs::documentAdded, this, [this](Document *document) {
        if (document->textAreas().size() == 1)
            style(document);
        else
            styleOther(document->textArea(), document);
    });
    connect(m_tabs, &DocumentTabs::documentChanged, this, [this](Document *document) {
        const auto applied = m_applied.find(document);
        if (applied != m_applied.end() && applied->second == document->shownLanguage())
            return;
        const TextTheme *before = applied == m_applied.end() ? &m_theme : &theme(applied->second);
        style(document);
        if (before != &theme(document->shownLanguage()))
            emit themeChanged();
    });
    // Closed tabs are forgotten.
    connect(m_tabs, &DocumentTabs::arrangementChanged, this, [this] {
        const std::vector<Document *> open = m_tabs->documents();
        std::erase_if(m_applied, [&open](const auto &entry) { return std::find(open.begin(), open.end(), entry.first) == open.end(); });
    });
    connect(&InstalledFonts::instance(), &InstalledFonts::changed, this, &TextStyler::showFontsAgain);
    connect(&UserLanguages::instance(), &UserLanguages::changed, this, [this](const QString &key) {
        for (Document *document : m_tabs->documents()) {
            if (document->shownLanguage() == key)
                style(document);
        }
    });
    for (Document *document : m_tabs->documents())
        style(document);
}

void TextStyler::showFontsAgain()
{
    for (const Document *document : m_tabs->documents())
        showThemeAgain(document);
    emit themeChanged();
    emit lookChanged();
}

const TextTheme &TextStyler::theme() const
{
    return m_theme;
}

const TextTheme &TextStyler::theme(const QString &language) const
{
    const auto own = m_ofLanguages.find(language);
    return own == m_ofLanguages.end() ? m_theme : own->second;
}

TextTheme TextStyler::ownTheme() const
{
    return all_styles::applied(withLaidOver(m_written), m_allStyles);
}

TextTheme TextStyler::withLaidOver(const TextTheme &theme) const
{
    TextTheme result = theme;
    for (const auto &[key, values] : m_laidOver) {
        // What the layers above it give, then its own.
        LexerTheme look = *theme.lexer(user_language_key::anyOne);
        look.name = key;
        for (ThemeStyle &style : look.styles) {
            const auto found = values.parts.find(style.id);
            if (found == values.parts.end())
                continue;
            const PartValues &part = found->second;
            if (part.text)
                style.writtenForeground = part.text;
            if (part.background)
                style.writtenBackground = part.background;
            style.countedColours = (style.writtenForeground ? 1 : 0) | (style.writtenBackground ? 2 : 0);
            style.countColours();
            style.fontName = part.font.value_or(style.fontName);
            style.fontSize = part.size ? part.size : style.fontSize;
            style.fontStyle = part.style ? part.style : style.fontStyle;
        }
        const auto known = std::find_if(result.lexers.begin(), result.lexers.end(), [&key](const LexerTheme &each) { return each.name == key; });
        if (known == result.lexers.end()) {
            result.lexers.push_back(std::move(look));
        } else {
            look.globals = known->globals;
            look.hasSelectionText = known->hasSelectionText;
            *known = std::move(look);
        }
    }
    return result;
}

void TextStyler::showLanguage(const QString &key, const std::optional<LanguageValues> &values)
{
    if (values)
        m_laidOver[key] = *values;
    else
        m_laidOver.erase(key);
    use(TextTheme(m_written));
}

void TextStyler::showMode(TextMode mode)
{
    if (mode == m_mode)
        return;
    const QString before = themeInUse();
    m_mode = mode;
    useDarkLanguages();
    setTheme(shownTheme());
    if (themeInUse() != before)
        emit themeInUseChanged();
    emit modeChanged();
}

const ModeThemes &TextStyler::modeThemes() const
{
    return m_themes;
}

void TextStyler::setModeThemes(const ModeThemes &themes)
{
    const QString before = themeInUse();
    const bool isOther = themes != m_themes;
    m_themes = themes;
    if (isOther)
        emit themesChanged();
    if (themeInUse() == before)
        return;
    setTheme(shownTheme());
    emit themeInUseChanged();
}

const TextLook &TextStyler::look() const
{
    return m_look;
}

void TextStyler::setLook(const TextLook &look)
{
    if (look == m_look)
        return;
    m_look = look;
    m_tabs->setBorder(m_look.margins.border);
    for (const Document *document : m_tabs->documents()) {
        for (ScintillaEditBase *textArea : document->textAreas())
            applyTextLook(textArea, theme(document->shownLanguage()), m_look);
    }
    emit lookChanged();
}

const QString &TextStyler::themeInUse() const
{
    return m_themes.of(m_mode);
}

// Which language of the user a file has can depend on the mode.
void TextStyler::useDarkLanguages() const
{
    UserLanguages::instance().setDark(m_mode == TextMode::Dark || m_mode == TextMode::HighContrastDark);
}

// The theme's extra extensions become the first step of recognising a file's language.
void TextStyler::useOwnExtensions() const
{
    std::vector<languages::Extensions> own;
    for (const LexerTheme &lexer : m_theme.lexers) {
        if (!lexer.extensions.isEmpty())
            own.push_back({lexer.name, lexer.extensions, {}});
    }
    languages::setOwnExtensions(std::move(own));
}

void TextStyler::setTheme(const QString &themeName)
{
    if (m_preview) {
        use(*m_preview);
        return;
    }
    // A theme file that is gone or broken: the default theme of the mode.
    const auto changed = m_changed.find(themeName);
    use(changed != m_changed.end() ? changed->second : text_themes::load(themeName, defaultThemeOf(m_mode)));
}

void TextStyler::use(const TextTheme &theme)
{
    const TextTheme before = std::move(m_theme);
    const std::map<QString, TextTheme> beforeInLanguages = std::move(m_ofLanguages);
    const bool isWrittenOtherwise = theme != m_written;
    m_written = theme;
    const TextTheme complete = withLaidOver(m_written);
    m_theme = shownAs(complete, m_allStyles, m_textFont);
    m_ofLanguages = shownInLanguages(complete, m_allStyles, m_textFont);
    if (m_theme == before && m_ofLanguages == beforeInLanguages) {
        // It looks the same, but what the theme sets itself can differ, such as a font the computer lacks: Preferences shows that.
        if (isWrittenOtherwise)
            emit themeChanged();
        return;
    }
    useOwnExtensions();
    const bool isSameText = hasSameWords(before, m_theme);
    for (Document *document : m_tabs->documents()) {
        const QString language = document->shownLanguage();
        const auto own = beforeInLanguages.find(language);
        const TextTheme &shownBefore = own == beforeInLanguages.end() ? before : own->second;
        const TextTheme &shown = this->theme(language);
        if (!isSameText)
            style(document);
        else if (shownBefore.globals != shown.globals || shownBefore.hasSelectionText != shown.hasSelectionText || !looksSame(shownBefore, shown, language))
            showThemeAgain(document);
    }
    emit themeChanged();
}

void TextStyler::showThemeAgain(const Document *document) const
{
    const TextTheme &shown = theme(document->shownLanguage());
    for (ScintillaEditBase *textArea : document->textAreas()) {
        applyThemeStyles(textArea, shown, document->shownLanguage());
        applyTextLook(textArea, shown, m_look);
    }
}

void TextStyler::showChanged(const QString &themeName, const TextTheme &theme)
{
    m_changed[themeName] = theme;
    if (themeName == shownTheme())
        use(theme);
}

void TextStyler::forgetChanges(const QString &themeName)
{
    if (m_changed.erase(themeName) != 0 && themeName == shownTheme())
        setTheme(themeName);
}

QStringList TextStyler::themeNames() const
{
    QStringList names = text_themes::names();
    for (const auto &[name, theme] : m_changed) {
        if (!names.contains(name))
            names.append(name);
    }
    std::sort(names.begin() + 1, names.end(), [](const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) < 0; });  // the default theme stays first
    return names;
}

QStringList TextStyler::themeNames(TextMode mode) const
{
    const bool isDark = mode == TextMode::Dark || mode == TextMode::HighContrastDark;
    QStringList names = text_themes::names(isDark);
    names.removeAll(defaultThemeOf(mode));
    names.prepend(defaultThemeOf(mode));
    for (const auto &[name, theme] : m_changed) {
        if (theme.isDark == isDark && !names.contains(name))
            names.append(name);
    }
    if (const QString &inUse = m_themes.of(mode); !names.contains(inUse))
        names.append(inUse);
    std::sort(names.begin() + 1, names.end(), [](const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) < 0; });  // the default theme stays first
    return names;
}

const QString &TextStyler::shownTheme() const
{
    return m_edited ? *m_edited : themeInUse();
}

void TextStyler::showEdited(const std::optional<QString> &themeName)
{
    if (themeName == m_edited)
        return;
    const bool wasEditing = isEditing();
    m_edited = themeName;
    setTheme(shownTheme());
    if (isEditing() != wasEditing)
        emit editingChanged();
}

void TextStyler::showPreview(const std::optional<TextTheme> &theme)
{
    if (!theme && !m_preview)
        return;
    m_preview = theme;
    setTheme(shownTheme());
}

void TextStyler::readThemesAgain()
{
    setTheme(shownTheme());
    emit themesChanged();
}

void TextStyler::renameTheme(const QString &from, const QString &to)
{
    for (QString *each : m_themes.all()) {
        if (*each == from)
            *each = to;
    }
    if (m_edited == from)
        m_edited = to;
    if (auto changed = m_changed.extract(from); !changed.empty()) {
        changed.key() = to;
        m_changed.insert(std::move(changed));
    }
    emit themeRenamed(from, to);
    emit themesChanged();
}

QString TextStyler::currentLanguage() const
{
    const Document *current = m_tabs->current();
    return current == nullptr ? QString() : current->language();
}

const AllStyles &TextStyler::allStyles() const
{
    return m_allStyles;
}

void TextStyler::setAllStyles(const AllStyles &styles)
{
    if (styles == m_allStyles)
        return;
    m_allStyles = styles;
    use(TextTheme(m_written));
}

const TextFont &TextStyler::textFont() const
{
    return m_textFont;
}

void TextStyler::setTextFont(const TextFont &font)
{
    if (font == m_textFont)
        return;
    m_textFont = font;
    use(TextTheme(m_written));
    emit lookChanged();  // the Theme Editor greys or frees its fields
}

void TextStyler::setOwnKeywords(const own_words::Keywords &keywords)
{
    const own_words::Keywords before = own_words::keywordsInUse();
    if (keywords == before)
        return;
    own_words::useKeywords(keywords);
    const auto hasChanged = [&](const QString &language) {
        const auto was = before.find(language);
        const auto is = keywords.find(language);
        return (was == before.end()) != (is == keywords.end()) || (was != before.end() && was->second != is->second);
    };
    for (Document *document : m_tabs->documents()) {
        // A language can use the words of another one, as PHP those of HTML.
        const LexerSetup setup = lexerSetup(document->shownLanguage());
        const bool usesThem = std::any_of(setup.keywords.begin(), setup.keywords.end(), [&](const KeywordSource &source) { return hasChanged(source.language); })
                              || std::any_of(setup.substyles.begin(), setup.substyles.end(), [&](const SubstyleSource &source) { return hasChanged(source.language); });
        if (usesThem)
            style(document);
    }
}

void TextStyler::setSqlBackslashEscapes(bool escapes)
{
    if (escapes == m_sqlBackslashEscapes)
        return;
    m_sqlBackslashEscapes = escapes;
    for (const Document *document : m_tabs->documents())
        styleBackslash(document);
}

void TextStyler::styleBackslash(const Document *document) const
{
    if (document->shownLanguage() != QLatin1String("sql"))
        return;
    document->textArea()->send(SCI_SETPROPERTY, reinterpret_cast<Scintilla::uptr_t>("sql.backslash.escapes"),
                               reinterpret_cast<Scintilla::sptr_t>(m_sqlBackslashEscapes ? "1" : "0"));
    for (ScintillaEditBase *textArea : document->textAreas())
        textArea->viewport()->update();
}

void TextStyler::style(Document *document)
{
    m_applied[document] = document->shownLanguage();
    ScintillaEditBase *first = document->textAreas().front();
    const TextTheme &shown = theme(document->shownLanguage());
    applyTextTheme(first, shown, document->shownLanguage());
    styleBackslash(document);
    applyTextLook(first, shown, m_look);
    for (ScintillaEditBase *textArea : document->textAreas()) {
        if (textArea != first)
            styleOther(textArea, document);
    }
}

// The lexer belongs to the text, and came with the first text area.
void TextStyler::styleOther(ScintillaEditBase *textArea, const Document *document) const
{
    folding::setCanFold(textArea, folding::canFold(document->textAreas().front()));
    const TextTheme &shown = theme(document->shownLanguage());
    applyThemeStyles(textArea, shown, document->shownLanguage());
    applyTextLook(textArea, shown, m_look);
}

} // namespace chrono_text
