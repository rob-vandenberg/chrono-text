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
#include <QList>
#include <QString>

class QLabel;
class QPushButton;
class QScrollArea;

// --- Version ------------------------------------------------------------
// c_reassign_question.h 0.2.111

// --- Version history ----------------------------------------------------
// v0.2.111: Initial release

// Asks whether an action gets a key that is in use, and names every action that loses its key for it. Each sentence starts on a line of its own, and
// so does a name that doesn't fit behind the words before it. A long list of names scrolls.
class CReassignQuestion : public QDialog
{
    Q_OBJECT

public:
    CReassignQuestion(const QKeySequence &key, const QList<CKeyQuestion::Owner> &owners, const QString &action, const QString &title, QWidget *parent);

    // Everything it says, with the lines as they are shown.
    QString text() const;

private:
    // A sentence with the place of a name in it, "%1".
    struct Sentence {
        QString words;
        QString name;
    };

    QString lines(const Sentence &sentence, int width) const;
    void layOut();

    Sentence m_has;
    QString m_list;  // the names when there are more, each on its line
    Sentence m_question;
    QLabel *m_icon;
    QLabel *m_hasShown;
    QLabel *m_listShown;
    QScrollArea *m_scroll;
    QLabel *m_questionShown;
};
