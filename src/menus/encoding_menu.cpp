#include "menus.h"

// --- Version ------------------------------------------------------------
// encoding_menu.cpp 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Every text is marked for translation
// v0.0.2: Initial release

const MenuDefinition &encodingMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "E&ncoding"), {
        {0, QT_TRANSLATE_NOOP("Menu", "ANSI")},
        {0, QT_TRANSLATE_NOOP("Menu", "UTF-8")},
        {0, QT_TRANSLATE_NOOP("Menu", "UTF-8-BOM")},
        {0, QT_TRANSLATE_NOOP("Menu", "UTF-16 BE BOM")},
        {0, QT_TRANSLATE_NOOP("Menu", "UTF-16 LE BOM")},
        {0, QT_TRANSLATE_NOOP("Menu", "Character sets")},
        {1, QT_TRANSLATE_NOOP("Menu", "Arabic")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-6")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 720")}, {2, QT_TRANSLATE_NOOP("Menu", "Windows-1256")},
        {1, QT_TRANSLATE_NOOP("Menu", "Baltic")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-4")}, {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-13")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 775")}, {2, QT_TRANSLATE_NOOP("Menu", "Windows-1257")},
        {1, QT_TRANSLATE_NOOP("Menu", "Celtic")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-14")},
        {1, QT_TRANSLATE_NOOP("Menu", "Cyrillic")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-5")}, {2, QT_TRANSLATE_NOOP("Menu", "KOI8-R")}, {2, QT_TRANSLATE_NOOP("Menu", "KOI8-U")}, {2, QT_TRANSLATE_NOOP("Menu", "Macintosh")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 855")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 866")},
        {2, QT_TRANSLATE_NOOP("Menu", "Windows-1251")},
        {1, QT_TRANSLATE_NOOP("Menu", "Central European")},
        {2, QT_TRANSLATE_NOOP("Menu", "OEM 852")}, {2, QT_TRANSLATE_NOOP("Menu", "Windows-1250")},
        {1, QT_TRANSLATE_NOOP("Menu", "Chinese")},
        {2, QT_TRANSLATE_NOOP("Menu", "Big5 (Traditional)")}, {2, QT_TRANSLATE_NOOP("Menu", "GB2312 (Simplified)")},
        {1, QT_TRANSLATE_NOOP("Menu", "Eastern European")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-2")},
        {1, QT_TRANSLATE_NOOP("Menu", "Greek")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-7")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 737")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 869")}, {2, QT_TRANSLATE_NOOP("Menu", "Windows-1253")},
        {1, QT_TRANSLATE_NOOP("Menu", "Hebrew")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-8")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 862")}, {2, QT_TRANSLATE_NOOP("Menu", "Windows-1255")},
        {1, QT_TRANSLATE_NOOP("Menu", "Japanese")},
        {2, QT_TRANSLATE_NOOP("Menu", "Shift-JIS")},
        {1, QT_TRANSLATE_NOOP("Menu", "Korean")},
        {2, QT_TRANSLATE_NOOP("Menu", "Windows 949")}, {2, QT_TRANSLATE_NOOP("Menu", "EUC-KR")},
        {1, QT_TRANSLATE_NOOP("Menu", "North European")},
        {2, QT_TRANSLATE_NOOP("Menu", "OEM 861 : Icelandic")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 865 : Nordic")},
        {1, QT_TRANSLATE_NOOP("Menu", "Thai")},
        {2, QT_TRANSLATE_NOOP("Menu", "TIS-620")},
        {1, QT_TRANSLATE_NOOP("Menu", "Turkish")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-3")}, {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-9")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 857")}, {2, QT_TRANSLATE_NOOP("Menu", "Windows-1254")},
        {1, QT_TRANSLATE_NOOP("Menu", "Western European")},
        {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-1")}, {2, QT_TRANSLATE_NOOP("Menu", "ISO 8859-15")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 850")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 858")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM 860 : Portuguese")},
        {2, QT_TRANSLATE_NOOP("Menu", "OEM 863 : French")}, {2, QT_TRANSLATE_NOOP("Menu", "OEM-US : CP437")}, {2, QT_TRANSLATE_NOOP("Menu", "Windows-1252")},
        {1, QT_TRANSLATE_NOOP("Menu", "Vietnamese")},
        {2, QT_TRANSLATE_NOOP("Menu", "Windows-1258")},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Convert to ANSI")},
        {0, QT_TRANSLATE_NOOP("Menu", "Convert to UTF-8")},
        {0, QT_TRANSLATE_NOOP("Menu", "Convert to UTF-8-BOM")},
        {0, QT_TRANSLATE_NOOP("Menu", "Convert to UTF-16 BE BOM")},
        {0, QT_TRANSLATE_NOOP("Menu", "Convert to UTF-16 LE BOM")},
    }};
    return menu;
}
