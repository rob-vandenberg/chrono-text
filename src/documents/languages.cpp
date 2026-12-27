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


#include "documents/languages.h"

#include "settings/settings_folder.h"

#include "documents/own_words.h"

#include "search_results/result_look.h"
#include "user_languages/language_key.h"
#include "user_languages/user_languages.h"
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QXmlStreamReader>

// --- Version ------------------------------------------------------------
// languages.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Knows the languages of the user
// v0.2.93: The folder of the settings can be another one
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.72: The list of search results
// v0.1.65: Markdown, Dart, Zig and F#
// v0.1.64: The name of a language as the program shows it
// v0.1.63: The user's own keywords and extensions
// v0.1.57: The extensions of a language, the own ones of the theme too
// v0.1.43: The indentation langs.xml gives a language
// v0.0.22: The user's own extensions come first
// v0.0.20: The keyword lists
// v0.0.16: Initial release

namespace chrono_text::languages {

namespace {

constexpr int firstLineLength = 40;

// The files without an extension that are known by their name, in lower case.
const std::vector<std::pair<QString, QString>> &knownNames()
{
    static const std::vector<std::pair<QString, QString>> names{
        {QStringLiteral("makefile"), QStringLiteral("makefile")}, {QStringLiteral("gnumakefile"), QStringLiteral("makefile")},
        {QStringLiteral("cmakelists.txt"), QStringLiteral("cmake")},
        {QStringLiteral("sconstruct"), QStringLiteral("python")}, {QStringLiteral("sconscript"), QStringLiteral("python")},
        {QStringLiteral("wscript"), QStringLiteral("python")},
        {QStringLiteral("rakefile"), QStringLiteral("ruby")}, {QStringLiteral("vagrantfile"), QStringLiteral("ruby")},
        {QStringLiteral("crontab"), QStringLiteral("bash")}, {QStringLiteral("pkgbuild"), QStringLiteral("bash")},
        {QStringLiteral("apkbuild"), QStringLiteral("bash")},
    };
    return names;
}

QString byFirstLine(const QByteArray &text)
{
    QByteArray rest = text.startsWith("\xEF\xBB\xBF") ? text.mid(3) : text;
    qsizetype start = 0;
    while (start < rest.size() && (rest[start] == ' ' || rest[start] == '\t' || rest[start] == '\r' || rest[start] == '\n'))
        ++start;
    qsizetype end = start;
    while (end < rest.size() && end - start < firstLineLength && rest[end] != '\r' && rest[end] != '\n')
        ++end;
    const QByteArray line = rest.mid(start, end - start);
    if (line.startsWith("#!")) {
        if (line.contains("sh"))
            return QStringLiteral("bash");
        for (const auto &[word, language] : {std::pair{"python", "python"}, {"perl", "perl"}, {"php", "php"}, {"ruby", "ruby"},
                                             {"node", "javascript.js"}}) {
            if (line.contains(word))
                return QString::fromLatin1(language);
        }
        return normal;
    }
    const QByteArray lower = line.toLower();
    if (lower.startsWith("<?xml"))
        return QStringLiteral("xml");
    if (lower.startsWith("<?php"))
        return QStringLiteral("php");
    if (lower.startsWith("<html") || lower.startsWith("<!doctype html"))
        return QStringLiteral("html");
    if (lower.startsWith("<?"))
        return QStringLiteral("php");
    return normal;
}

} // namespace

const std::vector<LanguageInfo> &all()
{
    static const std::vector<LanguageInfo> table{
        {QT_TRANSLATE_NOOP("Menu", "None (Normal Text)"), QStringLiteral("normal"), QT_TRANSLATE_NOOP("StatusBar", "Normal text file")},
        {QT_TRANSLATE_NOOP("Menu", "ActionScript"), QStringLiteral("actionscript"), QT_TRANSLATE_NOOP("StatusBar", "Flash ActionScript file")},
        {QT_TRANSLATE_NOOP("Menu", "Ada"), QStringLiteral("ada"), QT_TRANSLATE_NOOP("StatusBar", "Ada file")},
        {QT_TRANSLATE_NOOP("Menu", "ASN.1"), QStringLiteral("asn1"), QT_TRANSLATE_NOOP("StatusBar", "Abstract Syntax Notation One file")},
        {QT_TRANSLATE_NOOP("Menu", "ASP"), QStringLiteral("asp"), QT_TRANSLATE_NOOP("StatusBar", "Active Server Pages script file")},
        {QT_TRANSLATE_NOOP("Menu", "Assembly"), QStringLiteral("asm"), QT_TRANSLATE_NOOP("StatusBar", "Assembly language source file")},
        {QT_TRANSLATE_NOOP("Menu", "AutoIt"), QStringLiteral("autoit"), QT_TRANSLATE_NOOP("StatusBar", "AutoIt")},
        {QT_TRANSLATE_NOOP("Menu", "AviSynth"), QStringLiteral("avs"), QT_TRANSLATE_NOOP("StatusBar", "AviSynth scripts files")},
        {QT_TRANSLATE_NOOP("Menu", "BaanC"), QStringLiteral("baanc"), QT_TRANSLATE_NOOP("StatusBar", "BaanC File")},
        {QT_TRANSLATE_NOOP("Menu", "Batch"), QStringLiteral("batch"), QT_TRANSLATE_NOOP("StatusBar", "Batch file")},
        {QT_TRANSLATE_NOOP("Menu", "Blitzbasic"), QStringLiteral("blitzbasic"), QT_TRANSLATE_NOOP("StatusBar", "BlitzBasic file")},
        {QT_TRANSLATE_NOOP("Menu", "C"), QStringLiteral("c"), QT_TRANSLATE_NOOP("StatusBar", "C source file")},
        {QT_TRANSLATE_NOOP("Menu", "C#"), QStringLiteral("cs"), QT_TRANSLATE_NOOP("StatusBar", "C# source file")},
        {QT_TRANSLATE_NOOP("Menu", "C++"), QStringLiteral("cpp"), QT_TRANSLATE_NOOP("StatusBar", "C++ source file")},
        {QT_TRANSLATE_NOOP("Menu", "Caml"), QStringLiteral("caml"), QT_TRANSLATE_NOOP("StatusBar", "Categorical Abstract Machine Language")},
        {QT_TRANSLATE_NOOP("Menu", "CMake"), QStringLiteral("cmake"), QT_TRANSLATE_NOOP("StatusBar", "CMake file")},
        {QT_TRANSLATE_NOOP("Menu", "COBOL"), QStringLiteral("cobol"), QT_TRANSLATE_NOOP("StatusBar", "COmmon Business Oriented Language")},
        {QT_TRANSLATE_NOOP("Menu", "CSound"), QStringLiteral("csound"), QT_TRANSLATE_NOOP("StatusBar", "Csound file")},
        {QT_TRANSLATE_NOOP("Menu", "CoffeeScript"), QStringLiteral("coffeescript"), QT_TRANSLATE_NOOP("StatusBar", "CoffeeScript file")},
        {QT_TRANSLATE_NOOP("Menu", "CSS"), QStringLiteral("css"), QT_TRANSLATE_NOOP("StatusBar", "Cascade Style Sheets File")},
        {QT_TRANSLATE_NOOP("Menu", "D"), QStringLiteral("d"), QT_TRANSLATE_NOOP("StatusBar", "D programming language")},
        {QT_TRANSLATE_NOOP("Menu", "Dart"), QStringLiteral("dart"), QT_TRANSLATE_NOOP("StatusBar", "Dart source file")},
        {QT_TRANSLATE_NOOP("Menu", "Diff"), QStringLiteral("diff"), QT_TRANSLATE_NOOP("StatusBar", "Diff file")},
        {QT_TRANSLATE_NOOP("Menu", "Erlang"), QStringLiteral("erlang"), QT_TRANSLATE_NOOP("StatusBar", "Erlang file")},
        {QT_TRANSLATE_NOOP("Menu", "ErrorList"), QStringLiteral("errorlist"), QT_TRANSLATE_NOOP("StatusBar", "ErrorList file")},
        {QT_TRANSLATE_NOOP("Menu", "Escape Sequence (ANSI)"), QStringLiteral("escseq"), QT_TRANSLATE_NOOP("StatusBar", "Escape Sequence (ANSI) file")},
        {QT_TRANSLATE_NOOP("Menu", "ESCRIPT"), QStringLiteral("escript"), QT_TRANSLATE_NOOP("StatusBar", "ESCRIPT file")},
        {QT_TRANSLATE_NOOP("Menu", "F#"), QStringLiteral("fsharp"), QT_TRANSLATE_NOOP("StatusBar", "F# source file")},
        {QT_TRANSLATE_NOOP("Menu", "Forth"), QStringLiteral("forth"), QT_TRANSLATE_NOOP("StatusBar", "Forth file")},
        {QT_TRANSLATE_NOOP("Menu", "Fortran (free form)"), QStringLiteral("fortran"), QT_TRANSLATE_NOOP("StatusBar", "Fortran free form source file")},
        {QT_TRANSLATE_NOOP("Menu", "Fortran (fixed form)"), QStringLiteral("fortran77"), QT_TRANSLATE_NOOP("StatusBar", "Fortran fixed form source file")},
        {QT_TRANSLATE_NOOP("Menu", "Freebasic"), QStringLiteral("freebasic"), QT_TRANSLATE_NOOP("StatusBar", "FreeBasic file")},
        {QT_TRANSLATE_NOOP("Menu", "GDScript"), QStringLiteral("gdscript"), QT_TRANSLATE_NOOP("StatusBar", "GDScript file")},
        {QT_TRANSLATE_NOOP("Menu", "Go"), QStringLiteral("go"), QT_TRANSLATE_NOOP("StatusBar", "Go source file")},
        {QT_TRANSLATE_NOOP("Menu", "Gui4Cli"), QStringLiteral("gui4cli"), QT_TRANSLATE_NOOP("StatusBar", "Gui4Cli file")},
        {QT_TRANSLATE_NOOP("Menu", "Haskell"), QStringLiteral("haskell"), QT_TRANSLATE_NOOP("StatusBar", "Haskell")},
        {QT_TRANSLATE_NOOP("Menu", "Hollywood"), QStringLiteral("hollywood"), QT_TRANSLATE_NOOP("StatusBar", "Hollywood script")},
        {QT_TRANSLATE_NOOP("Menu", "HTML"), QStringLiteral("html"), QT_TRANSLATE_NOOP("StatusBar", "Hyper Text Markup Language file")},
        {QT_TRANSLATE_NOOP("Menu", "INI file"), QStringLiteral("ini"), QT_TRANSLATE_NOOP("StatusBar", "MS ini file")},
        {QT_TRANSLATE_NOOP("Menu", "Inno Setup"), QStringLiteral("inno"), QT_TRANSLATE_NOOP("StatusBar", "Inno Setup script")},
        {QT_TRANSLATE_NOOP("Menu", "Intel HEX"), QStringLiteral("ihex"), QT_TRANSLATE_NOOP("StatusBar", "Intel HEX binary data")},
        {QT_TRANSLATE_NOOP("Menu", "Java"), QStringLiteral("java"), QT_TRANSLATE_NOOP("StatusBar", "Java source file")},
        {QT_TRANSLATE_NOOP("Menu", "JavaScript"), QStringLiteral("javascript.js"), QT_TRANSLATE_NOOP("StatusBar", "JavaScript file")},
        {QT_TRANSLATE_NOOP("Menu", "JSON"), QStringLiteral("json"), QT_TRANSLATE_NOOP("StatusBar", "JSON file")},
        {QT_TRANSLATE_NOOP("Menu", "JSON5"), QStringLiteral("json5"), QT_TRANSLATE_NOOP("StatusBar", "JSON5 file")},
        {QT_TRANSLATE_NOOP("Menu", "JSP"), QStringLiteral("jsp"), QT_TRANSLATE_NOOP("StatusBar", "JavaServer Pages script file")},
        {QT_TRANSLATE_NOOP("Menu", "KIXtart"), QStringLiteral("kix"), QT_TRANSLATE_NOOP("StatusBar", "KiXtart file")},
        {QT_TRANSLATE_NOOP("Menu", "LaTeX"), QStringLiteral("latex"), QT_TRANSLATE_NOOP("StatusBar", "LaTeX file")},
        {QT_TRANSLATE_NOOP("Menu", "LISP"), QStringLiteral("lisp"), QT_TRANSLATE_NOOP("StatusBar", "List Processing language file")},
        {QT_TRANSLATE_NOOP("Menu", "Lua"), QStringLiteral("lua"), QT_TRANSLATE_NOOP("StatusBar", "Lua source File")},
        {QT_TRANSLATE_NOOP("Menu", "Makefile"), QStringLiteral("makefile"), QT_TRANSLATE_NOOP("StatusBar", "Makefile")},
        {QT_TRANSLATE_NOOP("Menu", "Markdown"), QStringLiteral("markdown"), QT_TRANSLATE_NOOP("StatusBar", "Markdown file")},
        {QT_TRANSLATE_NOOP("Menu", "Matlab"), QStringLiteral("matlab"), QT_TRANSLATE_NOOP("StatusBar", "MATrix LABoratory")},
        {QT_TRANSLATE_NOOP("Menu", "Microsoft Transact-SQL"), QStringLiteral("mssql"), QT_TRANSLATE_NOOP("StatusBar", "Microsoft Transact-SQL (SQL Server) file")},
        {QT_TRANSLATE_NOOP("Menu", "MMIXAL"), QStringLiteral("mmixal"), QT_TRANSLATE_NOOP("StatusBar", "MMIXAL file")},
        {QT_TRANSLATE_NOOP("Menu", "MS-DOS Style"), QStringLiteral("nfo"), QT_TRANSLATE_NOOP("StatusBar", "MSDOS Style/ASCII Art")},
        {QT_TRANSLATE_NOOP("Menu", "Nim"), QStringLiteral("nim"), QT_TRANSLATE_NOOP("StatusBar", "Nim file")},
        {QT_TRANSLATE_NOOP("Menu", "Nncrontab"), QStringLiteral("nncrontab"), QT_TRANSLATE_NOOP("StatusBar", "extended crontab file")},
        {QT_TRANSLATE_NOOP("Menu", "NSIS"), QStringLiteral("nsis"), QT_TRANSLATE_NOOP("StatusBar", "Nullsoft Scriptable Install System script file")},
        {QT_TRANSLATE_NOOP("Menu", "Objective-C"), QStringLiteral("objc"), QT_TRANSLATE_NOOP("StatusBar", "Objective-C source file")},
        {QT_TRANSLATE_NOOP("Menu", "OScript"), QStringLiteral("oscript"), QT_TRANSLATE_NOOP("StatusBar", "OScript source file")},
        {QT_TRANSLATE_NOOP("Menu", "Pascal"), QStringLiteral("pascal"), QT_TRANSLATE_NOOP("StatusBar", "Pascal source file")},
        {QT_TRANSLATE_NOOP("Menu", "Perl"), QStringLiteral("perl"), QT_TRANSLATE_NOOP("StatusBar", "Perl source file")},
        {QT_TRANSLATE_NOOP("Menu", "PHP"), QStringLiteral("php"), QT_TRANSLATE_NOOP("StatusBar", "PHP Hypertext Preprocessor file")},
        {QT_TRANSLATE_NOOP("Menu", "PostScript"), QStringLiteral("postscript"), QT_TRANSLATE_NOOP("StatusBar", "PostScript file")},
        {QT_TRANSLATE_NOOP("Menu", "PowerShell"), QStringLiteral("powershell"), QT_TRANSLATE_NOOP("StatusBar", "Windows PowerShell")},
        {QT_TRANSLATE_NOOP("Menu", "Properties"), QStringLiteral("props"), QT_TRANSLATE_NOOP("StatusBar", "Properties file")},
        {QT_TRANSLATE_NOOP("Menu", "Purebasic"), QStringLiteral("purebasic"), QT_TRANSLATE_NOOP("StatusBar", "PureBasic file")},
        {QT_TRANSLATE_NOOP("Menu", "Python"), QStringLiteral("python"), QT_TRANSLATE_NOOP("StatusBar", "Python file")},
        {QT_TRANSLATE_NOOP("Menu", "R"), QStringLiteral("r"), QT_TRANSLATE_NOOP("StatusBar", "R programming language")},
        {QT_TRANSLATE_NOOP("Menu", "Raku"), QStringLiteral("raku"), QT_TRANSLATE_NOOP("StatusBar", "Raku source file")},
        {QT_TRANSLATE_NOOP("Menu", "REBOL"), QStringLiteral("rebol"), QT_TRANSLATE_NOOP("StatusBar", "REBOL file")},
        {QT_TRANSLATE_NOOP("Menu", "Registry"), QStringLiteral("registry"), QT_TRANSLATE_NOOP("StatusBar", "registry file")},
        {QT_TRANSLATE_NOOP("Menu", "Resource file"), QStringLiteral("rc"), QT_TRANSLATE_NOOP("StatusBar", "Windows Resource file")},
        {QT_TRANSLATE_NOOP("Menu", "Ruby"), QStringLiteral("ruby"), QT_TRANSLATE_NOOP("StatusBar", "Ruby file")},
        {QT_TRANSLATE_NOOP("Menu", "Rust"), QStringLiteral("rust"), QT_TRANSLATE_NOOP("StatusBar", "Rust file")},
        {QT_TRANSLATE_NOOP("Menu", "SAS"), QStringLiteral("sas"), QT_TRANSLATE_NOOP("StatusBar", "SAS file")},
        {QT_TRANSLATE_NOOP("Menu", "Shell"), QStringLiteral("bash"), QT_TRANSLATE_NOOP("StatusBar", "Unix script file")},
        {QT_TRANSLATE_NOOP("Menu", "Scheme"), QStringLiteral("scheme"), QT_TRANSLATE_NOOP("StatusBar", "Scheme file")},
        {QT_TRANSLATE_NOOP("Menu", "Smalltalk"), QStringLiteral("smalltalk"), QT_TRANSLATE_NOOP("StatusBar", "Smalltalk file")},
        {QT_TRANSLATE_NOOP("Menu", "Spice"), QStringLiteral("spice"), QT_TRANSLATE_NOOP("StatusBar", "spice file")},
        {QT_TRANSLATE_NOOP("Menu", "SQL"), QStringLiteral("sql"), QT_TRANSLATE_NOOP("StatusBar", "Structured Query Language file")},
        {QT_TRANSLATE_NOOP("Menu", "Structured Text"), QStringLiteral("fcST"), QT_TRANSLATE_NOOP("StatusBar", "IEC 61131-3 Structured Text file")},
        {QT_TRANSLATE_NOOP("Menu", "Swift"), QStringLiteral("swift"), QT_TRANSLATE_NOOP("StatusBar", "Swift file")},
        {QT_TRANSLATE_NOOP("Menu", "S-Record"), QStringLiteral("srec"), QT_TRANSLATE_NOOP("StatusBar", "Motorola S-Record binary data")},
        {QT_TRANSLATE_NOOP("Menu", "TCL"), QStringLiteral("tcl"), QT_TRANSLATE_NOOP("StatusBar", "Tool Command Language file")},
        {QT_TRANSLATE_NOOP("Menu", "Tektronix extended HEX"), QStringLiteral("tehex"), QT_TRANSLATE_NOOP("StatusBar", "Tektronix extended HEX binary data")},
        {QT_TRANSLATE_NOOP("Menu", "TeX"), QStringLiteral("tex"), QT_TRANSLATE_NOOP("StatusBar", "TeX file")},
        {QT_TRANSLATE_NOOP("Menu", "TOML"), QStringLiteral("toml"), QT_TRANSLATE_NOOP("StatusBar", "Tom's Obvious Minimal Language file")},
        {QT_TRANSLATE_NOOP("Menu", "txt2tags"), QStringLiteral("txt2tags"), QT_TRANSLATE_NOOP("StatusBar", "txt2tags file")},
        {QT_TRANSLATE_NOOP("Menu", "TypeScript"), QStringLiteral("typescript"), QT_TRANSLATE_NOOP("StatusBar", "TypeScript file")},
        {QT_TRANSLATE_NOOP("Menu", "Visual Basic"), QStringLiteral("vb"), QT_TRANSLATE_NOOP("StatusBar", "Visual Basic file")},
        {QT_TRANSLATE_NOOP("Menu", "Visual Prolog"), QStringLiteral("visualprolog"), QT_TRANSLATE_NOOP("StatusBar", "Visual Prolog file")},
        {QT_TRANSLATE_NOOP("Menu", "VHDL"), QStringLiteral("vhdl"), QT_TRANSLATE_NOOP("StatusBar", "VHSIC Hardware Description Language file")},
        {QT_TRANSLATE_NOOP("Menu", "Verilog"), QStringLiteral("verilog"), QT_TRANSLATE_NOOP("StatusBar", "Verilog file")},
        {QT_TRANSLATE_NOOP("Menu", "XML"), QStringLiteral("xml"), QT_TRANSLATE_NOOP("StatusBar", "eXtensible Markup Language file")},
        {QT_TRANSLATE_NOOP("Menu", "YAML"), QStringLiteral("yaml"), QT_TRANSLATE_NOOP("StatusBar", "YAML Ain't Markup Language")},
        {QT_TRANSLATE_NOOP("Menu", "Zig"), QStringLiteral("zig"), QT_TRANSLATE_NOOP("StatusBar", "Zig source file")},
    };
    return table;
}

bool exists(const QString &name)
{
    return user_language_key::isOne(name) ? UserLanguages::instance().find(name) != nullptr : find(name) != nullptr;
}

const LanguageInfo *find(const QString &name)
{
    for (const LanguageInfo &language : all()) {
        if (language.name == name)
            return &language;
    }
    return nullptr;
}

QString shownName(const QString &name)
{
    if (name == QLatin1String("javascript"))
        return QCoreApplication::translate("Menu", "JavaScript (embedded)");
    if (name == result_look::language)
        return QCoreApplication::translate("ThemeEditor", "Search results");
    if (name == user_language_key::scratch)
        return QCoreApplication::translate("Menu", "User-Defined");
    if (user_language_key::isOne(name))
        return user_language_key::nameIn(name);
    const LanguageInfo *language = find(name);
    return language == nullptr ? name : QCoreApplication::translate("Menu", language->menuText);
}

QString longName(const QString &name)
{
    if (name == user_language_key::scratch)
        return QCoreApplication::translate("StatusBar", "User Defined language file");
    if (user_language_key::isOne(name))
        return QCoreApplication::translate("StatusBar", "User Defined language file - %1").arg(user_language_key::nameIn(name));
    const LanguageInfo *language = find(name);
    return QCoreApplication::translate("StatusBar", (language == nullptr ? all().front() : *language).longName);
}

std::vector<Extensions> readExtensions(const QString &file)
{
    std::vector<Extensions> result;
    QFile input(file);
    if (!input.open(QIODevice::ReadOnly))
        return result;
    QXmlStreamReader reader(&input);
    bool inLanguage = false;
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isEndElement() && reader.name() == QStringLiteral("Language"))
            inLanguage = false;
        if (!reader.isStartElement())
            continue;
        if (reader.name() == QStringLiteral("Language")) {
            const QString name = reader.attributes().value(QStringLiteral("name")).toString();
            const QString extensions = reader.attributes().value(QStringLiteral("ext")).toString().toLower();
            inLanguage = !name.isEmpty();
            if (inLanguage) {
                result.push_back({name, extensions.split(QLatin1Char(' '), Qt::SkipEmptyParts), {}});
                bool isNumber = false;
                const int tabSettings = reader.attributes().value(QStringLiteral("tabSettings")).toInt(&isNumber);
                if (isNumber)
                    result.back().tabSettings = tabSettings;
                const auto sign = [&reader](const char *attribute) { return reader.attributes().value(QLatin1String(attribute)).toString().trimmed(); };
                result.back().comments = {sign("commentLine"), sign("commentStart"), sign("commentEnd")};
            }
        } else if (reader.name() == QStringLiteral("Keywords") && inLanguage) {
            const QString list = reader.attributes().value(QStringLiteral("name")).toString();
            result.back().keywords[list] = reader.readElementText().simplified();
        }
    }
    if (reader.hasError())
        return {};
    return result;
}

