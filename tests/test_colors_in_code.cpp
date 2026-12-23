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

#include "chrono/look/colour_table.h"
#include "colours_in_code.h"
#include "settings/application_color.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_colors_in_code.cpp 1.2.161

// --- Version history ----------------------------------------------------
// v1.2.161: Initial release: no color of the interface stands in the code

using namespace chrono_text;

class TestColorsInCode : public QObject
{
    Q_OBJECT

private slots:
    void theInterfaceHasNone();
    void theColorsOfChronoTextComeFromItsThemes();
};

void TestColorsInCode::theInterfaceHasNone()
{
    const QStringList found = coloursInCode(SOURCE_FOLDER, {
        // Nobody sees these: a mask, and the marks in the drawings of the toolbar that are replaced by the color of the icons.
        {"document_map/map_picture.cpp", {"large.fill(Qt::black)", "painter.setPen(Qt::white)"}},
        {"toolbar/toolbar_drawing.cpp", {"bodyColor = \"#010101\"", "partColor = \"#020202\"", "gapColor = \"#030303\""}},
        // Paper is white, and what is printed on it is black.
        {"printing/text_printer.cpp", {"m_styles->paper() != Qt::white", "painter->setPen(Qt::black)", "QPen(Qt::black, thickness"}},
        {"printing/print_styles.cpp", {"contrast(color, Qt::white)", "return QColor(Qt::black)", ": QColor(Qt::white)"}},
        // The text itself, which has the colors of the editor theme: what a part of it has when the theme gives none.
        {"editor_themes/text_theme.cpp", {": QColor(Qt::black)", ": QColor(Qt::white)"}},
        {"editor_themes/own_parts.cpp", {"QColor(0x1F, 0x5F, 0x9F)", "QColor(Qt::blue)", "QColor(0x4A, 0x90, 0xD9)"}},
        {"documents/text_look.cpp", {": QColor(0xC0, 0xC0, 0xC0)"}},
        // The color of the text that the user is about to choose, before there is one.
        {"theme_editor/theme_page.cpp", {"value_or(QColor(Qt::black))", "value_or(QColor(Qt::white))"}},
        {"settings_pages/color_choice.h", {"&start = Qt::black"}},
        {"settings_pages/color_choice.cpp", {"value_or(QColor(Qt::black))"}},
        // No colors: the last character there is, and the bits of a color without its opacity.
        {"search/character_range_window.cpp", {"lastOfAll = 0x10FFFF"}},
        {"highlights/bracket_look.cpp", {"& 0xFFFFFF"}},
    });
    QVERIFY2(found.isEmpty(), qPrintable(found.join('\n')));
}

void TestColorsInCode::theColorsOfChronoTextComeFromItsThemes()
{
    QVERIFY(applicationColor("toolbar_red").isValid());
    const QStringList names{"sample_frame_on_dark", "sample_frame_on_light", "toolbar_blue", "toolbar_cyan", "toolbar_green", "toolbar_olive",
                            "toolbar_own", "toolbar_purple", "toolbar_red", "toolbar_yellow", "unsaved_changes_dot"};
    for (const QString &name : names) {
        QVERIFY2(chrono::ColourTable::dark().colour("chrono-text", name).isValid(), qPrintable(name));
        QVERIFY2(chrono::ColourTable::light().colour("chrono-text", name).isValid(), qPrintable(name));
    }
    QCOMPARE(chrono::ColourTable::dark().colour("chrono-text", "toolbar_red"), QColor(0xff, 0x7b, 0x7b));
    QCOMPARE(chrono::ColourTable::light().colour("chrono-text", "toolbar_red"), QColor(0xc6, 0x28, 0x28));
}

QTEST_MAIN(TestColorsInCode)

#include "test_colors_in_code.moc"
