#include "editor_themes/layered_theme.h"

#include "editor_themes/derived_styles.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_json.h"
#include "editor_themes/theme_parts.h"

#include <QFile>

#include <algorithm>
#include <set>

// --- Version ------------------------------------------------------------
// layered_theme.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v1.3.186: Every part of the text area can differ per language; borders
// v1.2.160: Files with clear names and places
// v1.2.155: The root has colors of its own for parts that have no standard color; the standard colors are among the general parts of the complete theme
// v1.2.154: Initial release

namespace chrono_text {

namespace {

LayeredTheme readRoot(const QString &name)
{
    QFile file(QStringLiteral(":/data/root-themes/") + name);
    return file.open(QIODevice::ReadOnly) ? theme_json::read(file.readAll()).value_or(LayeredTheme()) : LayeredTheme();
}

template <typename Key>
PartValues valuesOf(const std::map<Key, PartValues> &parts, const Key &key)
{
    const auto found = parts.find(key);
    return found == parts.end() ? PartValues() : found->second;
}

template <typename Value>
const std::optional<Value> &firstOf(const std::optional<Value> &own, const std::optional<Value> &above)
{
    return own ? own : above;
}

ThemeStyle styleOf(const QString &name, int number, const PartValues &own, const PartValues &above)
{
    ThemeStyle style;
    style.name = name;
    style.id = number;
    // What the theme says is off doesn't come from the root theme.
    const auto isOff = [&own](PartValues::Value value) { return (own.takenAway & value) != 0; };
    style.writtenForeground = isOff(PartValues::Text) ? own.text : firstOf(own.text, above.text);
    style.writtenBackground = isOff(PartValues::Background) ? own.background : firstOf(own.background, above.background);
    style.border = isOff(PartValues::Border) ? own.border : firstOf(own.border, above.border);
    // What no layer has is off.
    style.countedColours = (style.writtenForeground ? 1 : 0) | (style.writtenBackground ? 2 : 0);
    style.countColours();
    style.fontName = own.font.value_or(QString());
    style.fontSize = own.size;
    style.fontStyle = own.style;
    style.lineSpacing = own.lineSpacing;
    return style;
}

void addGeneral(TextTheme &result, const LayeredTheme &theme, const LayeredTheme &root)
{
    std::set<QString> added;
    const auto add = [&](const QString &name, int number, bool hasFont) {
        if (!added.insert(name).second)
            return;
        ThemeStyle style = styleOf(name, number, valuesOf(theme.general, name), valuesOf(root.general, name));
        style.hasFont = hasFont;
        result.globals.push_back(std::move(style));
    };
    for (const theme_parts::General &part : theme_parts::general())
        add(part.name, part.number, part.hasFont);
    for (const LayeredTheme *each : {&theme, &root}) {
        for (const auto &[name, values] : each->general)
            add(name, 0, false);
    }
    for (const StandardColor color : standard_colors::all())
        result.globals.push_back(styleOf(standard_colors::nameOf(color), 0, valuesOf(theme.standard, color), valuesOf(root.standard, color)));
}

// The parts of the whole text area that a language has for itself, with everything that the layers give them.
std::vector<ThemeStyle> generalOf(const LanguageValues &language, const LayeredTheme &theme, const LayeredTheme &root)
{
    std::vector<ThemeStyle> styles;
    for (const auto &[name, own] : language.general) {
        const PartValues all = valuesOf(theme.general, name);
        const PartValues last = valuesOf(root.general, name);
        PartValues values = own;
        values.font = firstOf(own.font, all.font);
        values.size = firstOf(own.size, all.size);
        values.style = firstOf(own.style, all.style);
        values.lineSpacing = firstOf(own.lineSpacing, all.lineSpacing);
        PartValues above;
        above.text = firstOf(all.text, last.text);
        above.background = firstOf(all.background, last.background);
        above.border = firstOf(all.border, last.border);
        const theme_parts::General *part = theme_parts::general(name);
        ThemeStyle style = styleOf(name, part == nullptr ? 0 : part->number, values, above);
        style.hasFont = part != nullptr && part->hasFont;
        styles.push_back(std::move(style));
    }
    return styles;
}

// What the root theme itself has for a part without a standard color.
PartValues atRoot(const LayeredTheme &root, const QString &language, int number)
{
    const auto found = root.languages.find(language);
    return found == root.languages.end() ? PartValues() : valuesOf(found->second.parts, number);
}

LexerTheme languageOf(const LayeredTheme &theme, const LayeredTheme &root, const QString &name, const theme_parts::Language *known)
{
    const auto given = theme.languages.find(name);
    const LanguageValues own = given == theme.languages.end() ? LanguageValues() : given->second;
    LexerTheme lexer;
    lexer.name = name;
    lexer.description = known == nullptr ? QString() : known->description;
    lexer.extensions = own.extensions.value_or(QStringList());
    lexer.globals = generalOf(own, theme, root);
    lexer.hasSelectionText = valuesOf(own.general, QStringLiteral("Selected text colour")).text.has_value();
    std::map<QString, QString> words = own.words;
    const auto add = [&](const theme_parts::Part &part) {
        PartValues above = valuesOf(theme.standard, part.standard);
        const PartValues last = part.standard == StandardColor::None ? atRoot(root, name, part.number) : valuesOf(root.standard, part.standard);
        above.text = firstOf(above.text, last.text);
        above.background = firstOf(above.background, last.background);
        ThemeStyle style = styleOf(part.name, part.number, valuesOf(own.parts, part.number), above);
        style.hasFont = true;
        if (part.standard == StandardColor::None) {
            style.fontStyle = firstOf(style.fontStyle, last.style);  // the bold text of a terminal
            // The font of MS-DOS Style. Its font and its size each count until the theme gives one of its own.
            style.hasFontOfProgram = style.fontName.isEmpty() && last.font;
            if (style.hasFontOfProgram)
                style.fontName = *last.font;
            style.fontSize = firstOf(style.fontSize, last.size);
        }
        style.keywordClass = part.keywordClass;
        if (const auto extra = words.extract(part.keywordClass); !extra.empty())
            style.extraWords = extra.mapped();
        lexer.styles.push_back(std::move(style));
    };
    if (known != nullptr)
        std::for_each(known->parts.begin(), known->parts.end(), add);
    // Parts that the table doesn't have, of a theme from elsewhere.
    for (const auto &[number, values] : own.parts) {
        if (known == nullptr || known->part(number) == nullptr)
            add({number, QString::number(number), {}, StandardColor::None});
    }
    return lexer;
}

PartValues changesOf(const PartValues &from, const PartValues &to)
{
    PartValues changed;
    const auto compare = [&](auto member, PartValues::Value value) {
        if (from.*member == to.*member)
            return;
        changed.*member = to.*member;
        if (!(to.*member).has_value())
            changed.takenAway |= value;
    };
    compare(&PartValues::text, PartValues::Text);
    compare(&PartValues::background, PartValues::Background);
    compare(&PartValues::border, PartValues::Border);
    compare(&PartValues::font, PartValues::Font);
    compare(&PartValues::size, PartValues::Size);
    compare(&PartValues::style, PartValues::Style);
    compare(&PartValues::lineSpacing, PartValues::LineSpacing);
    return changed;
}

PartValues withChangesOf(PartValues part, const PartValues &changed)
{
    const auto take = [&](auto member, PartValues::Value value) {
        if ((changed.*member).has_value())
            part.*member = changed.*member;
        else if ((changed.takenAway & value) != 0)
            (part.*member).reset();
    };
    take(&PartValues::text, PartValues::Text);
    take(&PartValues::background, PartValues::Background);
    take(&PartValues::border, PartValues::Border);
    take(&PartValues::font, PartValues::Font);
    take(&PartValues::size, PartValues::Size);
    take(&PartValues::style, PartValues::Style);
    take(&PartValues::lineSpacing, PartValues::LineSpacing);
    return part;
}

template <typename Key>
std::map<Key, PartValues> changesOf(const std::map<Key, PartValues> &from, const std::map<Key, PartValues> &to)
{
    std::map<Key, PartValues> changed;
    for (const auto *each : {&from, &to}) {
        for (const auto &[key, values] : *each) {
            if (const PartValues one = changesOf(valuesOf(from, key), valuesOf(to, key)); !one.isEmpty())
                changed[key] = one;
        }
    }
    return changed;
}

template <typename Key>
void takeChanges(std::map<Key, PartValues> &parts, const std::map<Key, PartValues> &changed)
{
    for (const auto &[key, values] : changed) {
        const PartValues now = withChangesOf(valuesOf(parts, key), values);
        if (now.isEmpty())
            parts.erase(key);
        else
            parts[key] = now;
    }
}

LanguageValues changesOf(const LanguageValues &from, const LanguageValues &to)
{
    LanguageValues changed;
    changed.parts = changesOf(from.parts, to.parts);
    changed.general = changesOf(from.general, to.general);
    for (const auto &[list, words] : to.words) {
        if (const auto before = from.words.find(list); before == from.words.end() || before->second != words)
            changed.words[list] = words;
    }
    for (const auto &[list, words] : from.words) {
        if (!to.words.contains(list))
            changed.words[list] = QString();
    }
    if (from.extensions != to.extensions)
        changed.extensions = to.extensions.value_or(QStringList());
    return changed;
}

void takeChanges(LanguageValues &language, const LanguageValues &changed)
{
    takeChanges(language.parts, changed.parts);
    takeChanges(language.general, changed.general);
    for (const auto &[list, words] : changed.words) {
        if (words.isEmpty())
            language.words.erase(list);
        else
            language.words[list] = words;
    }
    if (changed.extensions)
        language.extensions = changed.extensions->isEmpty() ? std::nullopt : changed.extensions;
}

} // namespace

namespace layered_theme {

const LayeredTheme &root(bool isDark)
{
    static const LayeredTheme dark = readRoot(QStringLiteral("editor-theme-dark.json"));
    static const LayeredTheme light = readRoot(QStringLiteral("editor-theme-light.json"));
    return isDark ? dark : light;
}

TextTheme complete(const LayeredTheme &theme)
{
    const LayeredTheme &behind = root(theme.isDark);
    TextTheme result;
    result.isDark = theme.isDark;
    result.hasSelectionText = theme.hasSelectionText.value_or(false);
    addGeneral(result, theme, behind);
    for (const theme_parts::Language &language : theme_parts::languages())
        result.lexers.push_back(languageOf(theme, behind, language.name, &language));
    const theme_parts::Language &ofUser = theme_parts::userLanguage();
    result.lexers.push_back(languageOf(theme, behind, ofUser.name, &ofUser));
    for (const auto &[name, values] : theme.languages) {
        if (const theme_parts::Language *known = theme_parts::language(name); known == nullptr || known == &ofUser)
            result.lexers.push_back(languageOf(theme, behind, name, known));
    }
    derived_styles::giveFonts(result);
    return result;
}

LayeredTheme changes(const QString &shippedName, const LayeredTheme &shipped, const LayeredTheme &now)
{
    LayeredTheme changed;
    changed.isDark = shipped.isDark;
    changed.changedTheme = shippedName;
    changed.general = changesOf(shipped.general, now.general);
    changed.standard = changesOf(shipped.standard, now.standard);
    if (shipped.hasSelectionText.value_or(false) != now.hasSelectionText.value_or(false))
        changed.hasSelectionText = now.hasSelectionText.value_or(false);
    for (const LayeredTheme *each : {&shipped, &now}) {
        for (const auto &[name, values] : each->languages) {
            const auto from = shipped.languages.find(name);
            const auto to = now.languages.find(name);
            if (const LanguageValues one = changesOf(from == shipped.languages.end() ? LanguageValues() : from->second, to == now.languages.end() ? LanguageValues() : to->second);
                !one.isEmpty())
                changed.languages[name] = one;
        }
    }
    return changed;
}

LayeredTheme withChanges(const LayeredTheme &shipped, const LayeredTheme &changed)
{
    LayeredTheme result = shipped;
    takeChanges(result.general, changed.general);
    takeChanges(result.standard, changed.standard);
    result.hasSelectionText = firstOf(changed.hasSelectionText, shipped.hasSelectionText);
    for (const auto &[name, values] : changed.languages) {
        LanguageValues &language = result.languages[name];
        takeChanges(language, values);
        if (language.isEmpty())
            result.languages.erase(name);
    }
    return result;
}

std::optional<QColor> above(const LayeredTheme &theme, const QString &language, int number, std::optional<QColor> PartValues::*color)
{
    const theme_parts::Language *known = theme_parts::language(language);
    const theme_parts::Part *part = known == nullptr ? nullptr : known->part(number);
    const StandardColor standard = part == nullptr ? StandardColor::None : part->standard;
    const LayeredTheme &behind = root(theme.isDark);
    if (standard == StandardColor::None)
        return atRoot(behind, language, number).*color;
    return firstOf(valuesOf(theme.standard, standard).*color, valuesOf(behind.standard, standard).*color);
}

Source sourceOf(const LayeredTheme &theme, const QString &language, int number, std::optional<QColor> PartValues::*color)
{
    const auto own = theme.languages.find(language);
    if (own != theme.languages.end() && (valuesOf(own->second.parts, number).*color).has_value())
        return Source::Itself;
    const theme_parts::Language *known = theme_parts::language(language);
    const theme_parts::Part *part = known == nullptr ? nullptr : known->part(number);
    const StandardColor standard = part == nullptr ? StandardColor::None : part->standard;
    const LayeredTheme &behind = root(theme.isDark);
    if ((valuesOf(theme.standard, standard).*color).has_value())
        return Source::StandardColor;
    if ((valuesOf(behind.standard, standard).*color).has_value() || (standard == StandardColor::None && (atRoot(behind, language, number).*color).has_value()))
        return Source::Program;
    const QString normal = QStringLiteral("Default Style");
    if (own != theme.languages.end() && (valuesOf(own->second.general, normal).*color).has_value())
        return Source::NormalTextOfLanguage;
    return (valuesOf(theme.general, normal).*color).has_value() ? Source::NormalText : Source::Program;
}

} // namespace layered_theme

} // namespace chrono_text