const std::vector<Extensions> &extensionsFromFile()
{
    static const std::vector<Extensions> extensions = [] {
        const QString own = settings_folder::folder() + QStringLiteral("langs.xml");
        std::vector<Extensions> read = QFileInfo::exists(own) ? readExtensions(own) : std::vector<Extensions>();
        if (read.empty())
            read = readExtensions(QStringLiteral(":/data/langs.xml"));
        for (Extensions &more : readExtensions(QStringLiteral(":/data/more_langs.xml"))) {
            if (std::none_of(read.begin(), read.end(), [&more](const Extensions &each) { return each.name == more.name; }))
                read.push_back(std::move(more));
        }
        return read;
    }();
    return extensions;
}

QString keywords(const QString &language, const QString &list)
{
    for (const Extensions &entry : extensionsFromFile()) {
        if (entry.name == language) {
            const auto found = entry.keywords.find(list);
            return found == entry.keywords.end() ? QString() : found->second;
        }
    }
    return QString();
}

std::vector<Extensions> &ownExtensions()
{
    static std::vector<Extensions> extensions;
    return extensions;
}

void setOwnExtensions(std::vector<Extensions> extensions)
{
    ownExtensions() = std::move(extensions);
}

CommentSigns commentsOf(const QString &language)
{
    if (user_language_key::isOne(language))
        return UserLanguages::instance().commentsOf(language);
    for (const Extensions &each : extensionsFromFile()) {
        if (each.name == language)
            return each.comments;
    }
    return {};
}

