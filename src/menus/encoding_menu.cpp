#include "menus.h"

// --- Version ------------------------------------------------------------
// encoding_menu.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

const MenuDefinition &encodingMenu()
{
    static const MenuDefinition menu{"E&ncoding", {
        {0, "ANSI"},
        {0, "UTF-8"},
        {0, "UTF-8-BOM"},
        {0, "UTF-16 BE BOM"},
        {0, "UTF-16 LE BOM"},
        {0, "Character sets"},
        {1, "Arabic"},
        {2, "ISO 8859-6"}, {2, "OEM 720"}, {2, "Windows-1256"},
        {1, "Baltic"},
        {2, "ISO 8859-4"}, {2, "ISO 8859-13"}, {2, "OEM 775"}, {2, "Windows-1257"},
        {1, "Celtic"},
        {2, "ISO 8859-14"},
        {1, "Cyrillic"},
        {2, "ISO 8859-5"}, {2, "KOI8-R"}, {2, "KOI8-U"}, {2, "Macintosh"}, {2, "OEM 855"}, {2, "OEM 866"},
        {2, "Windows-1251"},
        {1, "Central European"},
        {2, "OEM 852"}, {2, "Windows-1250"},
        {1, "Chinese"},
        {2, "Big5 (Traditional)"}, {2, "GB2312 (Simplified)"},
        {1, "Eastern European"},
        {2, "ISO 8859-2"},
        {1, "Greek"},
        {2, "ISO 8859-7"}, {2, "OEM 737"}, {2, "OEM 869"}, {2, "Windows-1253"},
        {1, "Hebrew"},
        {2, "ISO 8859-8"}, {2, "OEM 862"}, {2, "Windows-1255"},
        {1, "Japanese"},
        {2, "Shift-JIS"},
        {1, "Korean"},
        {2, "Windows 949"}, {2, "EUC-KR"},
        {1, "North European"},
        {2, "OEM 861 : Icelandic"}, {2, "OEM 865 : Nordic"},
        {1, "Thai"},
        {2, "TIS-620"},
        {1, "Turkish"},
        {2, "ISO 8859-3"}, {2, "ISO 8859-9"}, {2, "OEM 857"}, {2, "Windows-1254"},
        {1, "Western European"},
        {2, "ISO 8859-1"}, {2, "ISO 8859-15"}, {2, "OEM 850"}, {2, "OEM 858"}, {2, "OEM 860 : Portuguese"},
        {2, "OEM 863 : French"}, {2, "OEM-US : CP437"}, {2, "Windows-1252"},
        {1, "Vietnamese"},
        {2, "Windows-1258"},
        {0, menuSeparator},
        {0, "Convert to ANSI"},
        {0, "Convert to UTF-8"},
        {0, "Convert to UTF-8-BOM"},
        {0, "Convert to UTF-16 BE BOM"},
        {0, "Convert to UTF-16 LE BOM"},
    }};
    return menu;
}
