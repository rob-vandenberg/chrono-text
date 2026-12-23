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

#include "view/shown_symbols.h"

#include "editor_themes/part_colors.h"
#include "editor_themes/text_theme.h"

#include <SciLexer.h>
#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QSettings>

#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// shown_symbols.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v0.2.101: Symbols whose color is switched off have that of the letters
// v0.2.98: What a theme gives no color has that of normal text
// v0.2.80: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

// The characters that show nothing, with their short names of Unicode.
const std::vector<std::pair<char32_t, const char *>> &nonPrinting()
{
    static const std::vector<std::pair<char32_t, const char *>> all{
        {0x00A0, "NBSP"}, {0x00AD, "SHY"}, {0x061C, "ALM"}, {0x1680, "OGSP"}, {0x180E, "MVS"}, {0x2000, "NQSP"}, {0x2001, "MQSP"},
        {0x2002, "ENSP"}, {0x2003, "EMSP"}, {0x2004, "3/MSP"}, {0x2005, "4/MSP"}, {0x2006, "6/MSP"}, {0x2007, "FSP"}, {0x2008, "PSP"},
        {0x2009, "THSP"}, {0x200A, "HSP"}, {0x200B, "ZWSP"}, {0x200C, "ZWNJ"}, {0x200D, "ZWJ"}, {0x200E, "LRM"}, {0x200F, "RLM"},
        {0x202A, "LRE"}, {0x202B, "RLE"}, {0x202C, "PDF"}, {0x202D, "LRO"}, {0x202E, "RLO"}, {0x202F, "NNBSP"}, {0x205F, "MMSP"},
        {0x2060, "WJ"}, {0x2061, "FA"}, {0x2062, "IT"}, {0x2063, "IS"}, {0x2064, "IP"}, {0x2066, "LRI"}, {0x2067, "RLI"}, {0x2068, "FSI"},
        {0x2069, "PDI"}, {0x206A, "ISS"}, {0x206B, "ASS"}, {0x206C, "IAFS"}, {0x206D, "AAFS"}, {0x206E, "NADS"}, {0x206F, "NODS"},
        {0x3000, "IDSP"}, {0xFEFF, "ZWNBSP"}, {0xFFF9, "IAA"}, {0xFFFA, "IAS"}, {0xFFFB, "IAT"},
    };
    return all;
}

// Those for which the text area has a name of its own; not the tab and the line endings.
const std::vector<char32_t> &controlCharacters()
{
    static const std::vector<char32_t> all = [] {
        std::vector<char32_t> codes;
        for (char32_t code = 0; code < 0xA0; ++code) {
            if ((code < 0x20 || code >= 0x7F) && code != U'\t' && code != U'\n' && code != U'\r')
                codes.push_back(code);
        }
        codes.push_back(0x2028);
        codes.push_back(0x2029);
        return codes;
    }();
    return all;
}

QByteArray utf8(char32_t code)
{
    return code == 0 ? QByteArray() : QString::fromUcs4(&code, 1).toUtf8();  // the text area names the null character so
}

QByteArray codePoint(char32_t code)
{
    return QStringLiteral("U+%1").arg(QString::number(static_cast<uint>(code), 16).toUpper(), 4, u'0').toLatin1();
}

// The colour of the theme, opaque; none when it isn't wanted or is switched off.
std::optional<sptr_t> colorOf(const TextTheme &theme, const char *part, bool isWanted)
{
    if (!isWanted || part_colors::isOff(theme, QLatin1String(part), part_colors::Text))
        return std::nullopt;
    const QColor color = theme.textOf(QLatin1String(part));
    return sptr_t(color.red()) | (sptr_t(color.green()) << 8) | (sptr_t(color.blue()) << 16) | (sptr_t(0xFF) << 24);
}

void setLook(ScintillaEditBase *area, const QByteArray &character, bool isPlain, const std::optional<sptr_t> &color)
{
    const auto name = reinterpret_cast<uptr_t>(character.constData());
    area->send(SCI_SETREPRESENTATIONAPPEARANCE, name, (isPlain ? SC_REPRESENTATION_PLAIN : SC_REPRESENTATION_BLOB) | (color ? SC_REPRESENTATION_COLOUR : 0));
    if (color)
        area->send(SCI_SETREPRESENTATIONCOLOUR, name, *color);
}

void setText(ScintillaEditBase *area, const QByteArray &character, const QByteArray &text)
{
    area->send(SCI_SETREPRESENTATION, reinterpret_cast<uptr_t>(character.constData()), reinterpret_cast<sptr_t>(text.constData()));
}

