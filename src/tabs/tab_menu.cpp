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

#include "tabs/tab_menu.h"

#include "documents/document.h"

#include <QAction>
#include <QCoreApplication>
#include <QMenu>

#include <vector>

// --- Version ------------------------------------------------------------
// tab_menu.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v0.3.127: Move to New Instance and Open in New Instance
// v0.2.91: Print
// v0.2.89: File Manager, Terminal, Default Viewer, Rename and Move to Trash
// v0.2.84: The same menu for several tabs
// v0.2.83: Two texts side by side
// v0.2.82: Initial release

namespace chrono_text {

namespace {

// Pin and Unpin are in no other menu.
enum class Kind { Item, Submenu, Separator, Pin };
struct Line {
    int level = 0;
    Kind kind = Kind::Item;
    const char *text = "";
    Command command = Command::None;  // none: it comes later
};

const std::vector<Line> &lines()
{
    static const std::vector<Line> all{
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "&Close"), Command::Close},
        {0, Kind::Submenu, QT_TRANSLATE_NOOP("TabMenu", "Close &Multiple Tabs")},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Close All but &This"), Command::CloseAllButActive},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Close All but &Pinned"), Command::CloseAllButPinned},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Close All to the &Left"), Command::CloseAllToLeft},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Close All to the &Right"), Command::CloseAllToRight},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Close All &Unchanged"), Command::CloseAllUnchanged},
        {0, Kind::Pin},
        {0, Kind::Separator},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "&Save"), Command::Save},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Save &As..."), Command::SaveAs},
        {0, Kind::Submenu, QT_TRANSLATE_NOOP("TabMenu", "&Open into")},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "&File Manager"), Command::ShowInFileManager},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "&Terminal"), Command::OpenTerminal},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "&Default Viewer"), Command::OpenInDefaultViewer},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Re&name..."), Command::Rename},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Move to &Trash"), Command::MoveToTrash},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "R&eload"), Command::ReloadFromDisk},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "P&rint..."), Command::Print},
        {0, Kind::Separator},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Read-Onl&y"), Command::ReadOnlyCurrent},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Read-Only Permiss&ion"), Command::ReadOnlyPermission},
        {0, Kind::Separator},
        {0, Kind::Submenu, QT_TRANSLATE_NOOP("TabMenu", "Copy to Clip&board")},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Copy Full &Path"), Command::CopyFilePath},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Copy &Name"), Command::CopyFileName},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Copy &Folder"), Command::CopyFolder},
        {0, Kind::Submenu, QT_TRANSLATE_NOOP("TabMenu", "Mo&ve Document")},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Move to &Start"), Command::MoveTabToStart},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Move to &End"), Command::MoveTabToEnd},
        {1, Kind::Separator},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Move to Other &View"), Command::MoveToOtherView},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "&Clone to Other View"), Command::CloneToOtherView},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Move to New &Instance"), Command::MoveToNewInstance},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "&Open in New Instance"), Command::OpenInNewInstance},
        {0, Kind::Submenu, QT_TRANSLATE_NOOP("TabMenu", "App&ly Color to Tab")},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Apply Color &1"), Command::TabColor1},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Apply Color &2"), Command::TabColor2},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Apply Color &3"), Command::TabColor3},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Apply Color &4"), Command::TabColor4},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Apply Color &5"), Command::TabColor5},
        {1, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "&Remove Color"), Command::RemoveTabColor},
        {0, Kind::Separator},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Set as &First to Compare"), Command::CompareSetFirst},
        {0, Kind::Item, QT_TRANSLATE_NOOP("TabMenu", "Compare"), Command::CompareFiles},
    };
    return all;
}

QString translated(const char *text)
{
    return QCoreApplication::translate("TabMenu", text);
}

} // namespace

QMenu *openTabMenu(const TabMenuParts &parts)
{
    auto *menu = new QMenu(parts.window);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(QStringLiteral("tab-menu"));
    QMenu *submenu = nullptr;
    for (const Line &line : lines()) {
        QMenu *place = line.level == 0 ? menu : submenu;
        switch (line.kind) {
        case Kind::Separator:
            place->addSeparator();
            break;
        case Kind::Submenu:
            submenu = menu->addMenu(translated(line.text));
            break;
        case Kind::Pin: {
            const bool isPinned = parts.several ? parts.several->isPinned : parts.document->isPinned();
            QAction *pin = place->addAction(isPinned ? translated(QT_TRANSLATE_NOOP("TabMenu", "&Unpin")) : translated(QT_TRANSLATE_NOOP("TabMenu", "&Pin")));
            if (parts.several) {
                QObject::connect(pin, &QAction::triggered, parts.window, [pin = parts.several->pin, isPinned] { pin(!isPinned); });
                break;
            }
            QObject::connect(pin, &QAction::triggered, parts.document, [document = parts.document, isPinned] { document->setPinned(!isPinned); });
            break;
        }
        case Kind::Item: {
            QAction *item = place->addAction(translated(line.text));
            const auto found = parts.actions.find(line.command);
            if (found == parts.actions.end()) {
                item->setEnabled(false);
                break;
            }
            QAction *main = found->second;
            item->setIcon(main->icon());
            item->setEnabled(parts.several ? parts.several->isUsable(line.command) : main->isEnabled());
            if (main->isCheckable()) {
                item->setCheckable(true);
                item->setChecked(parts.several ? parts.several->isTicked(line.command) : main->isChecked());
            }
            if (parts.several) {
                QObject::connect(item, &QAction::triggered, parts.window, [run = parts.several->run, command = line.command] { run(command); });
                break;
            }
            QObject::connect(item, &QAction::triggered, main, &QAction::trigger);
            break;
        }
        }
    }
    menu->popup(parts.place);
    return menu;
}

} // namespace chrono_text
