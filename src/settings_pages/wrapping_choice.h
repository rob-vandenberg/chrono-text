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

#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QCheckBox>
#include <QRadioButton>
#include <QStyleOptionButton>
#include <QStylePainter>

#include <algorithm>
#include <type_traits>

// --- Version ------------------------------------------------------------
// wrapping_choice.h 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.112: The underlined letters show only while Alt is held
// v0.2.98: Initial release

namespace chrono_text {

// A tick box or a round button that puts its words on more lines when its page has no room for them on one. With enough
// room it is an ordinary one.
template<typename Button>
class WrappingChoice : public Button
{
public:
    WrappingChoice()
    {
        QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        this->setSizePolicy(policy);
    }

    QSize sizeHint() const override { return {Button::sizeHint().width(), scaledSize(firstLine)}; }

    QSize minimumSizeHint() const override { return {std::min(scaledSize(narrowest), sizeHint().width()), scaledSize(firstLine)}; }

    bool hasHeightForWidth() const override { return true; }

    int heightForWidth(int width) const override
    {
        const int first = scaledSize(firstLine);
        return width >= sizeHint().width() ? first : std::max(first, first - this->fontMetrics().height() + wordsAt(width).height());
    }

protected:
    // The whole of its words can be clicked, also the lines below the first.
    bool hitButton(const QPoint &place) const override { return this->rect().contains(place); }

    void paintEvent(QPaintEvent *event) override
    {
        if (this->width() >= sizeHint().width()) {
            Button::paintEvent(event);
            return;
        }
        constexpr bool isRound = std::is_base_of_v<QRadioButton, Button>;
        QStylePainter painter(this);
        QStyleOptionButton option = onFirstLine(this->width());
        QStyleOptionButton sign = option;
        sign.rect = this->style()->subElementRect(isRound ? QStyle::SE_RadioButtonIndicator : QStyle::SE_CheckBoxIndicator, &option, this);
        painter.drawPrimitive(isRound ? QStyle::PE_IndicatorRadioButton : QStyle::PE_IndicatorCheckBox, sign);
        const QRect words = wordsAt(this->width());
        const bool showsLetter = this->style()->styleHint(QStyle::SH_UnderlineShortcut, &option, this) != 0;
        this->style()->drawItemText(&painter, words, showsLetter ? flags : flags | Qt::TextHideMnemonic, this->palette(), this->isEnabled(), this->text(), QPalette::WindowText);
        if (this->hasFocus() && (option.state & QStyle::State_KeyboardFocusChange) != 0) {
            QStyleOptionFocusRect focus;
            focus.QStyleOption::operator=(option);
            focus.rect = words;
            painter.drawPrimitive(QStyle::PE_FrameFocusRect, focus);
        }
    }

private:
    static constexpr int firstLine = 18;   // pixels at 100%, as CSettingsSection::addChoice() has them
    static constexpr int narrowest = 90;
    static constexpr int flags = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap | Qt::TextShowMnemonic;

    QStyleOptionButton onFirstLine(int width) const
    {
        QStyleOptionButton option;
        this->initStyleOption(&option);
        option.rect = QRect(0, 0, width, scaledSize(firstLine));
        return option;
    }

    // Where the words come in this width, on as many lines as they need.
    QRect wordsAt(int width) const
    {
        constexpr bool isRound = std::is_base_of_v<QRadioButton, Button>;
        const QStyleOptionButton option = onFirstLine(width);
        const QRect line = this->style()->subElementRect(isRound ? QStyle::SE_RadioButtonContents : QStyle::SE_CheckBoxContents, &option, this);
        constexpr int noEnd = 10000;
        const int above = (option.rect.height() - this->fontMetrics().height()) / 2;
        return this->fontMetrics().boundingRect(QRect(line.left(), above, line.width(), noEnd), flags, this->text());
    }
};

} // namespace chrono_text
