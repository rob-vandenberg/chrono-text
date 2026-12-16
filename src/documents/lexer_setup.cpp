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


#include "documents/lexer_setup.h"

#include <SciLexer.h>

#include <QStringList>

#include <algorithm>
#include <map>

// --- Version ------------------------------------------------------------
// lexer_setup.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Every language that can fold folds
// v0.1.65: Markdown, Dart, Zig and F#
// v0.1.64: HTML, PHP, ASP and JSP have the styles and keywords of one another and of the JavaScript inside them
// v0.0.20: Initial release

namespace chrono_text {

namespace {

// The Lexilla lexer of every language that is coloured (02b section 4; Objective-C on cpp, decision of Q-F).
const std::map<QString, QString> &lexers()
{
    static const std::map<QString, QString> table{
        {"actionscript", "cpp"}, {"ada", "ada"}, {"asn1", "asn1"}, {"asp", "hypertext"}, {"asm", "asm"}, {"autoit", "au3"},
        {"avs", "avs"}, {"baanc", "baan"}, {"batch", "batch"}, {"blitzbasic", "blitzbasic"}, {"c", "cpp"}, {"cs", "cpp"},
        {"cpp", "cpp"}, {"caml", "caml"}, {"cmake", "cmake"}, {"cobol", "COBOL"}, {"csound", "csound"},
        {"coffeescript", "coffeescript"}, {"css", "css"}, {"d", "d"}, {"dart", "dart"}, {"diff", "diff"}, {"erlang", "erlang"},
        {"errorlist", "errorlist"}, {"escseq", "escseq"}, {"escript", "escript"}, {"forth", "forth"}, {"fsharp", "fsharp"},
        {"fortran", "fortran"}, {"fortran77", "f77"}, {"freebasic", "freebasic"}, {"gdscript", "gdscript"}, {"go", "cpp"},
        {"gui4cli", "gui4cli"}, {"haskell", "haskell"}, {"hollywood", "hollywood"}, {"html", "hypertext"}, {"ini", "props"},
        {"inno", "inno"}, {"ihex", "ihex"}, {"java", "cpp"}, {"javascript", "hypertext"}, {"javascript.js", "cpp"}, {"json", "json"}, {"json5", "json"},
        {"jsp", "hypertext"}, {"kix", "kix"}, {"latex", "latex"}, {"lisp", "lisp"}, {"lua", "lua"}, {"makefile", "makefile"},
        {"markdown", "markdown"}, {"matlab", "matlab"}, {"mssql", "mssql"}, {"mmixal", "mmixal"}, {"nim", "nimrod"}, {"nncrontab", "nncrontab"},
        {"nsis", "nsis"}, {"objc", "cpp"}, {"oscript", "oscript"}, {"pascal", "pascal"}, {"perl", "perl"},
        {"php", "hypertext"}, {"postscript", "ps"}, {"powershell", "powershell"}, {"props", "props"},
        {"purebasic", "purebasic"}, {"python", "python"}, {"r", "r"}, {"raku", "raku"}, {"rebol", "rebol"},
        {"registry", "registry"}, {"rc", "cpp"}, {"ruby", "ruby"}, {"rust", "rust"}, {"sas", "sas"}, {"bash", "bash"},
        {"scheme", "lisp"}, {"smalltalk", "smalltalk"}, {"spice", "spice"}, {"sql", "sql"}, {"fcST", "fcST"},
        {"swift", "cpp"}, {"srec", "srec"}, {"tcl", "tcl"}, {"tehex", "tehex"}, {"tex", "tex"}, {"toml", "toml"},
        {"txt2tags", "txt2tags"}, {"typescript", "cpp"}, {"vb", "vb"}, {"visualprolog", "visualprolog"}, {"vhdl", "vhdl"},
        {"verilog", "verilog"}, {"xml", "xml"}, {"yaml", "yaml"}, {"zig", "zig"},
    };
    return table;
}

// The general rule (02b section 5.1): instre1 to list 0, instre2 to 1, typeN to N + 1; each language its first lists.
int listsSent(const QString &language)
{
    static const std::map<QString, int> counts{
        {"ada", 1}, {"batch", 1}, {"haskell", 1}, {"matlab", 1}, {"nim", 1}, {"pascal", 1}, {"perl", 1}, {"ruby", 1},
        {"smalltalk", 1}, {"toml", 1}, {"vb", 1}, {"yaml", 1},
        {"gdscript", 2}, {"lisp", 2}, {"python", 2}, {"scheme", 2}, {"verilog", 2},
        {"caml", 3}, {"cmake", 3}, {"cobol", 3}, {"csound", 3}, {"escript", 3}, {"fortran", 3}, {"fortran77", 3},
        {"kix", 3}, {"mmixal", 3}, {"nncrontab", 3}, {"r", 3}, {"spice", 3},
        {"asn1", 4}, {"dart", 4}, {"zig", 4}, {"blitzbasic", 4}, {"coffeescript", 4}, {"freebasic", 4}, {"hollywood", 4}, {"nsis", 4},
        {"postscript", 4}, {"purebasic", 4}, {"sas", 4}, {"visualprolog", 4},
        {"fsharp", 5}, {"gui4cli", 5},
        {"avs", 6}, {"erlang", 6}, {"forth", 6}, {"inno", 6}, {"mssql", 6}, {"oscript", 6}, {"powershell", 6}, {"fcST", 6},
        {"autoit", 7}, {"d", 7}, {"raku", 7}, {"rebol", 7}, {"rust", 7}, {"vhdl", 7},
        {"asm", 8}, {"lua", 8},
        {"baanc", 9},
    };
    const auto found = counts.find(language);
    return found == counts.end() ? 0 : found->second;
}

QString generalList(int index)
{
    return index < 2 ? QStringLiteral("instre%1").arg(index + 1) : QStringLiteral("type%1").arg(index - 1);
}

std::vector<QString> substyleLists(int first, int count)
{
    std::vector<QString> lists;
    for (int number = first; number < first + count; ++number)
        lists.push_back(QStringLiteral("substyle%1").arg(number));
    return lists;
}

const QStringList cFamily{"c", "cpp", "cs", "java", "actionscript", "rc", "swift", "go", "objc", "javascript.js", "typescript"};

} // namespace

LexerSetup lexerSetup(const QString &language)
{
    LexerSetup setup;
    const auto lexer = lexers().find(language);
    if (lexer == lexers().end())
        return setup;
    setup.lexer = lexer->second;
    const QString cpp = QStringLiteral("cpp");
    if (cFamily.contains(language)) {
        // The C family (02b section 5.2, 03 section 4.2): the C++ documentation keywords for every one of them.
        setup.keywords = {{language, "instre1", 0}, {language, "type1", 1}, {cpp, "type2", 2}};
        if (language != QStringLiteral("typescript"))
            setup.keywords.push_back({language, "instre2", 3});
        if (language != QStringLiteral("objc"))
            setup.substyles.push_back({SCE_C_IDENTIFIER, language, substyleLists(1, 8)});
        setup.properties = {{"lexer.cpp.backquoted.strings", "1"}, {"lexer.cpp.digit.separator", "_"}, {"fold", "1"},
                            {"fold.compact", "0"}, {"fold.comment", "1"}, {"fold.cpp.comment.explicit", "0"},
                            {"fold.preprocessor", "1"}, {"lexer.cpp.track.preprocessor", "0"}};
    } else if (setup.lexer == QStringLiteral("hypertext")) {
        const QString html = QStringLiteral("html");
        // ASP is written in VBScript: its own keywords and those of Visual Basic share a list.
        setup.keywords = {{html, "instre1", 0}, {"javascript", "instre1", 1}, {"asp", "instre1", 2}, {"vb", "instre1", 2},
                          {"php", "instre1", 4}, {html, "instre2", 5}};
        // In this order: the numbers of the sub-styles in the themes follow from it.
        setup.substyles = {{SCE_H_TAG, html, substyleLists(1, 4)}, {SCE_H_ATTRIBUTE, html, substyleLists(5, 4)},
                           {SCE_HJ_WORD, "javascript", substyleLists(1, 8)}, {SCE_HPHP_WORD, "php", substyleLists(1, 8)},
                           {SCE_HB_WORD, "asp", substyleLists(1, 8)}};
        setup.properties = {{"fold", "1"}, {"fold.compact", "0"}, {"fold.html", "1"}, {"fold.hypertext.comment", "1"},
                            {"asp.default.language", "2"}};
        setup.filledStyles = {SCE_HJ_DEFAULT, SCE_HPHP_DEFAULT, SCE_HPHP_COMMENT, SCE_HBA_DEFAULT};
    } else if (language == QStringLiteral("xml")) {
        setup.keywords = {{language, "instre1", 5}};
        setup.properties = {{"lexer.xml.allow.scripts", "0"}, {"fold.html", "1"}};
    } else if (language == QStringLiteral("css")) {
        setup.keywords = {{language, "instre1", 0}, {language, "instre2", 1}, {language, "type3", 4}, {language, "type5", 6}};
    } else if (language == QStringLiteral("sql")) {
        setup.keywords = {{language, "instre1", 0}, {language, "instre2", 1}, {language, "type3", 4}};
    } else if (language == QStringLiteral("tcl")) {
        setup.keywords = {{language, "instre1", 0}, {language, "type1", 1}, {language, "instre2", 2}, {language, "type2", 3},
                          {language, "type3", 4}, {language, "type4", 5}, {language, "type5", 6}, {language, "type6", 7},
                          {language, "type7", 8}};
    } else if (language == QStringLiteral("json") || language == QStringLiteral("json5")) {
        setup.keywords = {{language, "instre1", 0}, {language, "instre2", 1}};
    } else if (setup.lexer == QStringLiteral("props")) {
        setup.filledStyles = {SCE_PROPS_SECTION};
    } else if (language == QStringLiteral("bash")) {
        setup.keywords = {{language, "instre1", 0}};
        setup.substyles = {{SCE_SH_IDENTIFIER, language, substyleLists(1, 4)}, {SCE_SH_SCALAR, language, substyleLists(5, 4)}};
        setup.properties = {{"fold", "1"}, {"fold.compact", "0"}, {"fold.comment", "1"}};
    } else {
        for (int index = 0; index < listsSent(language); ++index)
            setup.keywords.push_back({language, generalList(index), index});
        // The escape sequences color the text after them; else the colors of the theme would never show.
        if (language == QStringLiteral("escseq"))
            setup.properties = {{"lexer.escseq.colour.text", "1"}};
        else if (language == QStringLiteral("errorlist"))
            setup.properties = {{"lexer.errorlist.escape.sequences", "1"}};
        else if (language == QStringLiteral("markdown"))
            setup.properties = {{"lexer.markdown.header.eolfill", "1"}};  // the whole heading, not its signs alone
        // Python, GDScript, R and Lua turn their substyle lists into sub-styles of the identifier (02b section 5.5).
        if (language == QStringLiteral("python"))
            setup.substyles = {{SCE_P_IDENTIFIER, language, substyleLists(1, 8)}};
        else if (language == QStringLiteral("gdscript"))
            setup.substyles = {{SCE_GD_IDENTIFIER, language, substyleLists(1, 8)}};
        else if (language == QStringLiteral("r"))
            setup.substyles = {{SCE_R_IDENTIFIER, language, substyleLists(1, 8)}};
        else if (language == QStringLiteral("lua"))
            setup.substyles = {{SCE_LUA_IDENTIFIER, language, substyleLists(1, 4)}};
    }
    static const QStringList withoutFolding{"ada", "batch", "errorlist", "escseq", "kix", "makefile", "markdown", "mmixal", "nncrontab", "smalltalk", "spice", "srec", "tehex", "txt2tags"};
    const bool hasFold = std::any_of(setup.properties.begin(), setup.properties.end(), [](const auto &property) { return property.first == QStringLiteral("fold"); });
    if (!hasFold && !withoutFolding.contains(setup.lexer))
        setup.properties.insert(setup.properties.end(), {{"fold", "1"}, {"fold.compact", "0"}, {"fold.comment", "1"}, {"fold.quotes.python", "1"}});
    return setup;
}

QStringList styledWith(const QString &language)
{
    if (lexerSetup(language).lexer == QStringLiteral("hypertext"))
        return {QStringLiteral("html"), QStringLiteral("javascript"), QStringLiteral("php"), QStringLiteral("asp")};
    return {language};
}

} // namespace chrono_text
