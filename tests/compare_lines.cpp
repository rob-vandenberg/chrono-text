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

#include "compare/compared_lines.h"

#include <QCoreApplication>
#include <QFile>

#include <cstdio>

// --- Version ------------------------------------------------------------
// compare_lines.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

// Prints how the program compares two files. For every line of the old and then of the new one: its number, its mark ("=" equal, "." empty and ignored,
// "-" removed, "+" added, "!" changed, "~" moved), the number of its partner in the other text, or 0, and the parts that are lit, each in quotes.
//
//   compare_lines [--spaces] [--empty-lines] [--case] [--no-moves] [--marked] OLD NEW
//
// The first three ignore spaces, empty lines and case; "--marked" leaves out the equal lines.

int main(int argc, char *argv[])
{
    const QCoreApplication application(argc, argv);
    QStringList arguments = QCoreApplication::arguments().mid(1);
    const auto has = [&arguments](const char *option) { return arguments.removeAll(QLatin1String(option)) > 0; };
    chrono_text::CompareTicks ticks;
    ticks.ignoresSpaces = has("--spaces");
    ticks.ignoresEmptyLines = has("--empty-lines");
    ticks.ignoresCase = has("--case");
    ticks.detectsMoves = !has("--no-moves");
    const bool isShort = has("--marked");
    if (arguments.size() != 2) {
        std::fprintf(stderr, "compare_lines [--spaces] [--empty-lines] [--case] [--no-moves] [--marked] OLD NEW\n");
        return 2;
    }
    std::array<QByteArray, 2> texts;
    for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
        QFile file(arguments[static_cast<qsizetype>(side)]);
        if (!file.open(QIODevice::ReadOnly)) {
            std::fprintf(stderr, "%s can't be read\n", qPrintable(file.fileName()));
            return 2;
        }
        texts[side] = file.readAll();
    }
    chrono_text::CompareProgress progress;
    const auto lines = chrono_text::compareTexts({texts[0], texts[1]}, ticks, progress);
    for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
        std::printf("%s\n", side == 0 ? "old" : "new");
        QByteArray text = texts[side];
        text.replace("\r\n", "\n");
        text.replace('\r', '\n');
        const QList<QByteArray> written = text.split('\n');
        for (std::size_t number = 0; number < (*lines)[side].size(); ++number) {
            const chrono_text::ComparedLine &line = (*lines)[side][number];
            const char alone = side == 0 ? '-' : '+';
            const char mark = line.kind == chrono_text::LineKind::Equal ? '=' : line.kind == chrono_text::LineKind::Ignored ? '.'
                              : line.kind == chrono_text::LineKind::Changed ? '!' : line.kind == chrono_text::LineKind::Moved ? '~' : alone;
            if (isShort && mark == '=')
                continue;
            std::printf("%zu %c %td", number + 1, mark, line.partner + 1);
            for (const chrono_text::LitPart &part : line.lit)
                std::printf(" \"%s\"", written[static_cast<qsizetype>(number)].mid(part.start, part.length).constData());
            std::printf("\n");
        }
    }
    return 0;
}
