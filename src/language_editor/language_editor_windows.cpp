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


#include "language_editor/language_editor_windows.h"

#include "language_switch.h"
#include "chrono/dialog/c_dialog_window.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "language_editor/language_editor.h"
#include "panels/dock_panel.h"
#include "user_languages/user_language_commands.h"

#include <QHideEvent>
#include <QMainWindow>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

// --- Version ------------------------------------------------------------
// language_editor_windows.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

const QString dockedKey = QStringLiteral("language-editor/docked");
constexpr int panelWidth = 760;  // at 100%, as the next
constexpr QSize firstSize(760, 920);  // without a scroll bar
constexpr double fullOpacity = 255.0;

} // namespace

// The window of its own.
class LanguageEditorWindows::Window : public CDialogWindow
{
public:
    Window(QWidget *parent, std::function<void()> whenHidden)
        : CDialogWindow(parent)
        , m_whenHidden(std::move(whenHidden))
    {
        auto *inside = new QVBoxLayout(this);
        setScaledMargins(inside, QMargins(edge, edge, edge, edge));
    }

protected:
    void hideEvent(QHideEvent *event) override
    {
        CDialogWindow::hideEvent(event);
        if (!event->spontaneous())
            m_whenHidden();
    }

private:
    std::function<void()> m_whenHidden;
};

LanguageEditorWindows::LanguageEditorWindows(UserLanguageCommands &commands, const TextStyler &styler, QSettings &settings, QMainWindow *window)
    : QObject(window)
    , m_commands(commands)
    , m_styler(styler)
    , m_settings(settings)
    , m_mainWindow(window)
    , m_isDocked(settings.value(dockedKey, false).toBool())
{
}

QWidget *LanguageEditorWindows::window() const
{
    return m_window;
}

bool LanguageEditorWindows::isOpen() const
{
    return m_editor != nullptr && !(m_isDocked ? static_cast<QWidget *>(m_panel)->isHidden() : m_window->isHidden());
}

void LanguageEditorWindows::make()
{
    m_editor = new LanguageEditor(m_commands, m_styler, m_settings);
    connect(m_editor, &LanguageEditor::dockAsked, this, &LanguageEditorWindows::changePlace);
    connect(m_editor, &LanguageEditor::opacityChanged, this, &LanguageEditorWindows::showOpacity);
    connect(m_editor, &LanguageEditor::importAsked, this, [this] { emit importAsked(m_editor->window()); });

    m_window = new Window(m_mainWindow, [this] { showClosed(); });

    m_panel = new DockPanel(QStringLiteral("language-editor"), Qt::RightDockWidgetArea, Qt::RightDockWidgetArea, panelWidth, &m_settings, m_mainWindow);
    // Its own button Undock makes it a window again.
    m_panel->setFeatures(QDockWidget::DockWidgetClosable);
    m_panel->looseButton()->hide();
    connect(m_panel, &DockPanel::closed, this, &LanguageEditorWindows::showClosed);
    showTranslated(m_window, [this] {
        for (QWidget *each : {static_cast<QWidget *>(m_window), static_cast<QWidget *>(m_panel)})
            each->setWindowTitle(LanguageEditor::tr("User Defined Language"));
    });
}

void LanguageEditorWindows::open()
{
    if (m_editor == nullptr)
        make();
    show();
    emit openChanged(true);
}

void LanguageEditorWindows::show()
{
    m_editor->setDocked(m_isDocked);
    if (m_isDocked) {
        auto *scroll = new QScrollArea;
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        auto *inside = new QWidget;
        auto *column = new QVBoxLayout(inside);
        column->addWidget(m_editor);
        scroll->setWidget(inside);
        m_editor->show();
        delete m_panel->widget();
        m_panel->setWidget(scroll);
        m_panel->open();
        return;
    }
    if (m_editor->parentWidget() != m_window) {
        m_window->layout()->addWidget(m_editor);
        m_editor->show();
        if (!std::exchange(m_hasPlace, true))
            m_window->keepPlace(m_settings, QStringLiteral("language-editor/place"), firstSize);  // smaller where the screen is
    }
    showOpacity();
    m_window->show();
    m_window->raise();
    m_window->activateWindow();
}

void LanguageEditorWindows::changePlace()
{
    m_isMoving = true;
    if (m_isDocked)
        m_panel->close();
    else
        m_window->hide();
    m_editor->setParent(nullptr);
    m_isDocked = !m_isDocked;
    m_settings.setValue(dockedKey, m_isDocked);
    show();
    m_isMoving = false;
    m_editor->dockButton()->setFocus();
}

void LanguageEditorWindows::close()
{
    if (!isOpen())
        return;
    m_isDocked ? static_cast<void>(m_panel->close()) : static_cast<void>(m_window->close());
}

void LanguageEditorWindows::showClosed()
{
    if (m_isMoving)
        return;
    m_editor->save();
    emit openChanged(false);
}

void LanguageEditorWindows::showOpacity()
{
    m_window->setWindowOpacity(m_editor->opacity() / fullOpacity);
}

} // namespace chrono_text
