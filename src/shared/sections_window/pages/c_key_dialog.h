// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyDialog, in which the user presses the new key of a command, in every Chrono program.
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

#include "shared/sections_window/pages/c_key_question.h"

#include <QDialog>
#include <QKeySequence>

class QKeyEvent;
class QLabel;
class QPushButton;

// --- Version ------------------------------------------------------------
// c_key_dialog.h 0.2.113

// --- Version history ----------------------------------------------------
// v0.2.113: What is in the way of the key is bold, and orange or red
// v0.2.103: Initial release

// Shows the keys as they are pressed: one key, or two in a row; a third starts again. Every key counts, also Tab and Space; only Esc cancels, and
// Enter means OK once a key stands there. Nothing is taken without OK. What is in the way of the keys stands out: orange when OK can take the key
// away, red when the keys can't be used.
class CKeyDialog : public QDialog
{
    Q_OBJECT

public:
    CKeyDialog(const QString &action, CKeyQuestion::Judge judge, QWidget *parent);

    QKeySequence keys() const { return m_keys; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void take(const QKeyEvent &press);
    void showKeys();
    void colourTheProblem();
    void makeRoom();

    CKeyQuestion::Judge m_judge;
    QKeySequence m_keys;
    bool m_canBeUsed = true;
    QLabel *m_shown;
    QLabel *m_problem;
    QPushButton *m_ok;
};
