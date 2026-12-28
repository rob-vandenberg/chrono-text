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

#include "printing/print_styles.h"

#include "compare/compare_look.h"
#include "tabs/tab_look.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QFont>

#include <algorithm>

// --- Version ------------------------------------------------------------
// print_styles.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.164: A comment says why its two colors stand in the code
// v0.2.91: Initial release

namespace chrono_text {

namespace {

QColor colorOf(Scintilla::sptr_t value)
{
    constexpr int byte = 0xFF;
    constexpr int bits = 8;
    return QColor(static_cast<int>(value & byte), static_cast<int>((value >> bits) & byte), static_cast<int>((value >> (2 * bits)) & byte));
}

QColor inverted(const QColor &color)
{
    const QColor hsl = color.toHsl();
    return QColor::fromHslF(std::max(hsl.hslHueF(), 0.0F), hsl.hslSaturationF(), 1.0F - hsl.lightnessF()).toRgb();
}

} // namespace

QColor readableOnWhite(QColor color)
{
    constexpr double enough = 4.5;
    constexpr float step = 0.02F;
    while (tab_look::contrast(color, Qt::white) < enough) {
        const QColor hsl = color.toHsl();
        color = QColor::fromHslF(std::max(hsl.hslHueF(), 0.0F), hsl.hslSaturationF(), std::max(hsl.lightnessF() - step, 0.0F)).toRgb();
    }
    return color;
}

PrintStyles::PrintStyles(ScintillaEditBase *area, PrintSettings::Colors colors, int resolution)
{
    using Colors = PrintSettings::Colors;
    const QColor screen = colorOf(area->send(SCI_STYLEGETBACK, STYLE_DEFAULT));
    constexpr float middle = 0.5F;
    const bool isDark = screen.lightnessF() < middle;
    const auto foreOnPaper = [colors, isDark](const QColor &color) {
        switch (colors) {
        case Colors::AsOnScreen:
            return color;
        case Colors::Inverted:
            return inverted(color);
        case Colors::BlackOnWhite:  // the ink and the paper themselves, no color of the interface
            return QColor(Qt::black);
        case Colors::NoBackground:
            break;
        }
        return isDark ? readableOnWhite(inverted(color)) : color;
    };
    const auto backOnPaper = [colors](const QColor &color) {
        return colors == Colors::AsOnScreen ? color : colors == Colors::Inverted ? inverted(color) : QColor(Qt::white);
    };
    m_paper = backOnPaper(screen);
    for (Scintilla::uptr_t style = 0; style <= STYLE_MAX; ++style) {
        QByteArray family(static_cast<qsizetype>(area->send(SCI_STYLEGETFONT, style)) + 1, '\0');
        area->send(SCI_STYLEGETFONT, style, reinterpret_cast<Scintilla::sptr_t>(family.data()));
        QFont font(QString::fromUtf8(family.constData()));
        constexpr double pointsInInch = 72.0;
        const double points = static_cast<double>(area->send(SCI_STYLEGETSIZEFRACTIONAL, style)) / SC_FONT_SIZE_MULTIPLIER;
        font.setPixelSize(std::max(1, qRound(points * resolution / pointsInInch)));
        font.setWeight(static_cast<QFont::Weight>(std::clamp<int>(static_cast<int>(area->send(SCI_STYLEGETWEIGHT, style)), QFont::Thin, QFont::Black)));
        font.setItalic(area->send(SCI_STYLEGETITALIC, style) != 0);
        font.setUnderline(area->send(SCI_STYLEGETUNDERLINE, style) != 0);
        font.setHintingPreference(QFont::PreferNoHinting);
        QTextCharFormat format;
        format.setFont(font);
        format.setForeground(foreOnPaper(colorOf(CompareLook::lettersOf(area, static_cast<int>(style)))));
        if (const QColor back = backOnPaper(colorOf(area->send(SCI_STYLEGETBACK, style))); back != m_paper && style != STYLE_LINENUMBER)
            format.setBackground(back);
        m_formats.push_back(format);
        const Scintilla::sptr_t letters = area->send(SCI_STYLEGETCASE, style);
        m_cases.push_back(letters == SC_CASE_UPPER ? 'U' : letters == SC_CASE_LOWER ? 'L' : letters == SC_CASE_CAMEL ? 'C' : '\0');
    }
}

} // namespace chrono_text
