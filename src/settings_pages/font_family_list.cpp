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

#include "settings_pages/font_family_list.h"

#include "documents/text_font.h"
#include "settings/installed_fonts.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QSettings>
#include <QAbstractItemView>
#include <QSignalBlocker>

// --- Version ------------------------------------------------------------
// font_family_list.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.119: The closed list is a fixed 180 px wide, the open list 300 px
// v0.2.116: Initial release

namespace chrono_text {

namespace {

constexpr int closedWidth = 180;  // pixels; a longer name is cut off
constexpr int openWidth = 300;

} // namespace

FontFamilyList::FontFamilyList(QComboBox *list, QCheckBox *onlyMonospaced, QSettings &settings)
    : QObject(list), m_list(list), m_onlyMonospaced(onlyMonospaced)
{
    m_list->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    setScaledFixedWidth(m_list, closedWidth);
    whenScaled(m_list, [list] { list->view()->setFixedWidth(scaledSize(openWidth)); });
    InstalledFonts &fonts = InstalledFonts::instance();
    m_onlyMonospaced->setChecked(fonts.onlyMonospaced());
    connect(m_onlyMonospaced, &QCheckBox::toggled, this, [&settings](bool isOn) {
        text_font::keepOnlyMonospaced(settings, isOn);
        InstalledFonts::instance().setOnlyMonospaced(isOn);
    });
    // The same in every list: also that of the other window follows.
    connect(&fonts, &InstalledFonts::onlyMonospacedChanged, this, [this](bool isOn) {
        const QSignalBlocker quiet(m_onlyMonospaced);
        m_onlyMonospaced->setChecked(isOn);
        fill();
    });
    connect(&fonts, &InstalledFonts::changed, this, &FontFamilyList::fill);
    // A font that is chosen stays in the list, also when it isn't monospaced.
    connect(m_list, &QComboBox::activated, this, [this] { m_family = chosen(); });
}

void FontFamilyList::show(const QString &family, const QString &first)
{
    m_family = family;
    m_first = first;
    fill();
}

QString FontFamilyList::chosen() const
{
    return m_list->currentData().toString();
}

void FontFamilyList::fill()
{
    const QSignalBlocker quiet(m_list);
    m_list->clear();
    if (!m_first.isEmpty())
        m_list->addItem(m_first, QString());
    InstalledFonts &fonts = InstalledFonts::instance();
    for (const QString &family : fonts.families()) {
        if (!fonts.onlyMonospaced() || fonts.isMonospaced(family))
            m_list->addItem(family, family);
    }
    int place = m_family.isEmpty() ? 0 : m_list->findData(m_family, Qt::UserRole, Qt::MatchFixedString);
    if (place < 0) {
        // The font in use is always there: at its own place when the computer has it, else at the top.
        place = m_first.isEmpty() ? 0 : 1;
        const bool isThere = fonts.isInstalled(m_family);
        while (isThere && place < m_list->count() && QString::compare(m_list->itemText(place), m_family, Qt::CaseInsensitive) < 0)
            ++place;
        m_list->insertItem(place, isThere ? m_family : QCoreApplication::translate("Settings", "%1 (not on this computer)").arg(m_family), m_family);
    }
    m_list->setCurrentIndex(place);
}

} // namespace chrono_text
