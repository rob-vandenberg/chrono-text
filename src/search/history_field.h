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

#include <QComboBox>
#include <QStringList>

// --- Version ------------------------------------------------------------
// history_field.h 0.1.50

// --- Version history ----------------------------------------------------
// v0.1.50: It tells when a text is cut off
// v0.1.45: Initial release

namespace chrono_text {

// A text field with the texts used last in its dropdown, the newest first. A text can hold line endings; the field and
// the list show each as a blank.
class HistoryField : public QComboBox
{
    Q_OBJECT

public:
    static constexpr int mostTexts = 10;

    explicit HistoryField(QWidget *parent = nullptr);

    QString text() const;
    void setText(const QString &text);
    const QStringList &history() const { return m_history; }
    void setHistory(const QStringList &texts);
    // Puts the text in the field in front of the list; the text itself and the caret in it stay.
    void remember();

signals:
    // A text was longer than the field can hold: only its first `kept` characters are in it.
    void cutOff(int kept);

protected:
    // Scrolling with the mouse wheel above the field never changes it.
    void wheelEvent(QWheelEvent *event) override;

private:
    void showHistory();
    void takeFromHistory(int index);

    QStringList m_history;
};

} // namespace chrono_text
