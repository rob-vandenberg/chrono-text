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

#include "workspace/workspace_panel.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "language_switch.h"
#include "settings/scaled_sizes.h"
#include "toolbar_icon.h"
#include "workspace/folder_tree.h"

#include <ScintillaEditBase.h>

#include <QClipboard>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMenu>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// workspace_panel.cpp 0.2.85

// --- Version history ----------------------------------------------------
// v0.2.85: Initial release

namespace chrono_text {

namespace {

constexpr int smallestWidth = 60;
constexpr int smallestHeight = 40;
constexpr int firstWidth = 260;

QString askFolder(QWidget *parent, const QString &start)
{
    QFileDialog dialog(parent, WorkspacePanel::tr("Choose a folder"), start);
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setOption(QFileDialog::ShowDirsOnly);
    return dialog.exec() == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
}

} // namespace

WorkspacePanel::WorkspacePanel(Parts parts, QSettings *settings, QMainWindow *window)
    : DockPanel(QStringLiteral("folder-as-workspace"), Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea, Qt::LeftDockWidgetArea, firstWidth, settings, window)
    , m_parts(std::move(parts))
    , m_desktop(standardDesktop())
    , m_chooseFolder(askFolder)
    , m_tree(new FolderTree(settings, m_parts.files->settings().followsWorkspaceLinks))
    , m_unfold(new QToolButton)
    , m_fold(new QToolButton)
    , m_locate(new QToolButton)
{
    auto *inside = new QWidget;
    auto *column = new QVBoxLayout(inside);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    auto *row = new QHBoxLayout;
    row->setSpacing(0);
    for (QToolButton *button : {m_unfold, m_fold, m_locate}) {
        constexpr int size = 16;
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::NoFocus);
        setScaledIconSize(button, size);
        row->addWidget(button);
    }
    row->addStretch(1);
    column->addLayout(row);
    column->addWidget(m_tree, 1);
    setScaledMinimumWidth(m_tree, smallestWidth);
    setScaledMinimumHeight(m_tree, smallestHeight);
    inside->setFocusProxy(m_tree);
    setWidget(inside);
    showTranslated(this, [this] {
        setWindowTitle(tr("Folder as Workspace"));
        m_unfold->setToolTip(tr("Unfold all"));
        m_fold->setToolTip(tr("Fold all"));
        m_locate->setToolTip(tr("Locate the current file"));
    });
    connect(m_unfold, &QToolButton::clicked, m_tree, &FolderTree::unfoldAll);
    connect(m_fold, &QToolButton::clicked, m_tree, &FolderTree::foldAll);
    connect(m_locate, &QToolButton::clicked, this, [this] { m_tree->locate(m_parts.tabs->current()->path()); });
    connect(m_tree, &FolderTree::fileChosen, this, &WorkspacePanel::openFile);
    connect(m_tree, &FolderTree::menuAsked, this, &WorkspacePanel::showMenu);
    connect(m_tree, &FolderTree::left, this, &WorkspacePanel::toText);
    connect(m_tree, &FolderTree::rootsChanged, this, &WorkspacePanel::showUsable);
    connect(m_tree, &FolderTree::unfoldingStopped, this,
            [this] { m_parts.showMessage(tr("Unfold all stopped at %1 folders.").arg(FolderTree::mostUnfolded)); });
    connect(m_parts.tabs, &DocumentTabs::currentChanged, this, &WorkspacePanel::showUsable);
    connect(m_parts.tabs, &DocumentTabs::documentChanged, this, &WorkspacePanel::showUsable);
    connect(m_parts.files, &FileCommands::settingsChanged, this, [this] { m_tree->setFollowsLinks(m_parts.files->settings().followsWorkspaceLinks); });
    connect(this, &DockPanel::closed, this, &WorkspacePanel::toText);
    showIcons();
    showUsable();
}

void WorkspacePanel::showIcons()
{
    m_unfold->setIcon(toolbarIcon(QStringLiteral("unfold-all")));
    m_fold->setIcon(toolbarIcon(QStringLiteral("fold-all")));
    m_locate->setIcon(toolbarIcon(QStringLiteral("locate")));
}

void WorkspacePanel::changeEvent(QEvent *event)
{
    DockPanel::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && m_locate != nullptr)
        showIcons();
}

void WorkspacePanel::showUsable()
{
    const bool hasRoots = m_tree->topLevelItemCount() > 0;
    m_unfold->setEnabled(hasRoots);
    m_fold->setEnabled(hasRoots);
    const Document *document = m_parts.tabs->current();
    m_locate->setEnabled(document != nullptr && !document->isNew() && m_tree->holds(document->path()));
}

