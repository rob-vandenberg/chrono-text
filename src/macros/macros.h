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

#include "macro_step.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

class QAction;
class QSettings;

// --- Version ------------------------------------------------------------
// macros.h 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: The name of the last recording
// v0.2.106: Initial release

namespace chrono_text {

// A saved macro.
struct Macro {
    QString id;       // never shown; its keys are kept under it
    QString name;
    QString submenu;  // of the menu Macro, where it stands in one
    MacroSteps steps;
    bool operator==(const Macro &) const = default;
};

// The saved macros in the order in which they were saved, each with its menu item, and the last recording, which stays until the next one.
class Macros : public QObject
{
    Q_OBJECT

public:
    explicit Macros(QSettings *settings, QObject *parent = nullptr);

    const QList<Macro> &all() const { return m_macros; }
    void setAll(const QList<Macro> &macros);
    static QList<Macro> kept(const QSettings *settings);
    const Macro *find(const QString &id) const;
    const Macro *named(const QString &name) const;
    static QString newId();
    // What the last recording is called in the windows; no saved macro gets this name.
    static QString recordingName();
    // The name, or with a number behind it when it is taken: "Name (2)".
    static QString freeName(const QString &name, const QList<Macro> &macros);

    // Runs the macro; it has the keys of the macro.
    QAction *action(const QString &id) const { return m_actions.value(id); }

    static void write(QSettings &settings, const QList<Macro> &macros);

    const MacroSteps &recording() const { return m_recording; }
    bool isRecordingSaved() const { return m_isRecordingSaved; }
    // Kept at once, also for the next start.
    void setRecording(const MacroSteps &steps, bool isSaved = false);

signals:
    // Other macros, or the same with another name or other steps.
    void changed();
    void recordingChanged();
    // The menu item or the key of a macro was used.
    void chosen(const QString &id);

private:
    void showActions();

    QSettings *m_settings;
    QList<Macro> m_macros;
    QHash<QString, QAction *> m_actions;
    MacroSteps m_recording;
    bool m_isRecordingSaved = false;
};

} // namespace chrono_text
