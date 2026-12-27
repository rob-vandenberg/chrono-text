#include "editor_themes/theme_parts.h"

#include "user_languages/language_key.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

// --- Version ------------------------------------------------------------
// theme_parts.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.160: Files with clear names and places
// v1.2.155: Which of the two colors a part can have
// v1.2.154: Initial release

namespace chrono_text {

namespace theme_parts {

namespace {

struct Table {
    std::vector<Language> languages;
    std::vector<General> general;
};

int colorsOf(const QJsonValue &part)
{
    const QString colors = part[QLatin1String("colors")].toString();
    return colors == QLatin1String("text") ? 1 : colors == QLatin1String("background") ? 2 : bothColors;
}

Table read()
{
    Table table;
    QFile file(QStringLiteral(":/data/editor-theme-parts.json"));
    if (!file.open(QIODevice::ReadOnly))
        return table;
    const QJsonObject written = QJsonDocument::fromJson(file.readAll()).object();
    for (const QJsonValue &each : written.value(QLatin1String("general")).toArray())
        table.general.push_back({each[QLatin1String("name")].toString(), each[QLatin1String("number")].toInt(), each[QLatin1String("font")].toBool(), colorsOf(each),
                                 each[QLatin1String("border")].toBool()});
    for (const QJsonValue &each : written.value(QLatin1String("languages")).toArray()) {
        Language language{each[QLatin1String("name")].toString(), each[QLatin1String("description")].toString(), {}};
        for (const QJsonValue &part : each[QLatin1String("parts")].toArray()) {
            language.parts.push_back({part[QLatin1String("number")].toInt(), part[QLatin1String("name")].toString(), part[QLatin1String("words")].toString(),
                                      standard_colors::named(part[QLatin1String("standard")].toString()), colorsOf(part)});
        }
        table.languages.push_back(std::move(language));
    }
    return table;
}

const Table &table()
{
    static const Table read = theme_parts::read();
    return read;
}

} // namespace

const Part *Language::part(int number) const
{
    const auto found = std::find_if(parts.begin(), parts.end(), [number](const Part &each) { return each.number == number; });
    return found == parts.end() ? nullptr : &*found;
}

const std::vector<Language> &languages()
{
    return table().languages;
}

const Language &userLanguage()
{
    static const Language language = [] {
        using enum StandardColor;
        const std::vector<std::pair<QString, StandardColor>> parts{
            {QStringLiteral("DEFAULT"), None}, {QStringLiteral("COMMENTS"), Comments}, {QStringLiteral("LINE COMMENTS"), Comments}, {QStringLiteral("NUMBERS"), Numbers},
            {QStringLiteral("KEYWORDS1"), Keywords}, {QStringLiteral("KEYWORDS2"), Types}, {QStringLiteral("KEYWORDS3"), Functions}, {QStringLiteral("KEYWORDS4"), Classes},
            {QStringLiteral("KEYWORDS5"), Variables}, {QStringLiteral("KEYWORDS6"), Preprocessor}, {QStringLiteral("KEYWORDS7"), Attributes}, {QStringLiteral("KEYWORDS8"), Labels},
            {QStringLiteral("OPERATORS"), Operators}, {QStringLiteral("FOLDER IN CODE1"), Keywords}, {QStringLiteral("FOLDER IN CODE2"), Keywords},
            {QStringLiteral("FOLDER IN COMMENT"), Comments}, {QStringLiteral("DELIMITERS1"), Strings}, {QStringLiteral("DELIMITERS2"), Strings},
            {QStringLiteral("DELIMITERS3"), Strings}, {QStringLiteral("DELIMITERS4"), Strings}, {QStringLiteral("DELIMITERS5"), Strings}, {QStringLiteral("DELIMITERS6"), Strings},
            {QStringLiteral("DELIMITERS7"), Strings}, {QStringLiteral("DELIMITERS8"), Strings}};
        Language made{user_language_key::anyOne, {}, {}};
        for (const auto &[name, standard] : parts)
            made.parts.push_back({static_cast<int>(made.parts.size()), name, {}, standard, bothColors});
        return made;
    }();
    return language;
}

const Language *language(const QString &name)
{
    if (user_language_key::isOne(name))
        return &userLanguage();
    const auto found = std::find_if(languages().begin(), languages().end(), [&name](const Language &each) { return each.name == name; });
    return found == languages().end() ? nullptr : &*found;
}

const std::vector<General> &general()
{
    return table().general;
}

const General *general(const QString &name)
{
    const auto found = std::find_if(general().begin(), general().end(), [&name](const General &each) { return each.name == name; });
    return found == general().end() ? nullptr : &*found;
}

} // namespace theme_parts

} // namespace chrono_text
