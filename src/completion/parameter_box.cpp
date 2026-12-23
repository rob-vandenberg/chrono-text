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

#include "completion/parameter_box.h"

#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono/look/window_colours.h"

#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QPalette>
#include <QTextDocumentFragment>
#include <QToolButton>

#include <algorithm>

// --- Version ------------------------------------------------------------
// parameter_box.cpp 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: The colours of a tooltip where the theme gives none
// v1.0.133: Uses the Chrono C++ library
// v0.2.100: The place of the present parameter, for the Theme Editor
// v0.2.99: The colors of the theme
// v0.2.79: Initial release

namespace chrono_text {

ParameterBox::ParameterBox(QWidget *window)
    : QFrame(window)
    , m_count(new QLabel)
    , m_call(new QLabel)
    , m_description(new QLabel)
    , m_previous(new QToolButton)
    , m_next(new QToolButton)
{
    setObjectName(QStringLiteral("parameterBox"));
    setFrameShape(QFrame::StyledPanel);
    setAutoFillBackground(true);
    setFocusPolicy(Qt::NoFocus);
    auto *grid = new QGridLayout(this);
    constexpr int around = 4;
    setScaledMargins(grid, QMargins(around, 2, around, 2));
    grid->setHorizontalSpacing(0);
    grid->setVerticalSpacing(0);
    constexpr int callColumn = 3;
    m_previous->setArrowType(Qt::UpArrow);
    m_next->setArrowType(Qt::DownArrow);
    int column = 0;
    for (QWidget *each : {static_cast<QWidget *>(m_previous), static_cast<QWidget *>(m_count), static_cast<QWidget *>(m_next), static_cast<QWidget *>(m_call)})
        grid->addWidget(each, 0, column++, Qt::AlignTop);
    grid->addWidget(m_description, 1, callColumn);
    grid->setColumnStretch(callColumn, 1);
    for (QToolButton *button : {m_previous, m_next}) {
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::NoFocus);
        constexpr int size = 12;
        setScaledIconSize(button, size);
        connect(button, &QToolButton::clicked, this, [this, step = button == m_next ? 1 : -1] { emit otherFormAsked(step); });
    }
    m_call->setTextFormat(Qt::RichText);
    m_description->setTextFormat(Qt::PlainText);
    for (QLabel *label : {m_call, m_description})
        label->setWordWrap(true);
    hide();
}

void ParameterBox::setColors(const std::optional<QColor> &text, const std::optional<QColor> &background, const std::optional<QColor> &parameter)
{
    m_textColor = text;
    m_backgroundColor = background;
    m_parameterColor = parameter;
    showColors();
    showCall();
}

void ParameterBox::changeEvent(QEvent *event)
{
    QFrame::changeEvent(event);
    // Light and dark each have their own tooltip, also with the same theme for the text.
    if (event->type() == QEvent::PaletteChange)
        showColors();
}

void ParameterBox::showColors()
{
    const ColourTable &colours = coloursOf(this);
    QPalette palette;
    for (const QPalette::ColorRole role : {QPalette::WindowText, QPalette::ButtonText})
        palette.setColor(role, m_textColor.value_or(colours.colour(ColourRole::TooltipText)));
    for (const QPalette::ColorRole role : {QPalette::Window, QPalette::Button})
        palette.setColor(role, m_backgroundColor.value_or(colours.colour(ColourRole::TooltipBackground)));
    setPalette(palette);  // changes nothing the second time, so it ends there
}

void ParameterBox::showCall()
{
    // The only bold text is the present parameter.
    QString call = m_form;
    if (m_parameterColor)
        call.replace(QLatin1String("<b>"), QStringLiteral("<b style=\"color:%1\">").arg(m_parameterColor->name()));
    m_call->setText(call);
}

