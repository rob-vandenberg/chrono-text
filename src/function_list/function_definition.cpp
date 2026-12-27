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

#include "function_list/function_definition.h"

#include "settings/settings_folder.h"

#include "function_list/function_finder.h"
#include "user_languages/language_key.h"
#include <QFile>
#include <QStandardPaths>
#include <QXmlStreamReader>

#include <array>

// --- Version ------------------------------------------------------------
// function_definition.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: A definition for a language of the user
// v0.2.93: The folder of the settings can be another one
// v0.2.86: Initial release

namespace chrono_text {

namespace {

constexpr qint64 largestFile = 4'000'000;  // bytes; ours are under 20,000

// The expressions stand in attributes over many lines, with comments behind #. A reader of XML turns the line breaks in an attribute
// into blanks, after which everything behind the first # is comment: so they are written here as characters that it keeps.
QByteArray withLineBreaks(const QByteArray &file)
{
    QByteArray kept;
    kept.reserve(file.size() + file.size() / 8);
    char quote = 0;
    bool isInTag = false;
    for (qsizetype at = 0; at < file.size(); ++at) {
        const char sign = file[at];
        if (!isInTag && file.sliced(at).startsWith("<!--")) {
            const qsizetype end = file.indexOf("-->", at + 4);
            kept += file.sliced(at, (end < 0 ? file.size() : end + 3) - at);
            at = end < 0 ? file.size() : end + 2;
            continue;
        }
        if (quote != 0) {
            if (sign == '\n')
                kept += "&#10;";
            else if (sign == '\t')
                kept += "&#9;";
            else if (sign != '\r')
                kept += sign;
            if (sign == quote)
                quote = 0;
            continue;
        }
        if (sign == '<')
            isInTag = true;
        else if (sign == '>')
            isInTag = false;
        else if (isInTag && (sign == '"' || sign == '\''))
            quote = sign;
        kept += sign;
    }
    return kept;
}

QStringList readNames(QXmlStreamReader &xml)
{
    QStringList names;
    while (xml.readNextStartElement()) {
        if (xml.name() == u"nameExpr" || xml.name() == u"funcNameExpr")
            names += xml.attributes().value(u"expr").toString();
        xml.skipCurrentElement();
    }
    return names;
}

FunctionDefinition::Function readFunction(QXmlStreamReader &xml)
{
    FunctionDefinition::Function function;
    function.expression = xml.attributes().value(u"mainExpr").toString();
    while (xml.readNextStartElement()) {
        if (xml.name() == u"functionName")
            function.names = readNames(xml);
        else if (xml.name() == u"className")
            function.classNames = readNames(xml);
        else
            xml.skipCurrentElement();
    }
    return function;
}

FunctionDefinition::Class readClass(QXmlStreamReader &xml)
{
    const QXmlStreamAttributes attributes = xml.attributes();
    FunctionDefinition::Class found;
    found.expression = attributes.value(u"mainExpr").toString();
    found.opening = attributes.value(u"openSymbole").toString();
    found.closing = attributes.value(u"closeSymbole").toString();
    while (xml.readNextStartElement()) {
        if (xml.name() == u"className")
            found.names = readNames(xml);
        else if (xml.name() == u"function")
            found.function = readFunction(xml);
        else
            xml.skipCurrentElement();
    }
    return found;
}

QByteArray contentOf(const QString &path)
{
    QFile file(path);
    return file.size() <= largestFile && file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QString shippedFolder()
{
    return QStringLiteral(":/data/functionList/");
}

// The languages by the number that overrideMap.xml has for them, from 1 on; empty for a number that isn't used.
QString languageOfNumber(int number)
{
    constexpr std::array names{"", "php", "c", "cpp", "cs", "objc", "java", "rc", "html", "xml", "makefile", "pascal", "batch", "ini", "", "", "asp", "sql", "vb", "",
                               "css", "perl", "python", "lua", "tex", "fortran", "bash", "actionscript", "nsis", "tcl", "lisp", "scheme", "asm", "diff", "props", "postscript",
                               "ruby", "smalltalk", "vhdl", "kix", "autoit", "caml", "ada", "verilog", "matlab", "haskell", "inno", "", "cmake", "yaml", "cobol", "gui4cli", "d",
                               "powershell", "r", "jsp", "coffeescript", "json", "javascript.js", "fortran77", "baanc", "srec", "ihex", "tehex", "swift", "asn1", "avs", "blitzbasic",
                               "purebasic", "freebasic", "csound", "erlang", "escript", "forth", "latex", "mmixal", "nim", "nncrontab", "oscript", "rebol", "registry", "rust", "spice",
                               "txt2tags", "visualprolog", "typescript", "", "mssql", "gdscript", "hollywood", "go", "raku", "toml", "sas"};
    return number > 0 && number < static_cast<int>(names.size()) ? QString::fromLatin1(names.at(static_cast<std::size_t>(number))) : QString();
}

// The file that a map has for this language; empty when it has none.
QString fileInMap(const QByteArray &map, const QString &language)
{
    QXmlStreamReader xml(map);
    while (!xml.atEnd()) {
        if (xml.readNext() != QXmlStreamReader::StartElement || xml.name() != u"association")
            continue;
        const QXmlStreamAttributes attributes = xml.attributes();
        const QString file = attributes.value(u"id").toString().trimmed();
        // Only a file in the same folder.
        if (file.isEmpty() || file.contains(u'/'))
            continue;
        const bool isIt = user_language_key::isOne(language) ? attributes.value(u"userDefinedLangName") == user_language_key::nameIn(language)
                                                             : languageOfNumber(attributes.value(u"langID").toInt()) == language;
        if (isIt)
            return file;
    }
    return {};
}

// Nothing when it is damaged, or when an expression in it is wrong.
std::optional<FunctionDefinition> usable(const QString &path)
{
    const auto definition = FunctionDefinition::read(contentOf(path));
    return definition.has_value() && FunctionFinder(*definition).isValid() ? definition : std::nullopt;
}

} // namespace

std::optional<FunctionDefinition> FunctionDefinition::read(const QByteArray &file)
{
    QXmlStreamReader xml(withLineBreaks(file));
    while (!xml.atEnd() && !(xml.readNext() == QXmlStreamReader::StartElement && xml.name() == u"parser")) {
    }
    if (xml.atEnd())
        return std::nullopt;
    FunctionDefinition definition;
    definition.comment = xml.attributes().value(u"commentExpr").toString();
    while (xml.readNextStartElement()) {
        if (xml.name() == u"function")
            definition.function = readFunction(xml);
        else if (xml.name() == u"classRange")
            definition.classes = readClass(xml);
        else
            xml.skipCurrentElement();
    }
    const bool saysSomething = (definition.function.has_value() && !definition.function->expression.isEmpty())
        || (definition.classes.has_value() && !definition.classes->expression.isEmpty());
    return xml.hasError() || !saysSomething ? std::nullopt : std::optional(definition);
}

QString FunctionDefinition::ownFolder()
{
    return settings_folder::folder() + QStringLiteral("functionList/");
}

std::optional<FunctionDefinition> FunctionDefinition::ofLanguage(const QString &language)
{
    // The one inside HTML has no file of its own.
    const QString name = language == QLatin1String("javascript") ? QStringLiteral("javascript.js") : language;
    const bool isOfUser = user_language_key::isOne(language);
    if (name.isEmpty() || name == user_language_key::scratch || (!isOfUser && name.contains(u'/')))
        return std::nullopt;
    const std::array folders{ownFolder(), shippedFolder()};
    for (const QString &mapFolder : folders) {
        const QString file = fileInMap(contentOf(mapFolder + QStringLiteral("overrideMap.xml")), name);
        if (file.isEmpty())
            continue;
        for (const QString &folder : folders) {
            if (const auto definition = usable(folder + file))
                return definition;
        }
    }
    // One of the user has it only in a map: its name can be that of a language of the program.
    for (const QString &folder : folders) {
        if (const auto definition = isOfUser ? std::nullopt : usable(folder + name + QStringLiteral(".xml")))
            return definition;
    }
    return std::nullopt;
}

} // namespace chrono_text
