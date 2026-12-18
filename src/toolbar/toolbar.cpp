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

#include "toolbar/toolbar.h"

#include "language_switch.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "toolbar/toolbar_button.h"
#include "toolbar/toolbar_drawing.h"
#include "toolbar/toolbar_row.h"
#include "chrono/look/toolbar_icon.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QLayout>
#include <QMenu>

// --- Version ------------------------------------------------------------
// toolbar.cpp 1.0.144

// --- Version history ----------------------------------------------------
// v1.0.144: chosenColor: the color of the icons, also for the Settings window
// v1.0.133: Uses the Chrono C++ library
// v0.2.107: Run a Macro Multiple Times
// v0.2.106: The buttons of the macros
// v0.2.91: Print
// v0.2.87: Initial release

namespace chrono_text {

namespace {

constexpr int smallIcon = 16;  // at 100%
constexpr int largeIcon = 24;

struct Definition {
    const char *drawing;
    Command command;
    const char *name = nullptr;  // of a command that isn't built yet
    bool startsGroup = false;
};

const std::vector<Definition> &definitions()
{
    static const std::vector<Definition> all{
        {"new", Command::New},
        {"open", Command::Open},
        {"save", Command::Save},
        {"save-all", Command::SaveAll},
        {"close", Command::Close},
        {"close-all", Command::CloseAll},
        {"print", Command::Print},
        {"cut", Command::Cut, nullptr, true},
        {"copy", Command::Copy},
        {"paste", Command::Paste},
        {"undo", Command::Undo, nullptr, true},
        {"redo", Command::Redo},
        {"find", Command::Find, nullptr, true},
        {"replace", Command::Replace},
        {"zoom-in", Command::ZoomIn, nullptr, true},
        {"zoom-out", Command::ZoomOut},
        {"synchronize-vertical", Command::SynchronizeVertical, nullptr, true},
        {"synchronize-horizontal", Command::SynchronizeHorizontal},
        {"word-wrap", Command::WordWrap, nullptr, true},
        {"show-all-characters", Command::ShowAllCharacters},
        {"indent-guide", Command::ShowIndentGuides},
        {"define-language", Command::None, QT_TRANSLATE_NOOP("Toolbar", "Define your language"), true},
        {"document-map", Command::DocumentMap},
        {"document-list", Command::DocumentList},
        {"function-list", Command::FunctionList},
        {"folder-as-workspace", Command::FolderAsWorkspace},
        {"monitoring", Command::Monitoring, nullptr, true},
        {"start-recording", Command::StartRecording, QT_TRANSLATE_NOOP("Toolbar", "Start Recording"), true},
        {"stop-recording", Command::StopRecording, QT_TRANSLATE_NOOP("Toolbar", "Stop Recording")},
        {"playback", Command::PlayMacro, QT_TRANSLATE_NOOP("Toolbar", "Playback")},
        {"playback-multiple", Command::RunMacro, QT_TRANSLATE_NOOP("Toolbar", "Run a Macro Multiple Times")},
        {"save-macro", Command::SaveMacro, QT_TRANSLATE_NOOP("Toolbar", "Save Current Recorded Macro")},
    };
    return all;
}

} // namespace

Toolbar::Toolbar(const std::map<Command, QAction *> &actions, QSettings *settings, QWidget *window)
    : QToolBar(window)
    , m_settings(settings)
    , m_look(settings == nullptr ? ToolbarLook() : keptToolbarLook(*settings))
    , m_row(new ToolbarRow)
    , m_menu(new QMenu(this))
    , m_shownItem(m_menu->addAction(QString()))
{
    setObjectName(QStringLiteral("toolbar"));
    setMovable(false);
    setFloatable(false);
    for (const Definition &each : definitions()) {
        const auto action = actions.find(each.command);
        auto *button = new ToolbarButton(QLatin1String(each.drawing), action == actions.end() ? nullptr : action->second, each.name, each.startsGroup, m_row);
        m_row->add(button);
        connect(button, &QToolButton::clicked, this, &Toolbar::used);
    }
    addWidget(m_row);
    m_shownItem->setCheckable(true);
    QAction *settingsItem = m_menu->addAction(QString(), this, &Toolbar::settingsAsked);
    connect(m_shownItem, &QAction::triggered, this, [this](bool isOn) {
        ToolbarLook look = m_look;
        look.isShown = isOn;
        setLook(look);
        if (m_settings != nullptr)
            writeToolbarShown(*m_settings, isOn);
        emit shownChosen();
    });
    showTranslated(this, [this, settingsItem] {
        setWindowTitle(tr("Toolbar"));
        m_shownItem->setText(tr("Show the toolbar"));
        settingsItem->setText(tr("Toolbar Settings..."));
        m_row->moreButton()->setToolTip(tr("More buttons"));
    });
    whenScaled(this, [this] { showLook(); });
}

const std::vector<ToolbarButton *> &Toolbar::buttons() const
{
    return m_row->buttons();
}

QToolButton *Toolbar::moreButton() const
{
    return m_row->moreButton();
}

void Toolbar::setLook(const ToolbarLook &look)
{
    if (look == m_look)
        return;
    m_look = look;
    showLook();
}

void Toolbar::keepLook()
{
    if (m_settings != nullptr)
        writeToolbarLook(*m_settings, m_look);
}

void Toolbar::setAllowed(bool isAllowed)
{
    m_isAllowed = isAllowed;
    showLook();
}

void Toolbar::showLook()
{
    constexpr int around = 2;
    layout()->setContentsMargins(around, 1, around, 1);
    setVisible(m_look.isShown && m_isAllowed);
    m_shownItem->setChecked(m_look.isShown);
    if (m_look.color == IconColor::Accent && m_accent == nullptr) {
        m_accent = new AccentColor(this);
        connect(m_accent, &AccentColor::changed, this, &Toolbar::showIcons);
    }
    m_row->setIconSide(scaledSize(m_look.isLarge ? largeIcon : smallIcon));
    showIcons();
}

QColor Toolbar::chosenColor() const
{
    const QPalette palette = QApplication::palette();
    constexpr int middle = 128;
    const bool isDark = palette.color(QPalette::Window).lightness() < middle;
    if (m_look.color == IconColor::Own)
        return m_look.ownColor;
    if (m_look.color == IconColor::Accent)
        return m_accent != nullptr && m_accent->color().isValid() ? m_accent->color() : palette.color(QPalette::Highlight);
    if (m_look.color != IconColor::Default)
        return iconColor(m_look.color, isDark);
    return palette.color(QPalette::WindowText);
}

void Toolbar::showIcons()
{
    const QColor text = QApplication::palette().color(QPalette::WindowText);
    const QColor chosen = chosenColor();
    for (ToolbarButton *button : m_row->buttons())
        button->setIcon(toolbarDrawing(button->drawing(), m_look.style, {.body = m_look.isPartial ? text : chosen, .part = chosen}));
    m_row->moreButton()->setIcon(toolbarIcon(QStringLiteral("toolbar-more")));
}

void Toolbar::changeEvent(QEvent *event)
{
    QToolBar::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        showIcons();  // another theme
    else if (event->type() == QEvent::StyleChange && !m_row->buttons().empty())
        showLook();  // another scale: Qt gave it the margins of the style again
}

void Toolbar::contextMenuEvent(QContextMenuEvent *event)
{
    m_menu->popup(event->globalPos());
}

} // namespace chrono_text