QStringList extensionsOf(const QString &name)
{
    if (user_language_key::isOne(name))
        return UserLanguages::instance().extensionsOf(name);
    static const QRegularExpression unusable(QStringLiteral("[\\s;()*?\\[\\]/]"));  // would be no extension in a file dialog
    QStringList all;
    for (const std::vector<Extensions> &source : {extensionsFromFile(), ownExtensions()}) {
        for (const Extensions &language : source) {
            if (language.name == name)
                all += language.extensions;
        }
    }
    all += own_words::extensionsOf(own_words::extensionsInUse(), name);
    all.removeDuplicates();
    all.removeIf([](const QString &extension) { return extension.isEmpty() || extension.contains(unusable); });
    return all;
}

QString recognise(const QString &path, const QByteArray &text)
{
    const QFileInfo info(path);
    const QString suffix = info.suffix().toLower();
    // Step 1: the user's own extensions decide, those of the settings before those in the theme (02b section 3.1).
    if (const QString own = own_words::languageOf(own_words::extensionsInUse(), suffix); !suffix.isEmpty() && find(own) != nullptr)
        return own;
    for (const Extensions &language : ownExtensions()) {
        if (!suffix.isEmpty() && language.extensions.contains(suffix) && find(language.name) != nullptr)
            return language.name;
    }
    // Then the languages that the user made.
    if (const QString ofUser = UserLanguages::instance().recognise(info.fileName()); !ofUser.isEmpty())
        return ofUser;
    if (!suffix.isEmpty()) {
        const auto &extensions = extensionsFromFile();
        // From the last language to the first: when two share an extension, the later one wins.
        for (auto language = extensions.rbegin(); language != extensions.rend(); ++language) {
            if (language->extensions.contains(suffix)) {
                if (language->name != normal)
                    return language->name;
                break;
            }
        }
    }
    const QString fileName = info.fileName().toLower();
    for (const auto &[known, language] : knownNames()) {
        if (fileName == known)
            return language;
    }
    return byFirstLine(text);
}

} // namespace chrono_text::languages
