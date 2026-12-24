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

#include <QByteArray>
#include <QLocalServer>
#include <QObject>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// single_instance.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The first instance may come to the front on Windows
// v1.2.162: Comment: the window is called Preferences
// v0.3.126: runAlongside: a window of its own, next to one that runs
// v0.0.12: A later start hands over the files it was given
// v0.0.7: Copied from Chrono IP Scanner 0.0.2

namespace chrono_text {

// One Chrono Text per person, unless the settings ask for more (cpp-application-requirements.md, section 17): the first start listens on a local connection
// only that person can use; a later start finds it, asks it to come to the front, and ends itself.
class SingleInstance : public QObject
{
    Q_OBJECT

public:
    explicit SingleInstance(const QString& name = defaultName(), QObject* parent = nullptr);

    // True when this is the only one running: it then listens for later starts. False when another one runs: it has
    // been handed this start's files to open, asked to come to the front with this start's activation token, and
    // this start should end.
    [[nodiscard]] bool becomeTheOnlyOne(const QByteArray& activationToken = {}, const QStringList& files = {});
    // For a start with a window of its own (Preferences › Files › Startup › More than one instance, or -multiInst): true when no other one
    // runs, and this one listens for later starts as becomeTheOnlyOne() does; false when another one runs, which is not told anything.
    [[nodiscard]] bool runAlongside();

    [[nodiscard]] static QString defaultName();

signals:
    // A later start was given these files to open (full paths).
    void openRequested(const QStringList& files);
    // A later start asked this one to come to the front. The token, when there is one, lets Wayland allow it.
    void showRequested(const QByteArray& activationToken);

private:
    void listen();

    QString m_name;
    QLocalServer* m_server = nullptr;
};

// Lets another start of this program come to the front: Windows allows that only to the program the person works with, or to whom that one allows it.
// Elsewhere nothing: Wayland has the token, and X11 needs no leave.
void letOtherComeForward();

} // namespace chrono_text
