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

#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>

// --- Version ------------------------------------------------------------
// installed_fonts.h 0.2.118

// --- Version history ----------------------------------------------------
// v0.2.118: Fonts for Chinese, Japanese and Korean and Display fonts of a listed font have no entry of their own
// v0.2.117: A font for one writing system of a listed font has no entry of its own
// v0.2.116: One entry for each font, only those with Latin letters; which are monospaced; the choice to show only those
// v0.2.114: Initial release

namespace chrono_text {

namespace font_names {

// "Nimbus Sans [urw]": Qt names the maker when more than one made a font of that name.
QString withoutMaker(const QString &family);
// The font of which `family` is a weight, a width, a version with more signs or a region (`region`: JP, KR, SC, TC or HK), when `all` has
// it; else `family` itself.
QString mainFont(const QString &family, const QSet<QString> &all, const QString &region);

// Whether `family` is a font in `listed` with the name of a writing system behind it, as "IBM Plex Sans Thai Looped",
// "Noto Serif Bengali" or "Noto Sans Mono CJK JP", or with "Display", as "Noto Sans Display": the font in the list stands
// for it.
bool isCoveredByAListedFont(const QString &family, const QStringList &listed);

} // namespace font_names

// The fonts on this computer, with those of the program. Qt reads them once, at the first use; here they can be read again.
class InstalledFonts : public QObject
{
    Q_OBJECT

public:
    static InstalledFonts &instance();

    // The fonts to choose from: one entry for each font, without its makers, weights and regions, and only those that write
    // Latin letters and are no signs.
    const QStringList &families();
    // Whether the computer has it, also when it isn't among the fonts to choose from.
    bool isInstalled(const QString &family);
    // Whether all its letters are equally wide.
    bool isMonospaced(const QString &family);
    // Whether the lists of fonts show only those that are monospaced, in Settings and the Theme Editor alike.
    bool onlyMonospaced() const { return m_onlyMonospaced; }
    void setOnlyMonospaced(bool isOn);
    // Looks whether fonts were installed or removed since the last time.
    void readAgain();

signals:
    // The fonts were read again: a font that was missing can be there now.
    void changed();
    void onlyMonospacedChanged(bool isOn);

private:
    InstalledFonts() = default;

    void read();

    QStringList m_families;
    QSet<QString> m_installed;  // in lower case
    QHash<QString, bool> m_monospaced;
    bool m_onlyMonospaced = true;
};

} // namespace chrono_text
