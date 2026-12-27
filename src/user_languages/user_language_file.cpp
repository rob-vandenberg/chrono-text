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


#include "user_languages/user_language_file.h"

#include <QRegularExpression>
#include <QStringDecoder>
#include <QXmlStreamReader>

#include <algorithm>
#include <map>
#include <utility>

// --- Version ------------------------------------------------------------
// user_language_file.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text::user_language_file {

namespace {

const QString root = QStringLiteral("NotepadPlus");
const QString element = QStringLiteral("UserLang");
const QStringList knownVersions{QStringLiteral("2.0"), QStringLiteral("2.1")};
constexpr const char *version = "2.1";
constexpr const char *yes = "yes";

const std::array<QString, UserLanguage::listCount> &listNames()
{
    static const std::array<QString, UserLanguage::listCount> names{
        QStringLiteral("Comments"), QStringLiteral("Numbers, prefix1"), QStringLiteral("Numbers, prefix2"), QStringLiteral("Numbers, extras1"), QStringLiteral("Numbers, extras2"),
        QStringLiteral("Numbers, suffix1"), QStringLiteral("Numbers, suffix2"), QStringLiteral("Numbers, range"), QStringLiteral("Operators1"), QStringLiteral("Operators2"),
        QStringLiteral("Folders in code1, open"), QStringLiteral("Folders in code1, middle"), QStringLiteral("Folders in code1, close"), QStringLiteral("Folders in code2, open"),
        QStringLiteral("Folders in code2, middle"), QStringLiteral("Folders in code2, close"), QStringLiteral("Folders in comment, open"), QStringLiteral("Folders in comment, middle"),
        QStringLiteral("Folders in comment, close"), QStringLiteral("Keywords1"), QStringLiteral("Keywords2"), QStringLiteral("Keywords3"), QStringLiteral("Keywords4"),
        QStringLiteral("Keywords5"), QStringLiteral("Keywords6"), QStringLiteral("Keywords7"), QStringLiteral("Keywords8"), QStringLiteral("Delimiters")};
    return names;
}

const std::map<QString, std::size_t> &olderListNames()
{
    static const std::map<QString, std::size_t> names{
        {QStringLiteral("Operators"), UserLanguage::Operators1}, {QStringLiteral("Folder+"), UserLanguage::Code1Open}, {QStringLiteral("Folder-"), UserLanguage::Code1Close},
        {QStringLiteral("Words1"), UserLanguage::FirstKeywords}, {QStringLiteral("Words2"), UserLanguage::FirstKeywords + 1},
        {QStringLiteral("Words3"), UserLanguage::FirstKeywords + 2}, {QStringLiteral("Words4"), UserLanguage::FirstKeywords + 3},
        {QStringLiteral("Numbers, additional"), UserLanguage::Range}, {QStringLiteral("Numbers, prefixes"), UserLanguage::Prefixes2},
        {QStringLiteral("Numbers, extras with prefixes"), UserLanguage::Extras2}, {QStringLiteral("Numbers, suffixes"), UserLanguage::Suffixes2}};
    return names;
}

const std::array<QString, user_style::count> &styleNames()
{
    static const std::array<QString, user_style::count> names{
        QStringLiteral("DEFAULT"), QStringLiteral("COMMENTS"), QStringLiteral("LINE COMMENTS"), QStringLiteral("NUMBERS"), QStringLiteral("KEYWORDS1"), QStringLiteral("KEYWORDS2"),
        QStringLiteral("KEYWORDS3"), QStringLiteral("KEYWORDS4"), QStringLiteral("KEYWORDS5"), QStringLiteral("KEYWORDS6"), QStringLiteral("KEYWORDS7"), QStringLiteral("KEYWORDS8"),
        QStringLiteral("OPERATORS"), QStringLiteral("FOLDER IN CODE1"), QStringLiteral("FOLDER IN CODE2"), QStringLiteral("FOLDER IN COMMENT"), QStringLiteral("DELIMITERS1"),
        QStringLiteral("DELIMITERS2"), QStringLiteral("DELIMITERS3"), QStringLiteral("DELIMITERS4"), QStringLiteral("DELIMITERS5"), QStringLiteral("DELIMITERS6"),
        QStringLiteral("DELIMITERS7"), QStringLiteral("DELIMITERS8")};
    return names;
}

const std::map<QString, std::size_t> &olderStyleNames()
{
    static const std::map<QString, std::size_t> names{
        {QStringLiteral("FOLDEROPEN"), 13}, {QStringLiteral("FOLDERCLOSE"), 13}, {QStringLiteral("KEYWORD1"), 4}, {QStringLiteral("KEYWORD2"), 5}, {QStringLiteral("KEYWORD3"), 6},
        {QStringLiteral("KEYWORD4"), 7}, {QStringLiteral("COMMENT"), 1}, {QStringLiteral("COMMENT LINE"), 2}, {QStringLiteral("NUMBER"), 3}, {QStringLiteral("OPERATOR"), 12},
        {QStringLiteral("DELIMINER1"), 16}, {QStringLiteral("DELIMINER2"), 17}, {QStringLiteral("DELIMINER3"), 18}};
    return names;
}

template <std::size_t Size>
std::optional<std::size_t> placeOf(const QString &name, const std::array<QString, Size> &names, const std::map<QString, std::size_t> &older)
{
    if (const auto found = std::find(names.begin(), names.end(), name); found != names.end())
        return static_cast<std::size_t>(found - names.begin());
    const auto found = older.find(name);
    return found == older.end() ? std::nullopt : std::optional(found->second);
}

// Six characters: what opens the first three delimiters, then what closes them; a 0 is none.
QString olderDelimiters(const QString &text)
{
    QStringList entries;
    for (int index = 0; index < UserLanguage::delimiters; ++index) {
        const auto one = [&](int place) { const QChar each = place < text.size() && index < 3 ? text[place] : QLatin1Char('0'); return each == QLatin1Char('0') || each.isSpace() ? QString() : QString(each); };
        const auto number = [index](int field) { return QStringLiteral("%1").arg(3 * index + field, 2, 10, QLatin1Char('0')); };
        entries += {number(0) + one(index), number(1), number(2) + one(index + 3)};
    }
    return entries.join(QLatin1Char(' '));
}

// The entries of a list "Comment" have one digit before them: 0 the line comment, 1 and 2 what opens and closes a comment.
QString olderComments(const QString &text)
{
    std::array<QStringList, 5> fields;
    for (const QString &entry : text.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        const int field = entry.startsWith(QLatin1Char('0')) ? 0 : entry.startsWith(QLatin1Char('1')) ? 3 : entry.startsWith(QLatin1Char('2')) ? 4 : -1;
        if (field >= 0 && entry.size() > 1)
            fields[static_cast<std::size_t>(field)].append(entry.mid(1));
    }
    QStringList entries;
    for (std::size_t field = 0; field < fields.size(); ++field) {
        const QString number = QStringLiteral("0%1").arg(field);
        if (fields[field].isEmpty())
            entries.append(number);
        for (const QString &each : std::as_const(fields[field]))
            entries.append(number + each);
    }
    return entries.join(QLatin1Char(' '));
}

std::optional<QColor> colorIn(QStringView text)
{
    bool isNumber = false;
    const uint value = text.toUInt(&isNumber, 16);
    return isNumber && !text.isEmpty() && value <= 0xFFFFFF ? std::optional(QColor::fromRgb(value)) : std::nullopt;
}

UserLanguageLook lookIn(const QXmlStreamAttributes &attributes)
{
    UserLanguageLook look;
    look.text = colorIn(attributes.value(u"fgColor"));
    look.background = colorIn(attributes.value(u"bgColor"));
    bool isNumber = false;
    if (const int counted = attributes.value(u"colorStyle").toInt(&isNumber); isNumber)
        look.countedColors = counted & 3;
    look.font = attributes.value(u"fontName").toString();
    look.size = std::max(0, attributes.value(u"fontSize").toInt());
    look.style = attributes.value(u"fontStyle").toInt() & 7;
    return look;
}

// The language in the element that the reader is at; nothing when it has no name or lacks a part.
std::optional<Entry> languageIn(QXmlStreamReader &reader)
{
    Entry entry;
    UserLanguage &language = entry.language;
    const QXmlStreamAttributes attributes = reader.attributes();
    language.name = attributes.value(u"name").toString().trimmed().left(UserLanguage::longestName);
    language.extensions = attributes.value(u"ext").toString();
    language.isForDark = entry.saysMode = attributes.value(u"darkModeTheme") == QLatin1String(yes);
    const QString written = attributes.value(u"udlVersion").toString();
    const bool isOldest = written.isEmpty();
    const bool isOlder = !knownVersions.contains(written);
    static const std::map<QString, std::size_t> none;
    bool hasSettings = false;
    bool hasLists = false;
    bool hasStyles = false;
    while (reader.readNextStartElement()) {
        const QString part = reader.name().toString();
        hasSettings = hasSettings || part == QLatin1String("Settings");
        hasLists = hasLists || part == QLatin1String("KeywordLists");
        hasStyles = hasStyles || part == QLatin1String("Styles");
        while (reader.readNextStartElement()) {
            const QXmlStreamAttributes own = reader.attributes();
            const QString name = own.value(u"name").toString();
            if (part == QLatin1String("Settings") && reader.name() == QLatin1String("Global")) {
                const auto isOn = [&own](const char *attribute) { return own.value(QLatin1String(attribute)) == QLatin1String(yes); };
                language.ignoresCase = isOn("caseIgnored");
                language.foldsComments = isOn("allowFoldOfComments");
                language.foldsEmptyLines = isOn("foldCompact");
                language.linePlace = static_cast<UserLanguage::LinePlace>(std::clamp(own.value(u"forcePureLC").toInt(), 0, 2));
                language.decimalSeparator = static_cast<UserLanguage::DecimalSeparator>(std::clamp(own.value(u"decimalSeparator").toInt(), 0, 2));
            } else if (part == QLatin1String("Settings") && reader.name() == QLatin1String("Prefix")) {
                for (std::size_t group = 0; group < language.hasPrefixMode.size(); ++group) {
                    const QString attribute = (isOlder ? QStringLiteral("words%1") : QStringLiteral("Keywords%1")).arg(group + 1);
                    language.hasPrefixMode[group] = own.value(attribute) == QLatin1String(yes);
                }
            } else if (part == QLatin1String("KeywordLists") && reader.name() == QLatin1String("Keywords")) {
                const QString text = reader.readElementText(QXmlStreamReader::SkipChildElements);
                if (isOlder && name == QLatin1String("Comment"))
                    language.lists[UserLanguage::Comments] = olderComments(text);
                else if (isOldest && name == QLatin1String("Delimiters"))
                    language.lists[UserLanguage::Delimiters] = olderDelimiters(text);
                else if (const auto list = placeOf(name, listNames(), isOlder ? olderListNames() : none))
                    language.lists[*list] = text;
                continue;  // is at its end already
            } else if (part == QLatin1String("Styles") && reader.name() == QLatin1String("WordsStyle")) {
                if (const auto style = placeOf(name, styleNames(), isOlder ? olderStyleNames() : none)) {
                    entry.looks[*style] = lookIn(own);
                    language.nesting[*style] = own.value(u"nesting").toInt();
                }
            }
            reader.skipCurrentElement();
        }
    }
    return !language.name.isEmpty() && hasSettings && hasLists && hasStyles ? std::optional(std::move(entry)) : std::nullopt;
}

QString escaped(const QString &text)
{
    QString written;
    for (const QChar character : text) {
        if (character == QLatin1Char('&'))
            written += QStringLiteral("&amp;");
        else if (character == QLatin1Char('<'))
            written += QStringLiteral("&lt;");
        else if (character == QLatin1Char('>'))
            written += QStringLiteral("&gt;");
        else if (character == QLatin1Char('"'))
            written += QStringLiteral("&quot;");
        else if (character == QLatin1Char('\r'))
            written += QStringLiteral("&#x000D;");
        else if (character == QLatin1Char('\n'))
            written += QStringLiteral("&#x000A;");
        else if (character == QLatin1Char('\t'))
            written += QStringLiteral("&#x0009;");
        else if (character.unicode() >= 0x20 && character.unicode() < 0xFFFE)  // XML has no others
            written += character;
    }
    return written;
}

QString elementOf(const UserLanguage &language, const UserLanguageLooks &looks)
{
    const auto attribute = [](const QString &name, const QString &value) { return QStringLiteral(" %1=\"%2\"").arg(name, escaped(value)); };
    const auto isOn = [&attribute](const QString &name, bool value) { return attribute(name, QLatin1String(value ? yes : "no")); };
    const QString in2 = QStringLiteral("\n        ");
    const QString in3 = QStringLiteral("\n            ");
    QString text = QLatin1Char('<') + element + attribute(QStringLiteral("name"), language.name) + attribute(QStringLiteral("ext"), language.extensions);
    if (language.isForDark)
        text += attribute(QStringLiteral("darkModeTheme"), QLatin1String(yes));
    text += attribute(QStringLiteral("udlVersion"), QLatin1String(version)) + QLatin1Char('>');
    text += in2 + QStringLiteral("<Settings>") + in3 + QStringLiteral("<Global") + isOn(QStringLiteral("caseIgnored"), language.ignoresCase)
            + isOn(QStringLiteral("allowFoldOfComments"), language.foldsComments) + isOn(QStringLiteral("foldCompact"), language.foldsEmptyLines)
            + attribute(QStringLiteral("forcePureLC"), QString::number(language.linePlace)) + attribute(QStringLiteral("decimalSeparator"), QString::number(language.decimalSeparator))
            + QStringLiteral(" />") + in3 + QStringLiteral("<Prefix");
    for (std::size_t group = 0; group < language.hasPrefixMode.size(); ++group)
        text += isOn(QStringLiteral("Keywords%1").arg(group + 1), language.hasPrefixMode[group]);
    text += QStringLiteral(" />") + in2 + QStringLiteral("</Settings>") + in2 + QStringLiteral("<KeywordLists>");
    for (std::size_t list = 0; list < language.lists.size(); ++list)
        text += in3 + QStringLiteral("<Keywords") + attribute(QStringLiteral("name"), listNames()[list]) + QLatin1Char('>') + escaped(language.lists[list]) + QStringLiteral("</Keywords>");
    text += in2 + QStringLiteral("</KeywordLists>") + in2 + QStringLiteral("<Styles>");
    for (std::size_t style = 0; style < looks.size(); ++style) {
        const UserLanguageLook &look = looks[style];
        const auto hex = [](const QColor &color) { return color.name().mid(1).toUpper(); };
        text += in3 + QStringLiteral("<WordsStyle") + attribute(QStringLiteral("name"), styleNames()[style]);
        if (look.text)
            text += attribute(QStringLiteral("fgColor"), hex(*look.text));
        if (look.background)
            text += attribute(QStringLiteral("bgColor"), hex(*look.background));
        if (look.countedColors != 3)
            text += attribute(QStringLiteral("colorStyle"), QString::number(look.countedColors));
        text += attribute(QStringLiteral("fontName"), look.font) + attribute(QStringLiteral("fontStyle"), QString::number(look.style));
        if (look.size > 0)
            text += attribute(QStringLiteral("fontSize"), QString::number(look.size));
        text += attribute(QStringLiteral("nesting"), QString::number(language.nesting[style])) + QStringLiteral(" />");
    }
    return text + in2 + QStringLiteral("</Styles>\n    </") + element + QLatin1Char('>');
}

// The text of a file in the encoding that it names; it will be written in UTF-8.
std::optional<QString> decoded(const QByteArray &file)
{
    static const QRegularExpression declared(QStringLiteral("^(<\\?xml[^>]*encoding\\s*=\\s*[\"'])([^\"']+)"));
    std::optional<QStringConverter::Encoding> marked = QStringConverter::encodingForData(file);
    QStringDecoder decoder(marked.value_or(QStringConverter::Utf8));
    QString text;
    const QRegularExpressionMatch match = declared.match(QString::fromLatin1(file.left(200)));
    if (!marked && match.hasMatch()) {
        QStringDecoder own(match.captured(2).toLatin1().constData());
        if (!own.isValid())
            return std::nullopt;
        text = own.decode(file);
    } else {
        text = decoder.decode(file);
    }
    text.replace(declared, QStringLiteral("\\1UTF-8"));
    return text;
}

struct Range {
    qsizetype start = 0;
    qsizetype end = 0;
    QString name;
};

struct Places {
    std::vector<Range> languages;
    qsizetype rootEnd = -1;  // where "</NotepadPlus>" starts
};

std::optional<Places> placesIn(const QString &text)
{
    Places places;
    QXmlStreamReader reader(text);
    int depth = 0;
    while (!reader.atEnd()) {
        const auto token = reader.readNext();
        if (token == QXmlStreamReader::StartElement) {
            if (++depth == 1 && reader.name() != root)
                return std::nullopt;
            if (depth == 2 && reader.name() == element)
                places.languages.push_back({text.lastIndexOf(QLatin1Char('<') + element, reader.characterOffset() - 1), 0, reader.attributes().value(u"name").toString().trimmed().left(UserLanguage::longestName)});
        } else if (token == QXmlStreamReader::EndElement) {
            if (depth == 2 && reader.name() == element)
                places.languages.back().end = reader.characterOffset();
            else if (depth == 1)
                places.rootEnd = text.lastIndexOf(QStringLiteral("</"), reader.characterOffset() - 1);
            --depth;
        }
    }
    return reader.hasError() || places.rootEnd < 0 ? std::nullopt : std::optional(places);
}

QByteArray encoded(const QString &text)
{
    return text.toUtf8();
}

} // namespace

