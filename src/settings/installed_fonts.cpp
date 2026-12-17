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

#include "settings/installed_fonts.h"

#include <QFontDatabase>
#include <QLibrary>
#include <QRegularExpression>

// --- Version ------------------------------------------------------------
// installed_fonts.cpp 0.2.114

// --- Version history ----------------------------------------------------
// v0.2.114: Initial release

namespace chrono_text {

namespace {

// Tells the font library of the system, with which Qt finds the fonts, to look again. False when nothing changed.
bool findAgain()
{
    struct FcConfig;
    using IsUpToDate = int (*)(FcConfig *);
    using Reinitialize = int (*)();
    static QLibrary library(QStringLiteral("fontconfig"), 1);
    static const auto isUpToDate = reinterpret_cast<IsUpToDate>(library.resolve("FcConfigUptoDate"));
    static const auto reinitialize = reinterpret_cast<Reinitialize>(library.resolve("FcInitReinitialize"));
    return isUpToDate != nullptr && reinitialize != nullptr && isUpToDate(nullptr) == 0 && reinitialize() != 0;
}

} // namespace

InstalledFonts &InstalledFonts::instance()
{
    static InstalledFonts fonts;
    return fonts;
}

const QStringList &InstalledFonts::families()
{
    if (m_families.isEmpty()) {
        m_families = QFontDatabase::families();
        // The copies of exact_font.h are nothing to choose.
        static const QRegularExpression copy(QStringLiteral("^Noto Sans( Mono)? \\d+u\\b"));
        m_families.removeIf([](const QString &family) { return copy.match(family).hasMatch(); });
    }
    return m_families;
}

void InstalledFonts::readAgain()
{
    if (!findAgain())
        return;
    // Qt forgets its list when one of the program's own fonts goes, and makes it anew with the others.
    QFontDatabase::removeApplicationFont(QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/NotoSansMono-Regular.ttf")));
    m_families.clear();
    emit changed();
}

} // namespace chrono_text
