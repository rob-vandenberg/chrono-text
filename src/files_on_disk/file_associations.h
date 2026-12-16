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

#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// file_associations.h 0.2.93

// --- Version history ----------------------------------------------------
// v0.2.93: Initial release

namespace chrono_text {

// Which program the desktop opens each kind of file in, as all Linux desktops keep it: in the files mimeapps.list. Only those of this user are changed.
namespace file_associations {

// The kinds of text (MIME types) that the desktop has for an extension; none when it only has a kind for something else, such as video, or for
// plain text in general. `isPlain`: plain text counts too.
QStringList kindsOf(const QString &extension, bool isPlain);

// The program a user chose for a kind, or else the one that the system has for it: the name of its desktop file. Empty: the desktop chooses.
QString programFor(const QString &kind);
// The name people know a program by.
QString nameOf(const QString &program);
// Whether the desktop knows this program at all.
bool isInstalled(const QString &program);

// Opens these kinds with the program from now on, and those no longer. The program that had a kind before stays behind it in the list, and gets it
// back. False: a file can't be read or written; it is as it was.
bool change(const QString &program, const QSet<QString> &added, const QSet<QString> &removed);

// Tells a desktop that doesn't look by itself.
void tellDesktop();

} // namespace file_associations

} // namespace chrono_text
