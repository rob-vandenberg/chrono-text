#include "editor_themes/theme_conversion.h"

#include "editor_themes/derived_styles.h"
#include "editor_themes/part_colors.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_parts.h"

#include <algorithm>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <tuple>
#include <vector>

// --- Version ------------------------------------------------------------
// theme_conversion.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: A part that the root theme colors itself keeps its look; a changed shipped theme keeps the standard colors of that
// v1.2.154: Initial release

namespace chrono_text {

namespace {

// A part of a language with what the file gives it, in the order of the file.
struct GivenPart {
    QString language;
    int number = 0;
    PartValues values;
};

struct Look {
    QColor text;
    QColor background;
};

// These decide the standard colors: the maker of a theme looked at them, while many of the other languages were left in one color.
const std::set<QString> &wellKnown()
{
    static const std::set<QString> languages{
        QStringLiteral("c"), QStringLiteral("cpp"), QStringLiteral("java"), QStringLiteral("cs"), QStringLiteral("python"), QStringLiteral("javascript.js"),
        QStringLiteral("typescript"), QStringLiteral("php"), QStringLiteral("html"), QStringLiteral("css"), QStringLiteral("xml"), QStringLiteral("json"),
        QStringLiteral("sql"), QStringLiteral("bash"), QStringLiteral("powershell"), QStringLiteral("ruby"), QStringLiteral("perl"), QStringLiteral("lua"),
        QStringLiteral("go"), QStringLiteral("rust"), QStringLiteral("swift"), QStringLiteral("vb"), QStringLiteral("yaml"), QStringLiteral("ini"),
        QStringLiteral("makefile"), QStringLiteral("batch"), QStringLiteral("pascal"), QStringLiteral("registry"), QStringLiteral("tex"), QStringLiteral("cmake")};
    return languages;
}

// The four languages of an HTML page use their styles together, a later one over an earlier one. These numbers belong to one of them.
const std::map<int, QString> &ownersOnPages()
{
    static const std::map<int, QString> owners{{15, QStringLiteral("asp")},  {16, QStringLiteral("asp")},  {17, QStringLiteral("html")},
                                               {18, QStringLiteral("php")}, {19, QStringLiteral("html")}, {20, QStringLiteral("html")}};
    return owners;
}

QString ownerOf(const QString &language, int number)
{
    static const std::set<QString> ofPages{QStringLiteral("html"), QStringLiteral("javascript"), QStringLiteral("php"), QStringLiteral("asp")};
    const auto owner = ownersOnPages().find(number);
    return ofPages.contains(language) && owner != ownersOnPages().end() ? owner->second : language;
}

PartValues givenBy(const ThemeStyle &style)
{
    PartValues values;
    values.text = style.foreground;
    values.background = style.background;
    if (!style.fontName.isEmpty())
        values.font = style.fontName;
    if (style.fontSize.value_or(0) > 0)
        values.size = style.fontSize;
    if (style.fontStyle.value_or(-1) >= 0)
        values.style = *style.fontStyle & (1 | 2 | 4);  // bold, italic and underline; some files have more bits
    values.lineSpacing = style.lineSpacing;
    return values;
}

template <typename Value>
void takeOver(std::optional<Value> &value, const std::optional<Value> &later)
{
    if (later)
        value = later;
}

std::vector<GivenPart> givenParts(const TextTheme &theme)
{
    std::vector<GivenPart> parts;
    std::map<std::pair<QString, int>, std::size_t> places;
    // The languages of a page in the order in which they are used.
    std::vector<const LexerTheme *> lexers;
    for (const LexerTheme &lexer : theme.lexers) {
        if (!lexer.isDerived)
            lexers.push_back(&lexer);
    }
    const auto placeOnPage = [](const LexerTheme *lexer) {
        static const QStringList order{QStringLiteral("html"), QStringLiteral("javascript"), QStringLiteral("php"), QStringLiteral("asp")};
        return order.indexOf(lexer->name);
    };
    std::stable_sort(lexers.begin(), lexers.end(), [&placeOnPage](const LexerTheme *one, const LexerTheme *other) { return placeOnPage(one) < placeOnPage(other); });
    for (const LexerTheme *lexer : lexers) {
        for (const ThemeStyle &style : lexer->styles) {
            const QString language = ownerOf(lexer->name, style.id);
            const PartValues given = givenBy(style);
            const auto [place, isNew] = places.try_emplace({language, style.id}, parts.size());
            if (isNew) {
                parts.push_back({language, style.id, given});
                continue;
            }
            // The same number once more: what it gives counts.
            PartValues &values = parts[place->second].values;
            takeOver(values.text, given.text);
            takeOver(values.background, given.background);
            takeOver(values.font, given.font);
            takeOver(values.size, given.size);
            takeOver(values.style, given.style);
        }
    }
    return parts;
}

StandardColor standardOf(const GivenPart &part)
{
    const theme_parts::Language *language = theme_parts::language(part.language);
    const theme_parts::Part *known = language == nullptr ? nullptr : language->part(part.number);
    return known == nullptr ? StandardColor::None : known->standard;
}

// The parts for words of the user say nothing about the theme.
bool isForWordsOfTheUser(const GivenPart &part)
{
    const theme_parts::Language *language = theme_parts::language(part.language);
    const theme_parts::Part *known = language == nullptr ? nullptr : language->part(part.number);
    return known != nullptr && known->name.startsWith(QLatin1String("USER"), Qt::CaseInsensitive);
}

// The color that most of the well-known languages have for these parts; every language has one vote, the color it has most. A color that three
// languages share goes before `plain`.
QColor mostUsed(const std::vector<GivenPart> &parts, const std::optional<QColor> &plain, const std::function<QColor(const PartValues &)> &shown)
{
    std::vector<GivenPart> voters;
    std::copy_if(parts.begin(), parts.end(), std::back_inserter(voters), [](const GivenPart &part) { return wellKnown().contains(part.language) && !isForWordsOfTheUser(part); });
    if (voters.empty())
        voters = parts;
    std::map<QString, std::vector<std::pair<QRgb, int>>> perLanguage;
    std::map<QRgb, int> total;
    for (const GivenPart &part : voters) {
        const QRgb color = shown(part.values).rgb();
        ++total[color];
        auto &counts = perLanguage[part.language];
        const auto known = std::find_if(counts.begin(), counts.end(), [color](const auto &each) { return each.first == color; });
        if (known == counts.end())
            counts.emplace_back(color, 1);
        else
            ++known->second;
    }
    std::map<QRgb, int> votes;
    for (const auto &[language, counts] : perLanguage)  // the first of those it has as often
        ++votes[std::max_element(counts.begin(), counts.end(), [](const auto &one, const auto &other) { return one.second < other.second; })->first];
    constexpr int enough = 3;
    const auto rank = [&](const std::pair<const QRgb, int> &vote) {
        const bool isShared = vote.second >= enough && (!plain || vote.first != plain->rgb());
        return std::tuple(isShared, vote.second, total[vote.first], vote.first);
    };
    return QColor::fromRgb(std::max_element(votes.begin(), votes.end(), [&rank](const auto &one, const auto &other) { return rank(one) < rank(other); })->first);
}

std::map<StandardColor, PartValues> standardColors(const std::vector<GivenPart> &parts, const Look &normal)
{
    std::map<StandardColor, PartValues> result;
    for (const StandardColor color : standard_colors::all()) {
        std::vector<GivenPart> ofColor;
        std::copy_if(parts.begin(), parts.end(), std::back_inserter(ofColor), [color](const GivenPart &part) { return standardOf(part) == color; });
        if (ofColor.empty())
            continue;
        PartValues &values = result[color];
        values.text = mostUsed(ofColor, normal.text, [&normal](const PartValues &part) { return part.text.value_or(normal.text); });
        const QColor background = mostUsed(ofColor, std::nullopt, [&normal](const PartValues &part) { return part.background.value_or(normal.background); });
        if (background != normal.background)
            values.background = background;
    }
    return result;
}

// What a part has without colors of its own, but for normal text: its standard color, or that of the root theme for the part itself.
PartValues behind(const LayeredTheme &theme, const GivenPart &part)
{
    if (const StandardColor color = standardOf(part); color != StandardColor::None) {
        const auto found = theme.standard.find(color);
        return found == theme.standard.end() ? PartValues() : found->second;
    }
    const auto &languages = layered_theme::root(theme.isDark).languages;
    const auto language = languages.find(part.language);
    if (language == languages.end())
        return {};
    const auto found = language->second.parts.find(part.number);
    return found == language->second.parts.end() ? PartValues() : found->second;
}

// The parts that only the root theme colors, which the file doesn't name: they looked as normal text.
void addUnnamed(std::vector<GivenPart> &parts, bool isDark)
{
    for (const auto &[language, values] : layered_theme::root(isDark).languages) {
        for (const auto &[number, color] : values.parts) {
            if (std::none_of(parts.begin(), parts.end(), [&](const GivenPart &each) { return each.language == language && each.number == number; }))
                parts.push_back({language, number, {}});
        }
    }
}

// What a part needs itself, to look as before in front of what is behind it.
PartValues ownValues(const GivenPart &part, const PartValues &standard, const Look &normal, const PartValues &normalFont)
{
    PartValues own;
    if (const QColor text = part.values.text.value_or(normal.text); text != standard.text.value_or(normal.text))
        own.text = text;
    if (const QColor background = part.values.background.value_or(normal.background); background != standard.background.value_or(normal.background))
        own.background = background;
    // The program itself gives these languages a font and a size, and some of them bold or italic.
    const bool isDerived = derived_styles::has(part.language);
    const bool hasProgramFont = isDerived || part.language == QLatin1String("nfo");
    if (hasProgramFont || part.values.font != normalFont.font)
        own.font = part.values.font;
    if (hasProgramFont || part.values.size != normalFont.size)
        own.size = part.values.size;
    const int plain = normalFont.style.value_or(0);
    if (isDerived)
        own.style = part.values.style;
    else if (const int style = part.values.style.value_or(plain); style != standard.style.value_or(plain))
        own.style = style;
    return own;
}

std::optional<QColor> shownIn(const TextTheme &theme, const QString &name, part_colors::Kind kind)
{
    const ThemeStyle *style = theme.global(name);
    const std::optional<QColor> own = style == nullptr ? std::nullopt : kind == part_colors::Text ? style->foreground : style->background;
    return own ? own : part_colors::without(theme, name, kind);
}

// A part of the text area without a color of its own would get that of the root theme now. Where that differs from what it showed, it gets that.
void keepShown(LayeredTheme &result, const TextTheme &before)
{
    const std::map<QString, PartValues> &root = layered_theme::root(result.isDark).general;
    bool isChanged = true;
    while (isChanged) {  // what a part shows can depend on another part
        isChanged = false;
        const TextTheme now = layered_theme::complete(result);
        for (const auto &[name, values] : root) {
            for (const auto &[kind, member] : {std::pair(part_colors::Text, &PartValues::text), std::pair(part_colors::Background, &PartValues::background)}) {
                const std::optional<QColor> shown = shownIn(before, name, kind);
                if (!(values.*member).has_value() || (result.general[name].*member).has_value() || !shown || shown == shownIn(now, name, kind))
                    continue;
                result.general[name].*member = shown;
                isChanged = true;
            }
        }
    }
    std::erase_if(result.general, [](const auto &each) { return each.second.isEmpty(); });
}

} // namespace

namespace theme_conversion {

LayeredTheme layered(const TextTheme &theme, const LayeredTheme *shipped)
{
    LayeredTheme result;
    const Look normal{theme.normalText(), theme.normalBackground()};
    result.isDark = shipped == nullptr ? part_colors::isDark(normal.background, normal.text) : shipped->isDark;
    for (const ThemeStyle &style : theme.globals) {
        if (standard_colors::named(style.name) == StandardColor::None)
            result.general.try_emplace(style.name, givenBy(style));
    }
    const PartValues normalFont = result.general[QStringLiteral("Default Style")];
    std::vector<GivenPart> parts = givenParts(theme);
    result.standard = shipped == nullptr ? standardColors(parts, normal) : shipped->standard;
    addUnnamed(parts, result.isDark);
    for (const GivenPart &part : parts) {
        const PartValues own = ownValues(part, behind(result, part), normal, normalFont);
        if (!own.isEmpty())
            result.languages[part.language].parts[part.number] = own;
    }
    for (const LexerTheme &lexer : theme.lexers) {
        if (lexer.isDerived)
            continue;
        if (!lexer.extensions.isEmpty())
            result.languages[lexer.name].extensions = lexer.extensions;
        for (const ThemeStyle &style : lexer.styles) {
            if (style.keywordClass.isEmpty() || style.extraWords.isEmpty())
                continue;
            QString &words = result.languages[lexer.name].words[style.keywordClass];
            words = (words + QLatin1Char(' ') + style.extraWords).simplified();
        }
    }
    keepShown(result, theme);
    return result;
}

} // namespace theme_conversion

} // namespace chrono_text
