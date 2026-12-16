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

#include "settings_pages/margins_page.h"

#include "documents/text_styler.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// margins_page.cpp 0.2.81

// --- Version history ----------------------------------------------------
// v0.2.81: Distraction free works
// v0.2.80: The signs to fold work
// v0.2.70: Bookmarks and changed lines
// v0.1.66: Import and Export
// v0.0.42: "Dynamic width" and "Constant width", without a label
// v0.0.40: Initial release

namespace chrono_text {

namespace {

constexpr int longestEdgeText = 100;

} // namespace

MarginsPage::MarginsPage(TextStyler &styler, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Margins"), {QStringLiteral("Margins/Border/Edge")})
    , m_styler(styler)
    , m_settings(settings)
    , m_saved(styler.look().margins)
{
    QVBoxLayout *numbers = group(QT_TRANSLATE_NOOP("Settings", "Line numbers"));
    m_lineNumbers = tick(numbers, QT_TRANSLATE_NOOP("Settings", "Show line numbers"));
    m_width = shortChoice(numbers, nullptr,
                          {QT_TRANSLATE_NOOP("Settings", "Dynamic width"), QT_TRANSLATE_NOOP("Settings", "Constant width")}, 0, Place::Indented);
    QVBoxLayout *marks = group(QT_TRANSLATE_NOOP("Settings", "Margin marks"));
    m_bookmarks = tick(marks, QT_TRANSLATE_NOOP("Settings", "Show bookmarks"));
    m_changesInMargin = tick(marks, QT_TRANSLATE_NOOP("Settings", "Show changed lines in the margin"));
    m_changesInText = tick(marks, QT_TRANSLATE_NOOP("Settings", "Show changed lines in the text"));
    QVBoxLayout *folding = group(QT_TRANSLATE_NOOP("Settings", "Folding"));
    m_foldSigns = choice(folding,
           {QT_TRANSLATE_NOOP("Settings", "Simple"), QT_TRANSLATE_NOOP("Settings", "Arrow"), QT_TRANSLATE_NOOP("Settings", "Circle"),
            QT_TRANSLATE_NOOP("Settings", "Box"), QT_TRANSLATE_NOOP("Settings", "None")},
           MarginsLook().foldSigns);
    QVBoxLayout *edge = group(QT_TRANSLATE_NOOP("Settings", "Vertical edge"));
    m_edge = field(edge, QT_TRANSLATE_NOOP("Settings", "Columns, separated by spaces:"));
    m_edge->setMaxLength(longestEdgeText);
    m_edge->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9 ]*")), m_edge));
    m_beyondEdge = tick(edge, QT_TRANSLATE_NOOP("Settings", "Color the background beyond it instead of a line"), false, Place::Indented);
    QVBoxLayout *space = group(QT_TRANSLATE_NOOP("Settings", "Space around the text"));
    const char *pixels = QT_TRANSLATE_NOOP("Settings", "px");
    m_left = number(space, QT_TRANSLATE_NOOP("Settings", "Left:"), pixels, 0, MarginsLook::widestSpace, 0);
    m_right = number(space, QT_TRANSLATE_NOOP("Settings", "Right:"), pixels, 0, MarginsLook::widestSpace, 0);
    m_border = number(space, QT_TRANSLATE_NOOP("Settings", "Border:"), pixels, 0, MarginsLook::widestSpace, 0);
    QVBoxLayout *distraction = group(QT_TRANSLATE_NOOP("Settings", "Distraction free"));
    m_emptyPart = list(distraction, QT_TRANSLATE_NOOP("Settings", "Empty part at each side:"), {"1/3", "1/4", "1/5", "1/6", "1/7", "1/8", "1/9"}, 1,
         QT_TRANSLATE_NOOP("Settings", "of the width"));

    use(m_saved);
    connect(m_lineNumbers, &QCheckBox::toggled, this, &MarginsPage::take);
    connect(m_width, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
    connect(m_foldSigns, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
    for (QCheckBox *box : {m_bookmarks, m_changesInMargin, m_changesInText})
        connect(box, &QCheckBox::toggled, this, &MarginsPage::take);
    connect(m_edge, &QLineEdit::textChanged, this, &MarginsPage::take);
    connect(m_beyondEdge, &QCheckBox::toggled, this, &MarginsPage::take);
    connect(m_emptyPart, &QComboBox::currentIndexChanged, this, &MarginsPage::take);
    for (QSpinBox *box : {m_left, m_right, m_border})
        connect(box, &QSpinBox::valueChanged, this, &MarginsPage::take);
}

bool MarginsPage::hasChanges() const
{
    return m_styler.look().margins != m_saved;
}

void MarginsPage::save()
{
    m_saved = m_styler.look().margins;
    keepMarginsLook(m_settings, m_saved);
}

void MarginsPage::revert()
{
    use(m_saved);
}

void MarginsPage::write(QSettings &settings) const
{
    keepMarginsLook(settings, m_styler.look().margins);
}

void MarginsPage::load(const QSettings &settings)
{
    use(keptTextLook(&settings).margins);
}

void MarginsPage::restoreDefaults()
{
    use({});
}

void MarginsPage::use(const MarginsLook &look)
{
    m_isShowing = true;
    m_lineNumbers->setChecked(look.showsLineNumbers);
    m_width->button(look.hasConstantWidth ? 1 : 0)->setChecked(true);
    m_bookmarks->setChecked(look.showsBookmarks);
    m_changesInMargin->setChecked(look.showsChangesInMargin);
    m_changesInText->setChecked(look.showsChangesInText);
    m_edge->setText(look.edgeColumns);
    m_beyondEdge->setChecked(look.colorsBeyondEdge);
    m_left->setValue(look.leftSpace);
    m_right->setValue(look.rightSpace);
    m_border->setValue(look.border);
    m_foldSigns->button(look.foldSigns)->setChecked(true);
    m_emptyPart->setCurrentIndex(look.distractionFreePart - MarginsLook::largestPart);
    m_isShowing = false;
    take();
}

void MarginsPage::take()
{
    if (m_isShowing)
        return;
    TextLook look = m_styler.look();
    look.margins = {m_lineNumbers->isChecked(), m_width->checkedId() == 1, m_bookmarks->isChecked(),
                    m_changesInMargin->isChecked(), m_changesInText->isChecked(), m_edge->text(), m_beyondEdge->isChecked(),
                    m_left->value(), m_right->value(), m_border->value(), m_foldSigns->checkedId(), m_emptyPart->currentIndex() + MarginsLook::largestPart};
    setUsable(m_width, look.margins.showsLineNumbers);
    setUsable(m_beyondEdge, !edgeColumns(look.margins.edgeColumns).isEmpty());
    m_styler.setLook(look);
    emit changed();
}

} // namespace chrono_text
