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

#include "chrono/regional_formats/c_regional_formats.h"

#include <QWidget>

// --- Version ------------------------------------------------------------
// compare_sign.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

class CompareCommands;

// In the status bar, for as long as a comparison is in view: which difference the caret is at, how many there are, and how many lines are marked.
class CompareSign : public QWidget
{
    Q_OBJECT

public:
    explicit CompareSign(CompareCommands *compare);

    void setRegionalFormats(const CRegionalFormats &regionalFormats);
    const QString &text() const { return m_text; }

    QSize sizeHint() const override;
    // The window can be made narrower than the sign is.
    QSize minimumSizeHint() const override { return {0, 0}; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void read();

    CompareCommands *m_compare;
    CRegionalFormats m_regionalFormats;
    QString m_text;
};

} // namespace chrono_text
