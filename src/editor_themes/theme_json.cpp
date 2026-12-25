#include "editor_themes/theme_json.h"

#include "documents/line_spacing.h"
#include "editor_themes/theme_parts.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// theme_json.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language; borders
// v1.2.160: Files with clear names and places
// v1.2.154: Initial release

namespace chrono_text {

namespace {

using Lines = std::vector<std::pair<QString, QByteArray>>;  // names with their values as text

constexpr int format = 1;
const QString normalText = QStringLiteral("Default Style");  // its name in the program
const QString writtenNormalText = QStringLiteral("Normal text");
const QString selectionText = QStringLiteral("selected-text-color");  // true: selected text has that of the theme

const std::vector<std::pair<int, QString>> &styleWords()
{
    static const std::vector<std::pair<int, QString>> words{{1, QStringLiteral("bold")}, {2, QStringLiteral("italic")}, {4, QStringLiteral("underline")}};
    return words;
}

QByteArray written(const QJsonValue &value)
{
    return QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact).chopped(1).mid(1);
}

QByteArray onOneLine(const Lines &values)
{
    QByteArray text;
    for (const auto &[name, value] : values)
        text += (text.isEmpty() ? "" : ", ") + written(name) + ": " + value;
    return '{' + text + '}';
}

// One value on each line; `depth` is that of the object itself.
QByteArray onLines(const Lines &values, int depth)
{
    if (values.empty())
        return "{}";
    QByteArray text = "{\n";
    for (std::size_t index = 0; index < values.size(); ++index)
        text += QByteArray(2 * (depth + 1), ' ') + written(values[index].first) + ": " + values[index].second + (index + 1 < values.size() ? ",\n" : "\n");
    return text + QByteArray(2 * depth, ' ') + '}';
}

QString styleText(int bits)
{
    QStringList words;
    for (const auto &[bit, word] : styleWords()) {
        if ((bits & bit) != 0)
            words += word;
    }
    return words.isEmpty() ? QStringLiteral("plain") : words.join(QLatin1Char(' '));
}

std::optional<int> styleBits(const QString &text)
{
    if (text.isEmpty())
        return std::nullopt;
    int bits = 0;
    const QStringList given = text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const auto &[bit, word] : styleWords()) {
        if (given.contains(word))
            bits |= bit;
    }
    return bits;
}

Lines linesOf(const PartValues &part)
{
    Lines lines;
    const auto add = [&](const QString &name, const auto &value, PartValues::Value kind, const auto &asJson) {
        if (value)
            lines.emplace_back(name, written(asJson(*value)));
        else if ((part.takenAway & kind) != 0)
            lines.emplace_back(name, "null");
    };
    const auto color = [](const QColor &one) { return QJsonValue(one.name().toUpper()); };
    const auto itself = [](const auto &one) { return QJsonValue(one); };
    add(QStringLiteral("text"), part.text, PartValues::Text, color);
    add(QStringLiteral("background"), part.background, PartValues::Background, color);
    add(QStringLiteral("border"), part.border, PartValues::Border, color);
    add(QStringLiteral("font"), part.font, PartValues::Font, itself);
    add(QStringLiteral("size"), part.size, PartValues::Size, itself);
    add(QStringLiteral("style"), part.style, PartValues::Style, [](int bits) { return QJsonValue(styleText(bits)); });
    add(QStringLiteral("lineSpacing"), part.lineSpacing, PartValues::LineSpacing, itself);
    return lines;
}

PartValues partIn(const QJsonObject &object)
{
    PartValues part;
    const auto take = [&](const QString &name, auto &value, PartValues::Value kind, const auto &fromJson) {
        const QJsonValue found = object.value(name);
        if (found.isNull())
            part.takenAway |= kind;
        else if (!found.isUndefined())
            value = fromJson(found);
    };
    const auto color = [](const QJsonValue &value) {
        const QString text = value.toString();
        const QColor one = text.size() == 7 && text.startsWith(QLatin1Char('#')) ? QColor::fromString(text) : QColor();
        return one.isValid() ? std::optional(one) : std::nullopt;
    };
    take(QStringLiteral("text"), part.text, PartValues::Text, color);
    take(QStringLiteral("background"), part.background, PartValues::Background, color);
    take(QStringLiteral("border"), part.border, PartValues::Border, color);
    take(QStringLiteral("font"), part.font, PartValues::Font, [](const QJsonValue &value) { return value.toString().isEmpty() ? std::nullopt : std::optional(value.toString()); });
    take(QStringLiteral("size"), part.size, PartValues::Size, [](const QJsonValue &value) { return value.toInt() > 0 ? std::optional(value.toInt()) : std::nullopt; });
    take(QStringLiteral("style"), part.style, PartValues::Style, [](const QJsonValue &value) { return styleBits(value.toString()); });
    take(QStringLiteral("lineSpacing"), part.lineSpacing, PartValues::LineSpacing, [](const QJsonValue &value) {
        const int pixels = value.toInt(-1);
        return pixels >= line_spacing::least && pixels <= line_spacing::most ? std::optional(pixels) : std::nullopt;
    });
    return part;
}

Lines generalLines(const std::map<QString, PartValues> &general)
{
    Lines lines;
    const auto add = [&](const QString &name) {
        const auto found = general.find(name);
        const QString shown = name == normalText ? writtenNormalText : name;
        if (found != general.end() && std::none_of(lines.begin(), lines.end(), [&shown](const auto &line) { return line.first == shown; }))
            lines.emplace_back(shown, onOneLine(linesOf(found->second)));
    };
    for (const theme_parts::General &part : theme_parts::general())
        add(part.name);
    for (const auto &[name, values] : general)
        add(name);
    return lines;
}