void WorkspacePanel::toText()
{
    ScintillaEditBase *text = m_parts.tabs->current()->textArea();
    text->window()->activateWindow();  // the panel can be loose
    text->setFocus();
}

void WorkspacePanel::chooseFolder()
{
    if (const QString folder = m_chooseFolder(window(), m_parts.files->startFolder()); !folder.isEmpty())
        addFolder(folder);
}

void WorkspacePanel::addFolder(const QString &folder)
{
    open();
    const QString inTheWay = m_tree->add(folder);
    if (inTheWay.isEmpty())
        return;
    Question question;
    question.kind = Question::Kind::Information;
    question.title = tr("Folder as Workspace");
    question.text = tr("\"%1\" can't be added: it contains \"%2\", which is in the panel already. Remove that one first.").arg(folder, inTheWay);
    m_parts.files->askQuestion(question);
}

void WorkspacePanel::openFile(const QString &path)
{
    // Gone a moment ago: no question whether to create it, the panel shows it at once.
    if (!QFileInfo::exists(path)) {
        tellCannotOpen(path);
        m_tree->look();
        return;
    }
    if (m_parts.files->openPath(path) != nullptr)
        toText();
}

void WorkspacePanel::tellCannotOpen(const QString &path) const
{
    Question question;
    question.kind = Question::Kind::Error;
    question.title = tr("Folder as Workspace");
    question.text = tr("\"%1\" can't be opened.").arg(path);
    m_parts.files->askQuestion(question);
}

void WorkspacePanel::openInDefaultProgram(const QString &path)
{
    if (isProgram(path)) {
        Question question;
        question.kind = Question::Kind::Warning;
        question.title = tr("Open in Default Program");
        question.text = tr("\"%1\" is a program: opening it can start it.\nOpen it?").arg(path);
        question.answers = {Answer::Yes, Answer::No};
        question.defaultAnswer = Answer::No;
        if (m_parts.files->askQuestion(question) != Answer::Yes)
            return;
    }
    if (!QFileInfo::exists(path) || !m_desktop.open(QUrl::fromLocalFile(path)))
        tellCannotOpen(path);
}

void WorkspacePanel::showInFileManager(const QString &path, bool isFolder)
{
    if (!QFileInfo::exists(path)) {
        tellCannotOpen(path);
        return;
    }
    if (!isFolder)
        m_desktop.showFile(path);
    else if (!m_desktop.open(QUrl::fromLocalFile(path)))
        tellCannotOpen(path);
}

QMenu *WorkspacePanel::showMenu(QTreeWidgetItem *row, const QPoint &place)
{
    using Kind = FolderTree::Kind;
    auto *menu = new QMenu(m_tree);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(QStringLiteral("workspace-menu"));
    const auto copy = [](const QString &text) { QGuiApplication::clipboard()->setText(text); };
    if (row == nullptr) {
        menu->addAction(tr("Add..."), this, &WorkspacePanel::chooseFolder);
        menu->addAction(tr("Remove All"), m_tree, &FolderTree::removeAll)->setEnabled(m_tree->topLevelItemCount() > 0);
        menu->popup(place);
        return menu;
    }
    const Kind kind = FolderTree::kindOf(row);
    const QString path = FolderTree::pathOf(row);
    const bool isThere = !FolderTree::isGone(row);
    if (kind == Kind::Root) {
        menu->addAction(tr("Remove"), m_tree, [this, path] {
            for (int index = 0; index < m_tree->topLevelItemCount(); ++index) {
                if (const QTreeWidgetItem *root = m_tree->topLevelItem(index); FolderTree::pathOf(root) == path) {
                    m_tree->removeRoot(root);
                    return;
                }
            }
        });
        menu->addSeparator();
    }
    if (kind == Kind::File) {
        menu->addAction(tr("Open"), this, [this, path] { openFile(path); });
        menu->addSeparator();
    }
    menu->addAction(tr("Copy Path"), this, [copy, path] { copy(path); });
    if (kind == Kind::File) {
        menu->addAction(tr("Copy File Name"), this, [copy, path] { copy(path.section(u'/', -1)); });
        menu->addAction(tr("Open in Default Program"), this, [this, path] { openInDefaultProgram(path); });
    } else {
        menu->addAction(tr("Find in Files..."), this, [this, path] { m_parts.findIn(path); })->setEnabled(isThere);
    }
    menu->addSeparator();
    menu->addAction(tr("Open in File Manager"), this, [this, path, isFolder = kind != Kind::File] { showInFileManager(path, isFolder); })->setEnabled(isThere);
    menu->addAction(tr("Open in Terminal"))->setEnabled(false);  // version 18 of the description
    menu->popup(place);
    return menu;
}

} // namespace chrono_text
