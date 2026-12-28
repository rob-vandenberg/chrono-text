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

#include "compare/compare_settings.h"
#include "compare/comparison.h"
#include "menu_table.h"

#include <QObject>
#include <QPointer>

#include <functional>
#include <map>
#include <optional>

// --- Version ------------------------------------------------------------
// compare_commands.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

class QAction;
class QSettings;
class QWidget;

namespace chrono_text {

class Comparisons;
class DocumentTabs;
class FileCommands;
class TextStyler;

// The commands of View › Compare.
class CompareCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        TextStyler *styler;
        QWidget *window;
        QSettings *settings;  // may be null
    };
    CompareCommands(const Parts &parts, const std::map<Command, QAction *> &actions);

    bool run(Command command);

    Comparisons *comparisons() const { return m_comparisons; }
    const CompareSettings &settings() const { return m_settings; }
    void setSettings(const CompareSettings &settings);
    const CompareMenuTicks &ticks() const { return m_ticks; }
    // Compares again what is compared; false when the user cancelled that, and the ticks are as before.
    bool setTicks(const CompareMenuTicks &ticks);

    // The number of the difference at the caret, from 1; 0 above the first one.
    int number() const;
    void goTo(int difference);

signals:
    // Whether something is compared in view, or what the numbers of it are.
    void changed();
    void settingsChanged();
    void ticksChanged();

private:
    // Two documents to compare, the old one first.
    using Pair = std::array<Document *, 2>;
    // That which goes with the current one; null when no other is open.
    Document *partner() const;
    std::optional<Pair> pair();
    const ScintillaEditBase *shownArea(const Document *document) const;
    void compareFiles(bool isOfSelections);
    void compareOld(Comparison::Kind kind);
    void compareAgain(Comparison *comparison);
    // What is left of a comparison that finds no difference.
    void tellSame(Comparison::Kind kind, const std::array<QString, 2> &names, const Pair &pair, bool isOfSelections);
    bool mayCompare(const Pair &pair, bool warns);
    std::optional<ComparedLines> compared(const std::array<QByteArray, 2> &texts, const std::array<QString, 2> &names) const;
    void tell(const QString &text) const;
    void goOn(int step);
    void showUsable();
    int oldArea() const;

    Parts m_parts;
    const std::map<Command, QAction *> &m_actions;
    CompareSettings m_settings;
    CompareMenuTicks m_ticks;
    Comparisons *m_comparisons;
    bool m_isRunning = false;
};

} // namespace chrono_text
