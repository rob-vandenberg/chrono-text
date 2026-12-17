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

#include <QFont>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QLocale>
#include <QLibrary>
#include <QRegularExpression>

// --- Version ------------------------------------------------------------
// installed_fonts.cpp 0.2.118

// --- Version history ----------------------------------------------------
// v0.2.118: Fonts for Chinese, Japanese and Korean and Display fonts of a listed font have no entry of their own
// v0.2.117: A font for one writing system of a listed font has no entry of its own
// v0.2.116: One entry for each font, only those with Latin letters; which are monospaced; the choice to show only those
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

namespace font_names {

QString withoutMaker(const QString &family)
{
    static const QRegularExpression maker(QStringLiteral(" \\[[^\\]]*\\]$"));
    return QString(family).remove(maker);
}

} // namespace font_names

namespace {

// The region of the fonts for Chinese, Japanese and Korean that fits the language of the computer.
QString ownRegion()
{
    const QLocale locale = QLocale::system();
    switch (locale.language()) {
    case QLocale::Japanese:
        return QStringLiteral("JP");
    case QLocale::Korean:
        return QStringLiteral("KR");
    case QLocale::Chinese:
        if (locale.territory() == QLocale::HongKong)
            return QStringLiteral("HK");
        return locale.script() == QLocale::TraditionalChineseScript || locale.territory() == QLocale::Taiwan ? QStringLiteral("TC") : QStringLiteral("SC");
    default:
        return QStringLiteral("JP");
    }
}

} // namespace

bool font_names::isCoveredByAListedFont(const QString &family, const QStringList &listed)
{
    // The writing systems, CJK with or without its region ("CJK JP"), and Display, the same letters for large sizes.
    static const QStringList systems{QStringLiteral("CJK"),       QStringLiteral("Display"),
                                     QStringLiteral("Arabic"),    QStringLiteral("Armenian"),  QStringLiteral("Bengali"),  QStringLiteral("Cherokee"),
                                     QStringLiteral("Cyrillic"),  QStringLiteral("Devanagari"), QStringLiteral("Ethiopic"), QStringLiteral("Georgian"),
                                     QStringLiteral("Greek"),     QStringLiteral("Gujarati"),  QStringLiteral("Gurmukhi"), QStringLiteral("Hebrew"),
                                     QStringLiteral("Japanese"),  QStringLiteral("Kannada"),   QStringLiteral("Khmer"),    QStringLiteral("Korean"),
                                     QStringLiteral("Lao"),       QStringLiteral("Malayalam"), QStringLiteral("Myanmar"),  QStringLiteral("Oriya"),
                                     QStringLiteral("Sinhala"),   QStringLiteral("Syriac"),    QStringLiteral("Tamil"),    QStringLiteral("Telugu"),
                                     QStringLiteral("Thaana"),    QStringLiteral("Thai"),      QStringLiteral("Tibetan"),  QStringLiteral("Vietnamese")};
    for (const QString &system : systems) {
        // The word, alone or with more words behind it ("Thai Looped", "Arabic UI", "CJK JP").
        for (qsizetype at = family.indexOf(QLatin1Char(' ') + system); at > 0; at = family.indexOf(QLatin1Char(' ') + system, at + 1)) {
            const qsizetype end = at + 1 + system.size();
            if ((end == family.size() || family.at(end) == QLatin1Char(' ')) && listed.contains(family.left(at)))
                return true;
        }
    }
    return false;
}

QString font_names::mainFont(const QString &family, const QSet<QString> &all, const QString &region)
{
    static const QRegularExpression weight(QStringLiteral("^(.*) (?:Thin|ExtLt|ExtraLight|UltraLight|Light|SemiLight|SemiLt|Book|Text|Medium|Medm|SemiBold|SmBld|"
                                                          "DemiBold|ExtraBold|ExtBd|Black|Heavy|Hairline|Var|Cond|Condensed|SemiCondensed|ExtraCondensed)$"));
    QString main = family;
    QString shorter = family;
    for (QRegularExpressionMatch match = weight.match(shorter); match.hasMatch(); match = weight.match(shorter)) {
        shorter = match.captured(1);
        if (all.contains(shorter))
            main = shorter;
    }
    if (main != family)
        return main;
    // Cascadia with more signs.
    static const QRegularExpression moreSigns(QStringLiteral("^(.*) (?:NF|PL)$"));
    if (const QString plain = moreSigns.match(family).captured(1); !plain.isEmpty() && all.contains(plain))
        return plain;
    static const QRegularExpression regional(QStringLiteral("^(.* CJK) (?:HK|JP|KR|SC|TC)$"));
    if (const QString base = regional.match(family).captured(1); !base.isEmpty() && all.contains(base + ' ' + region))
        return base + ' ' + region;
    return family;
}

InstalledFonts &InstalledFonts::instance()
{
    static InstalledFonts fonts;
    return fonts;
}

const QStringList &InstalledFonts::families()
{
    if (m_installed.isEmpty())
        read();
    return m_families;
}

bool InstalledFonts::isInstalled(const QString &family)
{
    if (m_installed.isEmpty())
        read();
    return m_installed.contains(family.toLower());
}

bool InstalledFonts::isMonospaced(const QString &family)
{
    if (const auto known = m_monospaced.constFind(family); known != m_monospaced.cend())
        return *known;
    // Qt's own answer misses some, as Noto Sans Mono; a narrow and a wide letter tell.
    const QFontMetricsF metrics{QFont(family)};
    const qreal narrow = metrics.horizontalAdvance(QLatin1Char('i'));
    const bool isEven = narrow > 0 && qFuzzyCompare(narrow, metrics.horizontalAdvance(QLatin1Char('W')));
    m_monospaced.insert(family, isEven);
    return isEven;
}

void InstalledFonts::setOnlyMonospaced(bool isOn)
{
    if (isOn == m_onlyMonospaced)
        return;
    m_onlyMonospaced = isOn;
    emit onlyMonospacedChanged(isOn);
}

void InstalledFonts::read()
{
    // The copies of exact_font.h are nothing to choose.
    static const QRegularExpression copy(QStringLiteral("^Noto Sans( Mono)? \\d+u\\b"));
    QStringList names;
    for (const QString &family : QFontDatabase::families()) {
        const QString name = font_names::withoutMaker(family);
        if (!copy.match(name).hasMatch() && !names.contains(name))
            names.append(name);
    }
    const QSet<QString> all(names.cbegin(), names.cend());
    const QString region = ownRegion();
    m_families.clear();
    m_installed.clear();
    for (const QString &name : names) {
        m_installed.insert(name.toLower());
        const QList<QFontDatabase::WritingSystem> writes = QFontDatabase::writingSystems(name);
        if (!writes.contains(QFontDatabase::Latin) || writes.contains(QFontDatabase::Symbol))
            continue;
        if (const QString main = font_names::mainFont(name, all, region); !m_families.contains(main))
            m_families.append(main);
    }
    const QStringList listed = m_families;
    m_families.removeIf([&listed](const QString &family) { return font_names::isCoveredByAListedFont(family, listed); });
    m_families.sort(Qt::CaseInsensitive);
}

void InstalledFonts::readAgain()
{
    if (!findAgain())
        return;
    // Qt forgets its list when one of the program's own fonts goes, and makes it anew with the others.
    QFontDatabase::removeApplicationFont(QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/NotoSansMono-Regular.ttf")));
    m_families.clear();
    m_installed.clear();
    m_monospaced.clear();
    emit changed();
}

} // namespace chrono_text