std::map<QString, PartValues> generalIn(const QJsonObject &object)
{
    std::map<QString, PartValues> general;
    for (auto each = object.begin(); each != object.end(); ++each) {
        if (const PartValues values = partIn(each.value().toObject()); !values.isEmpty())
            general[each.key() == writtenNormalText ? normalText : each.key()] = values;
    }
    return general;
}

Lines languageLines(const QString &name, const LanguageValues &language)
{
    const theme_parts::Language *known = theme_parts::language(name);
    Lines lines;
    if (language.extensions)
        lines.emplace_back(QStringLiteral("extensions"), written(language.extensions->join(QLatin1Char(' '))));
    if (!language.words.empty()) {
        Lines words;
        for (const auto &[list, text] : language.words)
            words.emplace_back(list, written(text));
        lines.emplace_back(QStringLiteral("words"), onLines(words, 4));
    }
    if (!language.general.empty())
        lines.emplace_back(QStringLiteral("general"), onLines(generalLines(language.general), 4));
    if (!language.parts.empty()) {
        Lines parts;
        for (const auto &[number, values] : language.parts) {
            Lines part = linesOf(values);
            // The name is for people who read the file.
            if (const theme_parts::Part *one = known == nullptr ? nullptr : known->part(number))
                part.insert(part.begin(), {QStringLiteral("name"), written(one->name)});
            parts.emplace_back(QString::number(number), onOneLine(part));
        }
        lines.emplace_back(QStringLiteral("parts"), onLines(parts, 4));
    }
    return lines;
}

LanguageValues languageIn(const QJsonObject &object)
{
    LanguageValues language;
    if (const QJsonValue extensions = object.value(QLatin1String("extensions")); extensions.isString())
        language.extensions = extensions.toString().toLower().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    const QJsonObject words = object.value(QLatin1String("words")).toObject();
    for (auto each = words.begin(); each != words.end(); ++each)
        language.words[each.key()] = each.value().toString().simplified();
    language.general = generalIn(object.value(QLatin1String("general")).toObject());
    const QJsonObject parts = object.value(QLatin1String("parts")).toObject();
    for (auto each = parts.begin(); each != parts.end(); ++each) {
        bool isNumber = false;
        const int number = each.key().toInt(&isNumber);
        if (const PartValues values = partIn(each.value().toObject()); isNumber && !values.isEmpty())
            language.parts[number] = values;
    }
    return language;
}

} // namespace

namespace theme_json {

std::optional<LayeredTheme> read(const QByteArray &text)
{
    const QJsonObject file = QJsonDocument::fromJson(text).object();
    const QJsonObject written = file.value(QLatin1String("editor-theme")).toObject();
    const QString kind = written.value(QLatin1String("theme")).toString();
    if (kind != QLatin1String("dark") && kind != QLatin1String("light"))
        return std::nullopt;
    LayeredTheme theme;
    theme.isDark = kind == QLatin1String("dark");
    theme.changedTheme = written.value(QLatin1String("changes")).toString();
    if (const QJsonValue selection = written.value(selectionText); selection.isBool())
        theme.hasSelectionText = selection.toBool();
    theme.general = generalIn(written.value(QLatin1String("general")).toObject());
    const QJsonObject standard = written.value(QLatin1String("standard")).toObject();
    for (const StandardColor color : standard_colors::all()) {
        if (const PartValues values = partIn(standard.value(standard_colors::nameOf(color)).toObject()); !values.isEmpty())
            theme.standard[color] = values;
    }
    const QJsonObject languages = written.value(QLatin1String("languages")).toObject();
    for (auto each = languages.begin(); each != languages.end(); ++each) {
        if (const LanguageValues values = languageIn(each.value().toObject()); !values.isEmpty())
            theme.languages[each.key()] = values;
    }
    return theme;
}

QByteArray write(const LayeredTheme &theme)
{
    Lines standard;
    for (const StandardColor color : standard_colors::all()) {
        if (const auto found = theme.standard.find(color); found != theme.standard.end())
            standard.emplace_back(standard_colors::nameOf(color), onOneLine(linesOf(found->second)));
    }
    Lines languages;
    for (const auto &[name, values] : theme.languages)
        languages.emplace_back(name, onLines(languageLines(name, values), 3));
    std::sort(languages.begin(), languages.end(), [](const auto &one, const auto &other) { return one.first.compare(other.first, Qt::CaseInsensitive) < 0; });

    Lines lines{{QStringLiteral("theme"), written(theme.isDark ? QStringLiteral("dark") : QStringLiteral("light"))},
                {QStringLiteral("program"), written(QStringLiteral("Chrono Text"))},
                {QStringLiteral("version"), written(QStringLiteral(CHRONO_TEXT_VERSION))},
                {QStringLiteral("format"), written(format)}};
    if (!theme.changedTheme.isEmpty())
        lines.emplace_back(QStringLiteral("changes"), written(theme.changedTheme));
    if (theme.hasSelectionText)
        lines.emplace_back(selectionText, written(*theme.hasSelectionText));
    lines.emplace_back(QStringLiteral("general"), onLines(generalLines(theme.general), 2));
    lines.emplace_back(QStringLiteral("standard"), onLines(standard, 2));
    lines.emplace_back(QStringLiteral("languages"), onLines(languages, 2));
    return onLines({{QStringLiteral("editor-theme"), onLines(lines, 1)}}, 0) + '\n';
}

} // namespace theme_json

} // namespace chrono_text
