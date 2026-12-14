#pragma once

#include "menu_table.h"

#include <QMainWindow>

#include <map>

class QAction;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// main_window.h 0.0.7

// --- Version history ----------------------------------------------------
// v0.0.7: comeToFront, for a second start; the smallest size
// v0.0.2: Initial release

// The window of Chrono Text: the menus File, Edit, Search, View and Encoding, and the text area.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    ScintillaEditBase *textArea() const;
    // The action of a menu item with a command; null for a command no menu item has.
    QAction *actionFor(Command command) const;

    // A second start asked this window to come to the front; the token, when there is one, lets Wayland allow it.
    void comeToFront(const QByteArray &activationToken = {});

private:
    void run(Command command);

    ScintillaEditBase *m_textArea;
    std::map<Command, QAction *> m_actions;
};