bool Entry::isDark() const
{
    const std::optional<QColor> &background = looks[user_style::normal].background;
    return saysMode || (background && qGray(background->rgb()) < 128);
}

std::optional<std::vector<Entry>> read(const QByteArray &text)
{
    QXmlStreamReader reader(text);
    if (!reader.readNextStartElement() || reader.name() != root)
        return std::nullopt;
    std::vector<Entry> entries;
    bool hasLanguage = false;
    while (reader.readNextStartElement()) {
        if (reader.name() != element) {
            reader.skipCurrentElement();
            continue;
        }
        hasLanguage = true;
        if (std::optional<Entry> entry = languageIn(reader))
            entries.push_back(std::move(*entry));
    }
    return reader.hasError() || !hasLanguage ? std::nullopt : std::optional(std::move(entries));
}

QByteArray write(const UserLanguage &language, const UserLanguageLooks &looks)
{
    return encoded(QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<%1>\n    %2\n</%1>\n").arg(root, elementOf(language, looks)));
}

std::optional<QByteArray> withLanguage(const QByteArray &file, const QString &replaced, const UserLanguage &language, const UserLanguageLooks &looks)
{
    std::optional<QString> text = decoded(file);
    const std::optional<Places> places = text ? placesIn(*text) : std::nullopt;
    if (!places)
        return std::nullopt;
    QString own = elementOf(language, looks);
    if (text->contains(QStringLiteral("\r\n")))
        own.replace(QLatin1Char('\n'), QStringLiteral("\r\n"));
    const auto found = std::find_if(places->languages.begin(), places->languages.end(), [&replaced](const Range &each) { return each.name == replaced; });
    if (found != places->languages.end())
        text->replace(found->start, found->end - found->start, own);
    else
        text->insert(places->rootEnd, QStringLiteral("    ") + own + QLatin1Char('\n'));
    return encoded(*text);
}

std::optional<QByteArray> withoutLanguage(const QByteArray &file, const QString &name)
{
    std::optional<QString> text = decoded(file);
    const std::optional<Places> places = text ? placesIn(*text) : std::nullopt;
    if (!places)
        return std::nullopt;
    const auto found = std::find_if(places->languages.begin(), places->languages.end(), [&name](const Range &each) { return each.name == name; });
    if (found == places->languages.end())
        return file;
    if (places->languages.size() == 1)
        return QByteArray();
    text->remove(found->start, found->end - found->start);
    return encoded(*text);
}

} // namespace chrono_text::user_language_file
