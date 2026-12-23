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

#include "completion/known_words.h"

#include <QColor>
#include <QFrame>

#include <optional>

class QLabel;
class QToolButton;

// --- Version ------------------------------------------------------------
// parameter_box.h 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: Follows light and dark
// v0.2.100: The place of the present parameter, for the Theme Editor
// v0.2.99: The colors of the theme
// v0.2.79: Initial release

namespace chrono_text {

// How a function is called: its result, name and parameters, with the present one bold. Like the list it is a part of the window, and never takes the keyboard.
class ParameterBox : public QFrame
{
    Q_OBJECT

public:
    explicit ParameterBox(QWidget *window);

    // An empty colour is that of a tooltip; the present parameter then has that of the other text.
    void setColors(const std::optional<QColor> &text, const std::optional<QColor> &background, const std::optional<QColor> &parameter);
    void showForm(const KnownWord &function, const KnownWords &words, int form, int parameter);
    // Above `line`, the line of the caret in the window, or below it where there is no room above.
    void placeAt(const QRect &line);
    QString text() const;  // as HTML
    // Of the present parameter, in a call that takes one line.
    QRect placeOfParameter() const;

signals:
    void otherFormAsked(int step);

protected:
    void changeEvent(QEvent *event) override;

private:
    void showCall();
    void showColors();

    QString m_form;  // as HTML, without colours
    // Of the theme; without them those of a tooltip.
    std::optional<QColor> m_textColor;
    std::optional<QColor> m_backgroundColor;
    std::optional<QColor> m_parameterColor;
    QLabel *m_count;
    QLabel *m_call;
    QLabel *m_description;
    QToolButton *m_previous;
    QToolButton *m_next;
};

} // namespace chrono_text
