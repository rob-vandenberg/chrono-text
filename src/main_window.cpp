#include "main_window.h"

#include "menu_builder.h"
#include "settings/scaled_sizes.h"
#include "menus/menus.h"
#include "text_area_keys.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QIcon>
#include <QMenuBar>

// --- Version ------------------------------------------------------------
// main_window.cpp 0.0.7

// --- Version history ----------------------------------------------------
// v0.0.7: comeToFront; the content is at least 320 x 180 at 100%
// v0.0.4: The window icon
// v0.0.3: The text area gets the reference program's default keys
// v0.0.2: Initial release

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_textArea(new ScintillaEditBase(this))
{
    setWindowTitle(QStringLiteral("Chrono Text"));
    setWindowIcon(QIcon(QStringLiteral(":/chrono-text.svg")));
    setCentralWidget(m_textArea);
    assignDefaultKeys(m_textArea);

    for (const MenuDefinition *definition : {&fileMenu(), &editMenu(), &searchMenu(), &viewMenu(), &encodingMenu()}) {
        for (const auto &[command, action] : addMenu(menuBar(), *definition)) {
            m_actions[command] = action;
            connect(action, &QAction::triggered, this, [this, command = command] { run(command); });
        }
    }
    m_textArea->setFocus();
    // The smallest content of the main window (application-requirements.md, section 2.3 item 7), scaled.
    constexpr int smallestWidth = 320;
    constexpr int smallestHeight = 180;
    chrono_text::setScaledMinimumWidth(this, smallestWidth);
    chrono_text::setScaledMinimumHeight(this, smallestHeight);
}

void MainWindow::comeToFront(const QByteArray &activationToken)
{
    if (!activationToken.isEmpty()) {
        // Where Qt takes it from when a window is activated: on Wayland it lets this window come to the front.
        qputenv("XDG_ACTIVATION_TOKEN", activationToken);
    }
    if (isMinimized())
        showNormal();
    show();
    raise();
    activateWindow();
}

ScintillaEditBase *MainWindow::textArea() const
{
    return m_textArea;
}

QAction *MainWindow::actionFor(Command command) const
{
    const auto found = m_actions.find(command);
    return found == m_actions.end() ? nullptr : found->second;
}

void MainWindow::run(Command command)
{
    switch (command) {
    case Command::None:
        return;
    case Command::Exit:
        close();
        return;
    case Command::Undo:
        m_textArea->send(SCI_UNDO);
        return;
    case Command::Redo:
        m_textArea->send(SCI_REDO);
        return;
    case Command::Cut:
        m_textArea->send(SCI_CUT);
        return;
    case Command::Copy:
        m_textArea->send(SCI_COPY);
        return;
    case Command::Paste:
        m_textArea->send(SCI_PASTE);
        return;
    case Command::Delete:
        m_textArea->send(SCI_CLEAR);
        return;
    case Command::SelectAll:
        m_textArea->send(SCI_SELECTALL);
        return;
    case Command::ZoomIn:
        m_textArea->send(SCI_ZOOMIN);
        return;
    case Command::ZoomOut:
        m_textArea->send(SCI_ZOOMOUT);
        return;
    case Command::RestoreDefaultZoom:
        m_textArea->send(SCI_SETZOOM, 0);
        return;
    case Command::Uppercase:
        m_textArea->send(SCI_UPPERCASE);
        return;
    case Command::Lowercase:
        m_textArea->send(SCI_LOWERCASE);
        return;
    }
}
