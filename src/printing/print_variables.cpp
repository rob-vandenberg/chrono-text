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

#include "printing/print_variables.h"

#include "custom_texts/text_words.h"

#include <QFileInfo>

// --- Version ------------------------------------------------------------
// print_variables.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v0.2.91: Initial release

namespace chrono_text {

QString PrintVariables::replacedIn(QString text, int page) const
{
    const QFileInfo file(path);
    const std::array<QString, 7> values{path, file.fileName(), path.contains(QLatin1Char('/')) ? file.absolutePath() : QString(), QString::number(page),
                                        regionalFormats.date(moment.date()), text_words::inWords(moment.date(), regionalFormats), regionalFormats.time(moment.time())};
    // From the left on, so that a name of a file that looks like a variable stays as it is.
    for (qsizetype place = text.indexOf(QLatin1String("$(")); place >= 0; place = text.indexOf(QLatin1String("$("), place)) {
        qsizetype length = 1;
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (QStringView(text).mid(place).startsWith(printVariableNames[index])) {
                text.replace(place, printVariableNames[index].size(), values[index]);
                length = values[index].size();
                break;
            }
        }
        place += length;
    }
    return text;
}

} // namespace chrono_text
