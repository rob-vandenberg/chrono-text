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

#include "compare/compare_sign.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "compare/compare_commands.h"
#include "compare/comparisons.h"
#include "language_switch.h"

#include <QPainter>

// --- Version ------------------------------------------------------------
// compare_sign.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

constexpr int beside = 8;  // at 100%

} // namespace

CompareSign::CompareSign(CompareCommands *compare)
    : m_compare(compare)
{
    setObjectName(QStringLiteral("compare-sign"));
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    hide();
    connect(m_compare, &CompareCommands::changed, this, &CompareSign::read);
    showTranslated(this, [this] { read(); });
}

void CompareSign::setRegionalFormats(const CRegionalFormats &regionalFormats)
{
    m_regionalFormats = regionalFormats;
    read();
}

void CompareSign::read()
{
    const Comparison *comparison = m_compare->comparisons()->inView();
    setVisible(comparison != nullptr);
    if (comparison == nullptr)
        return;
    const auto number = [this](qint64 value) { return m_regionalFormats.number(static_cast<double>(value), 0); };
    const int here = m_compare->number();
    const Comparison::Counts &counts = comparison->counts();
    // The signs are those of the margin.
    QString text = tr("Difference %1 of %2").arg(here == 0 ? QStringLiteral("–") : number(here), number(static_cast<qint64>(comparison->differences().size())))
                   + QStringLiteral("    +%1  −%2  ≠%3  ↕%4").arg(number(counts.added), number(counts.removed), number(counts.changed), number(counts.moved));
    if (comparison->isOutdated())
        text += QStringLiteral("    ") + tr("Outdated");
    setToolTip(tr("Added lines: %1\nRemoved lines: %2\nChanged lines: %3\nMoved lines: %4").arg(number(counts.added), number(counts.removed), number(counts.changed), number(counts.moved))
               + (comparison->isOutdated() ? u'\n' + tr("The text was changed after it was compared. Compare makes it new.") : QString()));
    if (text == m_text)
        return;
    m_text = text;
    updateGeometry();
    update();
}

QSize CompareSign::sizeHint() const
{
    return {fontMetrics().horizontalAdvance(m_text) + 2 * scaledSize(beside), fontMetrics().height()};
}

void CompareSign::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setPen(palette().color(QPalette::WindowText));
    const QRect place = rect().adjusted(scaledSize(beside), 0, -scaledSize(beside), 0);
    // Eliding alone would also cut off a text that has just enough room: it adds up the widths of the signs from other fonts differently.
    const bool fits = fontMetrics().horizontalAdvance(m_text) <= place.width();
    painter.drawText(place, Qt::AlignVCenter | Qt::AlignLeft, fits ? m_text : fontMetrics().elidedText(m_text, Qt::ElideRight, place.width()));
}

} // namespace chrono_text