template<typename Symbols, typename Use>
void forEachSymbol(Symbols &symbols, const Use &use)
{
    use(QStringLiteral("view/spaces-and-tabs"), symbols.hasSpacesAndTabs);
    use(QStringLiteral("view/line-endings"), symbols.hasLineEndings);
    use(QStringLiteral("view/non-printing-characters"), symbols.hasNonPrinting);
    use(QStringLiteral("view/control-characters"), symbols.hasControl);
    use(QStringLiteral("view/indent-guides"), symbols.hasIndentGuides);
    use(QStringLiteral("view/wrap-signs"), symbols.hasWrapSigns);
}

template<typename Look, typename Use>
void forEachLook(Look &look, const Use &use)
{
    use(QStringLiteral("editor/line-endings-as-text"), look.hasTextForLineEndings);
    use(QStringLiteral("editor/line-endings-own-color"), look.hasLineEndingColor);
    use(QStringLiteral("editor/characters-as-code-points"), look.hasCodePoints);
    use(QStringLiteral("editor/characters-own-color"), look.hasOwnColor);
    use(QStringLiteral("editor/characters-control-the-same"), look.isSameForControl);
}

} // namespace

ShownSymbols keptShownSymbols(const QSettings &settings)
{
    ShownSymbols symbols;
    forEachSymbol(symbols, [&settings](const QString &key, bool &value) { value = settings.value(key, value).toBool(); });
    return symbols;
}

void keepShownSymbols(QSettings &settings, const ShownSymbols &symbols)
{
    forEachSymbol(symbols, [&settings](const QString &key, const bool &value) { settings.setValue(key, value); });
}

SymbolsLook keptSymbolsLook(const QSettings &settings)
{
    SymbolsLook look;
    forEachLook(look, [&settings](const QString &key, bool &value) { value = settings.value(key, value).toBool(); });
    return look;
}

void keepSymbolsLook(QSettings &settings, const SymbolsLook &look)
{
    forEachLook(look, [&settings](const QString &key, const bool &value) { settings.setValue(key, value); });
}

void applySymbols(ScintillaEditBase *area, const TextTheme &theme, const ShownSymbols &symbols, const SymbolsLook &look)
{
    const sptr_t lexer = area->send(SCI_GETLEXER);
    const bool isBlockByIndent = lexer == SCLEX_PYTHON || lexer == SCLEX_YAML || lexer == SCLEX_GDSCRIPT;
    area->send(SCI_SETVIEWWS, symbols.hasSpacesAndTabs ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE);
    area->send(SCI_SETVIEWEOL, symbols.hasLineEndings ? 1 : 0);
    area->send(SCI_SETINDENTATIONGUIDES, !symbols.hasIndentGuides ? SC_IV_NONE : isBlockByIndent ? SC_IV_LOOKFORWARD : SC_IV_LOOKBOTH);
    area->send(SCI_SETWRAPVISUALFLAGS, symbols.hasWrapSigns ? SC_WRAPVISUALFLAG_END : SC_WRAPVISUALFLAG_NONE);

    area->send(SCI_CLEARALLREPRESENTATIONS);  // back to the text area's own
    const std::optional<sptr_t> endingColor = colorOf(theme, "EOL custom color", look.hasLineEndingColor);
    for (const char *ending : {"\r", "\n"})
        setLook(area, ending, look.hasTextForLineEndings, endingColor);
    const std::optional<sptr_t> ownColor = colorOf(theme, "Non-printing characters custom color", look.hasOwnColor);
    if (symbols.hasNonPrinting) {
        for (const auto &[code, name] : nonPrinting()) {
            setText(area, utf8(code), look.hasCodePoints ? codePoint(code) : QByteArray(name));
            setLook(area, utf8(code), false, ownColor);
        }
    }
    for (const char32_t code : controlCharacters()) {
        if (!symbols.hasControl) {
            setText(area, utf8(code), utf8(0x200B));  // nothing to see
            setLook(area, utf8(code), true, std::nullopt);
        } else if (look.isSameForControl) {
            if (look.hasCodePoints)
                setText(area, utf8(code), codePoint(code));
            setLook(area, utf8(code), false, ownColor);
        }
    }
    showEscapeSequences(area, symbols.hasAll());  // their colors say enough
}

void showEscapeSequences(ScintillaEditBase *area, bool isShown)
{
    const sptr_t lexer = area->send(SCI_GETLEXER);
    if (lexer != SCLEX_ERRORLIST && lexer != SCLEX_ESCSEQ)
        return;
    const std::vector<uptr_t> styles = lexer == SCLEX_ERRORLIST ? std::vector<uptr_t>{SCE_ERR_ESCSEQ, SCE_ERR_ESCSEQ_UNKNOWN} : std::vector<uptr_t>{SCE_ESCSEQ_IDENTIFIER, SCE_ESCSEQ_UNKNOWN};
    for (const uptr_t style : styles)
        area->send(SCI_STYLESETVISIBLE, style, isShown ? 1 : 0);
}

} // namespace chrono_text
