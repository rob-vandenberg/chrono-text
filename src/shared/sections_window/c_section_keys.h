// SPDX-License-Identifier: AGPL-3.0-only
//
// CSectionKeys, the keys of the windows with sections of every Chrono program.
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

#include <QKeySequence>
#include <QList>
#include <QObject>

class QKeyEvent;
class QWidget;

// --- Version ------------------------------------------------------------
// c_section_keys.h 0.0.36

// --- Version history ----------------------------------------------------
// v0.0.36: Initial release

// The keys of a window with sections: to the search field, and to the previous and the next section. They work from
// everywhere in the window, also from a field, except that a dropdown and a number field keep PgUp and PgDn. A program
// may let the user change them; none of them may be a key that isReserved() names.
class CSectionKeys : public QObject
{
    Q_OBJECT

public:
    struct Keys {
        QList<QKeySequence> search{QKeySequence(Qt::Key_F3), QKeySequence(QKeyCombination(Qt::ControlModifier, Qt::Key_F))};
        QList<QKeySequence> previous{QKeySequence(Qt::Key_PageUp)};
        QList<QKeySequence> next{QKeySequence(Qt::Key_PageDown)};
    };

    // Works in `window`, and goes with it.
    explicit CSectionKeys(QWidget *window);

    void setKeys(const Keys &keys);
    // Whether the window, its fields or typing need the key.
    static bool isReserved(const QKeySequence &key);

signals:
    void searchAsked();
    // -1 to the previous section, 1 to the next.
    void stepAsked(int step);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool use(const QKeySequence &key);

    QWidget *m_window;
    Keys m_keys;
};
