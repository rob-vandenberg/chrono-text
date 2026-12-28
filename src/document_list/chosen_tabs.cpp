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

#include "document_list/chosen_tabs.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "files_on_disk/shown_path.h"

#include <QAction>
#include <QClipboard>
#include <QGuiApplication>

#include <algorithm>
#include <memory>
#include <ranges>

// --- Version ------------------------------------------------------------
// chosen_tabs.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.174: Paths are shown as Windows writes them
// v0.3.127: Move to New Instance and Open in New Instance are for one tab
// v0.2.91: Print is for one tab
// v0.2.89: Commands for one file only
// v0.2.84: Initial release

namespace chrono_text {

ChosenTabs::ChosenTabs(const Parts &parts, const Tabs &chosen)
    : m_parts(parts)
    , m_chosen(chosen)
{
}

SeveralTabs ChosenTabs::menuFor(const Parts &parts, const Tabs &chosen)
{
    const std::shared_ptr<const ChosenTabs> tabs(new ChosenTabs(parts, chosen));
    const std::vector<Document *> all = tabs->documents();
    return {.isUsable = [tabs](Command command) { return tabs->isUsable(command); },
            .isTicked = [tabs](Command command) { return tabs->isTicked(command); },
            .run = [tabs](Command command) { tabs->run(command); },
            .isPinned = std::all_of(all.begin(), all.end(), [](const Document *document) { return document->isPinned(); }),
            .pin = [tabs](bool isPinned) {
                for (Document *document : tabs->documents())
                    document->setPinned(isPinned);
            }};
}

std::vector<std::pair<Document *, int>> ChosenTabs::open() const
{
    std::vector<std::pair<Document *, int>> open;
    for (const auto &[document, area] : m_chosen) {
        if (!document.isNull() && m_parts.tabs->textAreaOf(document, area) != nullptr)
            open.emplace_back(document, area);
    }
    return open;
}

std::vector<Document *> ChosenTabs::documents() const
{
    std::vector<Document *> all;
    for (const auto &[document, area] : open()) {
        if (std::find(all.begin(), all.end(), document) == all.end())
            all.push_back(document);
    }
    return all;
}

bool ChosenTabs::isUsable(Command command) const
{
    switch (command) {
    case Command::CloseAllToLeft:
    case Command::CloseAllToRight:
    case Command::ShowInFileManager:
    case Command::OpenTerminal:
    case Command::OpenInDefaultViewer:
    case Command::Rename:
    case Command::MoveToTrash:
    case Command::Print:
    case Command::MoveToNewInstance:
    case Command::OpenInNewInstance:
    case Command::CompareSetFirst:
    case Command::CompareFiles:
        return false;  // of which one?
    case Command::ReloadFromDisk:
    case Command::ReadOnlyPermission: {
        const std::vector<Document *> all = documents();
        return std::any_of(all.begin(), all.end(), [](const Document *document) { return !document->isNew(); });
    }
    case Command::MoveToOtherView:
    case Command::CloneToOtherView: {
        const std::vector<Document *> all = documents();
        return std::none_of(all.begin(), all.end(), [this](const Document *document) { return m_parts.tabs->isFixed(document); });
    }
    case Command::MoveTabToStart:
    case Command::MoveTabToEnd:
        return true;
    default:
        return command != Command::None;
    }
}

bool ChosenTabs::isTicked(Command command) const
{
    const std::vector<Document *> all = documents();
    return std::all_of(all.begin(), all.end(), [command](const Document *document) {
        return command == Command::ReadOnlyPermission ? document->isReadOnlyOnDisk() : command == Command::ReadOnlyCurrent && document->isReadOnly();
    });
}

void ChosenTabs::forEachTab(const std::function<void(Document *)> &run) const
{
    DocumentTabs *tabs = m_parts.tabs;
    const QPointer<Document> before = tabs->current();
    const int areaBefore = tabs->areaInUse();
    for (const auto &[document, area] : open()) {
        tabs->setCurrent(document, area);
        run(document);
    }
    if (!before.isNull())
        tabs->setCurrent(before, areaBefore);
}

void ChosenTabs::copy(Command command) const
{
    QStringList lines;
    for (const Document *document : documents()) {
        const QString line = command == Command::CopyFileName || (command == Command::CopyFilePath && document->isNew()) ? document->displayName()
            : command == Command::CopyFilePath                                                                         ? shownPath(document->path())
                                                                                                                       : shownPath(m_parts.folderOf(*document));
        // Files of one folder give it once.
        if (command != Command::CopyFolder || !lines.contains(line))
            lines += line;
    }
    QGuiApplication::clipboard()->setText(lines.join(u'\n'));
}

void ChosenTabs::closeOthers() const
{
    const std::vector<std::pair<Document *, int>> chosen = open();
    std::vector<std::pair<Document *, int>> others;
    for (int area = 0; area < 2; ++area) {
        for (Document *document : m_parts.tabs->documentsIn(area)) {
            if (std::find(chosen.begin(), chosen.end(), std::pair(document, area)) == chosen.end())
                others.emplace_back(document, area);
        }
    }
    if (!others.empty())
        m_parts.files->closeTabs(others);
}

// They keep the order they have among each other.
void ChosenTabs::moveWithin(bool isToStart) const
{
    DocumentTabs *tabs = m_parts.tabs;
    const std::vector<std::pair<Document *, int>> chosen = open();
    const int before = tabs->areaInUse();
    for (int area = 0; area < 2; ++area) {
        std::vector<Document *> here;
        for (Document *document : tabs->documentsIn(area)) {
            if (std::find(chosen.begin(), chosen.end(), std::pair(document, area)) != chosen.end())
                here.push_back(document);
        }
        if (here.empty())
            continue;
        tabs->useArea(area);
        if (isToStart)
            std::ranges::reverse(here);
        const int last = static_cast<int>(tabs->documentsIn(area).size()) - 1;
        for (Document *document : here)
            tabs->move(document, isToStart ? 0 : last);
    }
    tabs->useArea(before);
}

void ChosenTabs::run(Command command) const
{
    DocumentTabs *tabs = m_parts.tabs;
    FileCommands *files = m_parts.files;
    switch (command) {
    case Command::Close:
        files->closeTabs(open());
        return;
    case Command::CloseAllButActive:
        closeOthers();
        return;
    case Command::Save:
    case Command::SaveAs: {
        bool isGoingOn = true;
        // The user sees which file a Save As window is for. Cancel ends it.
        std::vector<Document *> done;
        forEachTab([&](Document *document) {
            if (!isGoingOn || std::find(done.begin(), done.end(), document) != done.end())
                return;
            done.push_back(document);
            isGoingOn = command == Command::Save ? files->save(document) : files->saveAs(document);
        });
        return;
    }
    case Command::ReloadFromDisk:
        for (Document *document : documents())
            files->reloadFromDisk(document);
        return;
    case Command::ReadOnlyCurrent: {
        const bool isReadOnly = !isTicked(command);
        for (Document *document : documents())
            document->setReadOnly(isReadOnly);
        return;
    }
    case Command::ReadOnlyPermission: {
        const bool isTaken = !isTicked(command);
        QAction *permission = m_parts.actions.at(command);
        forEachTab([&](const Document *document) {
            if (!document->isNew() && document->isReadOnlyOnDisk() != isTaken && permission->isEnabled())
                permission->trigger();
        });
        return;
    }
    case Command::CopyFilePath:
    case Command::CopyFileName:
    case Command::CopyFolder:
        copy(command);
        return;
    case Command::MoveTabToStart:
    case Command::MoveTabToEnd:
        moveWithin(command == Command::MoveTabToStart);
        return;
    case Command::MoveToOtherView:
        for (const auto &[document, area] : open()) {
            // Of a clone that is chosen in both areas one tab goes, and the other stays where it is.
            const auto isSame = [&document = document](const auto &each) { return each.first == document; };
            const std::vector<std::pair<Document *, int>> chosen = open();
            if (tabs->isCloned(document) && std::count_if(chosen.begin(), chosen.end(), isSame) > 1) {
                tabs->closeClone(document, area);
                continue;
            }
            if (tabs->textAreaOf(document, area) == nullptr || std::count_if(m_chosen.begin(), m_chosen.end(), isSame) > 1)
                continue;
            tabs->setCurrent(document, area);
            tabs->moveToOther();
        }
        return;
    case Command::CloneToOtherView:
        for (Document *document : documents())
            tabs->addClone(document);
        return;
    case Command::CloseAllButPinned:
    case Command::CloseAllUnchanged:
        m_parts.actions.at(command)->trigger();
        return;
    default:
        break;
    }
    if (command >= Command::TabColor1 && command <= Command::RemoveTabColor) {
        const int color = command == Command::RemoveTabColor ? 0 : static_cast<int>(command) - static_cast<int>(Command::TabColor1) + 1;
        for (Document *document : documents())
            document->setTabColor(color);
    }
}

} // namespace chrono_text
