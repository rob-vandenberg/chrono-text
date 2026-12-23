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

#include "chrono/dialog/c_wrapped_label.h"

// --- Version ------------------------------------------------------------
// result_line.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: A message can wrap, in a window with fields
// v0.1.45: Initial release

namespace chrono_text {

// The bottom line of Find and Replace: the result of the last action, shortened when it doesn't fit.
class ResultLine : public CWrappedLabel
{
    Q_OBJECT

public:
    enum class Kind { Information, Wrapped, Problem };

    explicit ResultLine(QWidget *parent = nullptr);

    // `reason` is the tooltip; without one, a shortened message has its whole text there.
    void show(Kind kind, const QString &message, const QString &reason = {});
    void clearMessage();
    // The whole message, on as many lines as it needs, in place of a shortened one.
    void setWrapping();
    const QString &message() const { return m_message; }

    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void fit();
    void showColour();

    Kind m_kind = Kind::Information;
    QString m_message;
    QString m_reason;
    bool m_isColouring = false;
};

} // namespace chrono_text
