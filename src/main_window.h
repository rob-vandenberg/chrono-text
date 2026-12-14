#pragma once

#include "menu_table.h"

#include <QMainWindow>

#include <map>

class CAboutBox;
class QAction;
class QSettings;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// main_window.h 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: The menu "?" with About, which opens the shared About box; the settings keep its place
// v0.0.7: comeToFront, for a second start; the smallest size
// v0.0.2: Initial release

// The window of Chrono Text: the menus File, Edit, Search, View and Encoding, and the text area.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // `settings` keeps the size and place of the windows it opens; without it they open at their first size.
    explicit MainWindow(QSettings *settings = nullptr, QWidget *parent = nullptr);

    ScintillaEditBase *textArea() const;
    // The action of a menu item with a command; null for a command no menu item has.
    QAction *actionFor(Command command) const;

    // A second start asked this window to come to the front; the token, when there is one, lets Wayland allow it.
    void comeToFront(const QByteArray &activationToken = {});

    // Opens the About box, or brings it to the front when it is open already.
    CAboutBox *showAbout();

private:
    void run(Command command);

    QSettings *m_settings;
    ScintillaEditBase *m_textArea;
    CAboutBox *m_about = nullptr;
    std::map<Command, QAction *> m_actions;
};
