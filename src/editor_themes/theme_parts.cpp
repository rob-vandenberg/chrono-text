#include "editor_themes/theme_parts.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

// --- Version ------------------------------------------------------------
// theme_parts.cpp 1.3.186

// --- Version history ----------------------------------------------------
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

const Language *language(const QString &name)
{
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
