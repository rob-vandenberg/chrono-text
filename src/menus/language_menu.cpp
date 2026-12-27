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


#include "menus.h"

// --- Version ------------------------------------------------------------
// language_menu.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v0.1.65: Markdown, Dart, Zig and F#
// v0.0.16: Initial release

// The Language menu (description 02b section 1): the languages in letter submenus; the texts have no mnemonics.
const MenuDefinition &languageMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "&Language"), {
        {0, QT_TRANSLATE_NOOP("Menu", "None (Normal Text)")},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "A")},
        {1, QT_TRANSLATE_NOOP("Menu", "ActionScript")},
        {1, QT_TRANSLATE_NOOP("Menu", "Ada")},
        {1, QT_TRANSLATE_NOOP("Menu", "ASN.1")},
        {1, QT_TRANSLATE_NOOP("Menu", "ASP")},
        {1, QT_TRANSLATE_NOOP("Menu", "Assembly")},
        {1, QT_TRANSLATE_NOOP("Menu", "AutoIt")},
        {1, QT_TRANSLATE_NOOP("Menu", "AviSynth")},
        {0, QT_TRANSLATE_NOOP("Menu", "B")},
        {1, QT_TRANSLATE_NOOP("Menu", "BaanC")},
        {1, QT_TRANSLATE_NOOP("Menu", "Batch")},
        {1, QT_TRANSLATE_NOOP("Menu", "Blitzbasic")},
        {0, QT_TRANSLATE_NOOP("Menu", "C")},
        {1, QT_TRANSLATE_NOOP("Menu", "C")},
        {1, QT_TRANSLATE_NOOP("Menu", "C#")},
        {1, QT_TRANSLATE_NOOP("Menu", "C++")},
        {1, QT_TRANSLATE_NOOP("Menu", "Caml")},
        {1, QT_TRANSLATE_NOOP("Menu", "CMake")},
        {1, QT_TRANSLATE_NOOP("Menu", "COBOL")},
        {1, QT_TRANSLATE_NOOP("Menu", "CSound")},
        {1, QT_TRANSLATE_NOOP("Menu", "CoffeeScript")},
        {1, QT_TRANSLATE_NOOP("Menu", "CSS")},
        {0, QT_TRANSLATE_NOOP("Menu", "D")},
        {1, QT_TRANSLATE_NOOP("Menu", "D")},
        {1, QT_TRANSLATE_NOOP("Menu", "Dart")},
        {1, QT_TRANSLATE_NOOP("Menu", "Diff")},
        {0, QT_TRANSLATE_NOOP("Menu", "E")},
        {1, QT_TRANSLATE_NOOP("Menu", "Erlang")},
        {1, QT_TRANSLATE_NOOP("Menu", "ErrorList")},
        {1, QT_TRANSLATE_NOOP("Menu", "Escape Sequence (ANSI)")},
        {1, QT_TRANSLATE_NOOP("Menu", "ESCRIPT")},
        {0, QT_TRANSLATE_NOOP("Menu", "F")},
        {1, QT_TRANSLATE_NOOP("Menu", "F#")},
        {1, QT_TRANSLATE_NOOP("Menu", "Forth")},
        {1, QT_TRANSLATE_NOOP("Menu", "Fortran (free form)")},
        {1, QT_TRANSLATE_NOOP("Menu", "Fortran (fixed form)")},
        {1, QT_TRANSLATE_NOOP("Menu", "Freebasic")},
        {0, QT_TRANSLATE_NOOP("Menu", "G")},
        {1, QT_TRANSLATE_NOOP("Menu", "GDScript")},
        {1, QT_TRANSLATE_NOOP("Menu", "Go")},
        {1, QT_TRANSLATE_NOOP("Menu", "Gui4Cli")},
        {0, QT_TRANSLATE_NOOP("Menu", "H")},
        {1, QT_TRANSLATE_NOOP("Menu", "Haskell")},
        {1, QT_TRANSLATE_NOOP("Menu", "Hollywood")},
        {1, QT_TRANSLATE_NOOP("Menu", "HTML")},
        {0, QT_TRANSLATE_NOOP("Menu", "I")},
        {1, QT_TRANSLATE_NOOP("Menu", "INI file")},
        {1, QT_TRANSLATE_NOOP("Menu", "Inno Setup")},
        {1, QT_TRANSLATE_NOOP("Menu", "Intel HEX")},
        {0, QT_TRANSLATE_NOOP("Menu", "J")},
        {1, QT_TRANSLATE_NOOP("Menu", "Java")},
        {1, QT_TRANSLATE_NOOP("Menu", "JavaScript")},
        {1, QT_TRANSLATE_NOOP("Menu", "JSON")},
        {1, QT_TRANSLATE_NOOP("Menu", "JSON5")},
        {1, QT_TRANSLATE_NOOP("Menu", "JSP")},
        {0, QT_TRANSLATE_NOOP("Menu", "KIXtart")},
        {0, QT_TRANSLATE_NOOP("Menu", "L")},
        {1, QT_TRANSLATE_NOOP("Menu", "LaTeX")},
        {1, QT_TRANSLATE_NOOP("Menu", "LISP")},
        {1, QT_TRANSLATE_NOOP("Menu", "Lua")},
        {0, QT_TRANSLATE_NOOP("Menu", "M")},
        {1, QT_TRANSLATE_NOOP("Menu", "Makefile")},
        {1, QT_TRANSLATE_NOOP("Menu", "Markdown")},
        {1, QT_TRANSLATE_NOOP("Menu", "Matlab")},
        {1, QT_TRANSLATE_NOOP("Menu", "Microsoft Transact-SQL")},
        {1, QT_TRANSLATE_NOOP("Menu", "MMIXAL")},
        {1, QT_TRANSLATE_NOOP("Menu", "MS-DOS Style")},
        {0, QT_TRANSLATE_NOOP("Menu", "N")},
        {1, QT_TRANSLATE_NOOP("Menu", "Nim")},
        {1, QT_TRANSLATE_NOOP("Menu", "Nncrontab")},
        {1, QT_TRANSLATE_NOOP("Menu", "NSIS")},
        {0, QT_TRANSLATE_NOOP("Menu", "O")},
        {1, QT_TRANSLATE_NOOP("Menu", "Objective-C")},
        {1, QT_TRANSLATE_NOOP("Menu", "OScript")},
        {0, QT_TRANSLATE_NOOP("Menu", "P")},
        {1, QT_TRANSLATE_NOOP("Menu", "Pascal")},
        {1, QT_TRANSLATE_NOOP("Menu", "Perl")},
        {1, QT_TRANSLATE_NOOP("Menu", "PHP")},
        {1, QT_TRANSLATE_NOOP("Menu", "PostScript")},
        {1, QT_TRANSLATE_NOOP("Menu", "PowerShell")},
        {1, QT_TRANSLATE_NOOP("Menu", "Properties")},
        {1, QT_TRANSLATE_NOOP("Menu", "Purebasic")},
        {1, QT_TRANSLATE_NOOP("Menu", "Python")},
        {0, QT_TRANSLATE_NOOP("Menu", "R")},
        {1, QT_TRANSLATE_NOOP("Menu", "R")},
        {1, QT_TRANSLATE_NOOP("Menu", "Raku")},
        {1, QT_TRANSLATE_NOOP("Menu", "REBOL")},
        {1, QT_TRANSLATE_NOOP("Menu", "Registry")},
        {1, QT_TRANSLATE_NOOP("Menu", "Resource file")},
        {1, QT_TRANSLATE_NOOP("Menu", "Ruby")},
        {1, QT_TRANSLATE_NOOP("Menu", "Rust")},
        {0, QT_TRANSLATE_NOOP("Menu", "S")},
        {1, QT_TRANSLATE_NOOP("Menu", "SAS")},
        {1, QT_TRANSLATE_NOOP("Menu", "Shell")},
        {1, QT_TRANSLATE_NOOP("Menu", "Scheme")},
        {1, QT_TRANSLATE_NOOP("Menu", "Smalltalk")},
        {1, QT_TRANSLATE_NOOP("Menu", "Spice")},
        {1, QT_TRANSLATE_NOOP("Menu", "SQL")},
        {1, QT_TRANSLATE_NOOP("Menu", "Structured Text")},
        {1, QT_TRANSLATE_NOOP("Menu", "Swift")},
        {1, QT_TRANSLATE_NOOP("Menu", "S-Record")},
        {0, QT_TRANSLATE_NOOP("Menu", "T")},
        {1, QT_TRANSLATE_NOOP("Menu", "TCL")},
        {1, QT_TRANSLATE_NOOP("Menu", "Tektronix extended HEX")},
        {1, QT_TRANSLATE_NOOP("Menu", "TeX")},
        {1, QT_TRANSLATE_NOOP("Menu", "TOML")},
        {1, QT_TRANSLATE_NOOP("Menu", "txt2tags")},
        {1, QT_TRANSLATE_NOOP("Menu", "TypeScript")},
        {0, QT_TRANSLATE_NOOP("Menu", "V")},
        {1, QT_TRANSLATE_NOOP("Menu", "Visual Basic")},
        {1, QT_TRANSLATE_NOOP("Menu", "Visual Prolog")},
        {1, QT_TRANSLATE_NOOP("Menu", "VHDL")},
        {1, QT_TRANSLATE_NOOP("Menu", "Verilog")},
        {0, QT_TRANSLATE_NOOP("Menu", "XML")},
        {0, QT_TRANSLATE_NOOP("Menu", "YAML")},
        {0, QT_TRANSLATE_NOOP("Menu", "Zig")},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "User Defined Language")},
        {1, QT_TRANSLATE_NOOP("Menu", "Define your language..."), "", Command::DefineLanguage},
        {1, QT_TRANSLATE_NOOP("Menu", "Open User Defined Language folder..."), "", Command::OpenLanguageFolder},
        {1, QT_TRANSLATE_NOOP("Menu", "%1 User Defined Languages Collection"), "", Command::LanguageCollection},  // of the reference program
        {0, QT_TRANSLATE_NOOP("Menu", "User-Defined")},
    }};
    return menu;
}