void ParameterBox::showForm(const KnownWord &function, const KnownWords &words, int form, int parameter)
{
    const FunctionForm &shown = function.forms[static_cast<std::size_t>(form)];
    QStringList parameters;
    const qsizetype last = shown.parameters.size() - 1;
    for (qsizetype index = 0; index <= last; ++index) {
        const QString name = shown.parameters[index].toHtmlEscaped();
        // The last one can stand for any number of them.
        const bool isPresent = index == parameter || (index == last && parameter > last && shown.parameters[index].contains(QStringLiteral("...")));
        parameters += isPresent ? QStringLiteral("<b>%1</b>").arg(name) : name;
    }
    const QString result = shown.result.isEmpty() ? QString() : shown.result.toHtmlEscaped() + u' ';
    m_form = result + function.name.toHtmlEscaped() + QString(words.start).toHtmlEscaped() + parameters.join(QString(words.separator).toHtmlEscaped() + u' ')
                    + QString(words.stop).toHtmlEscaped();
    showCall();
    constexpr qsizetype longest = 1500;  // characters of an explanation
    m_description->setText(shown.description.size() > longest ? shown.description.left(longest) + QStringLiteral("...") : shown.description.trimmed());
    m_description->setVisible(!shown.description.isEmpty());
    const bool hasMore = function.forms.size() > 1;
    m_count->setText(tr("%1 of %2").arg(form + 1).arg(function.forms.size()));
    for (QWidget *each : {static_cast<QWidget *>(m_previous), static_cast<QWidget *>(m_count), static_cast<QWidget *>(m_next)})
        each->setVisible(hasMore);
}

QRect ParameterBox::placeOfParameter() const
{
    const QStringList parts = QString(m_form).replace(QStringLiteral("</b>"), QStringLiteral("<b>")).split(QStringLiteral("<b>"));
    if (parts.size() < 3)
        return {};
    const auto plain = [](const QString &html) { return QTextDocumentFragment::fromHtml(QStringLiteral("<pre>") + html + QStringLiteral("</pre>")).toPlainText(); };
    QFont bold = m_call->font();
    bold.setBold(true);
    const int before = m_call->fontMetrics().horizontalAdvance(plain(parts[0]));
    const int width = QFontMetrics(bold).horizontalAdvance(plain(parts[1]));
    return {m_call->x() + before, m_call->y(), width, m_call->height()};
}

QString ParameterBox::text() const
{
    return m_form;
}

void ParameterBox::placeAt(const QRect &line)
{
    constexpr int widest = 600;
    const QRect inside = parentWidget()->rect();
    const int most = std::min(scaledSize(widest), inside.width());
    // As wide as the longest line of it, as far as that goes.
    const auto wanted = [](const QLabel *label) {
        if (label->isHidden() || label->text().isEmpty())
            return 0;
        QLabel oneLine(label->text());
        oneLine.setFont(label->font());
        oneLine.setTextFormat(label->textFormat());
        return oneLine.sizeHint().width();
    };
    const QMargins margins = layout()->contentsMargins();
    int width = std::max(wanted(m_call), wanted(m_description)) + 2;
    const int arrows = m_count->isHidden() ? 0 : m_previous->sizeHint().width() + m_count->sizeHint().width() + m_next->sizeHint().width();
    const int around = margins.left() + margins.right() + 2 * frameWidth() + arrows;
    width = std::min(width + around, most);
    const auto heightOf = [textWidth = width - around](const QLabel *label) { return label->isHidden() ? 0 : label->heightForWidth(textWidth); };
    const int firstRow = std::max(heightOf(m_call), m_count->isHidden() ? 0 : std::max(m_count->sizeHint().height(), m_next->sizeHint().height()));
    const int needed = firstRow + heightOf(m_description) + margins.top() + margins.bottom() + 2 * frameWidth();
    const int above = line.top() - inside.top();
    const int below = inside.bottom() - line.bottom();
    const bool isAbove = needed <= above || above >= below;
    const int height = std::min(needed, std::max(isAbove ? above : below, 1));
    const int x = std::clamp(line.left(), inside.left(), std::max(inside.left(), inside.right() + 1 - width));
    setGeometry(x, isAbove ? line.top() - height : line.bottom() + 1, width, height);
    show();
    raise();
}

} // namespace chrono_text
