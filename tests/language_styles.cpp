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


#include "user_languages/language_rules.h"
#include "user_languages/user_language_file.h"
#include "user_languages/user_language_lexer.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QApplication>
#include <QFile>
#include <algorithm>
#include <cstdio>

// --- Version ------------------------------------------------------------
// language_styles.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

// Prints how the program colors and folds texts in a language of the user: for each text a line "styles" with the style of every byte, and a line "levels" with
// the level of every line, 1024 for the lowest, plus 8192 when it can be folded and 4096 for an empty line that folds with the block above it. With "--expected" it compares each with the file beside it that has the
// extension ".expected", and prints only what differs.
//
//   language_styles LANGUAGE.xml [--expected] TEXT...

namespace {

constexpr int levelBits = SC_FOLDLEVELNUMBERMASK | SC_FOLDLEVELHEADERFLAG | SC_FOLDLEVELWHITEFLAG;
QByteArray contentOf(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("%s can't be read", qPrintable(path));
    return file.readAll();
}

} // namespace

int main(int argc, char *argv[])
{
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");  // shows nothing
    const QApplication application(argc, argv);
    QStringList arguments = QCoreApplication::arguments().mid(1);
    const bool compares = arguments.removeAll(QStringLiteral("--expected")) > 0;
    if (arguments.size() < 2) {
        std::fprintf(stderr, "language_styles LANGUAGE.xml [--expected] TEXT...\n");
        return 2;
    }
    const auto languages = chrono_text::user_language_file::read(contentOf(arguments.takeFirst()));
    if (!languages || languages->empty()) {
        std::fprintf(stderr, "No language in this file\n");
        return 2;
    }
    const auto rules = std::make_shared<const chrono_text::LanguageRules>(languages->front().language);
    int different = 0;
    for (const QString &path : std::as_const(arguments)) {
        const QByteArray text = contentOf(path);
        // A text area as in the program, which colors itself.
        ScintillaEditBase area;
        area.send(SCI_SETCODEPAGE, SC_CP_UTF8);
        area.send(SCI_SETILEXER, 0, reinterpret_cast<sptr_t>(chrono_text::user_language_lexer::make(rules)));
        area.send(SCI_ADDTEXT, static_cast<uptr_t>(text.size()), reinterpret_cast<sptr_t>(text.constData()));
        area.send(SCI_COLOURISE, 0, -1);
        QList<QByteArray> styles{"styles"};
        for (qsizetype at = 0; at < text.size(); ++at)
            styles.append(QByteArray::number(static_cast<int>(area.send(SCI_GETSTYLEINDEXAT, static_cast<uptr_t>(at)))));
        QList<QByteArray> levels{"levels"};
        for (sptr_t line = 0; line < area.send(SCI_GETLINECOUNT); ++line)
            levels.append(QByteArray::number(static_cast<int>(area.send(SCI_GETFOLDLEVEL, static_cast<uptr_t>(line))) & levelBits));
        if (!compares) {
            std::printf("%s\n%s\n", styles.join(' ').constData(), levels.join(' ').constData());
            continue;
        }
        const QList<QByteArray> expected = contentOf(path.chopped(path.endsWith(QStringLiteral(".txt")) ? 4 : 0) + QStringLiteral(".expected")).split('\n');
        for (const QList<QByteArray> &own : {styles, levels}) {
            for (const QByteArray &line : expected) {
                QList<QByteArray> wanted = line.simplified().split(' ');
                if (wanted.front() == "levels" && wanted.size() == own.size() + 1)
                    wanted.removeLast();  // that behind the last line
                if (wanted.front() != own.front() || wanted == own)
                    continue;
                ++different;
                qsizetype at = 0;
                while (at < wanted.size() && at < own.size() && wanted[at] == own[at])
                    ++at;
                std::printf("%s: %s differ from number %lld on: %s, expected %s\n", qPrintable(path), own.front().constData(), static_cast<long long>(at - 1), own.value(at).constData(),
                            wanted.value(at).constData());
            }
        }
    }
    return different == 0 ? 0 : 1;
}
