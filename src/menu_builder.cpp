#include "menu_builder.h"

#include <QAction>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QString>

// --- Version ------------------------------------------------------------
// menu_builder.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: An item's second shortcut
// v0.0.2: Initial release

std::map<Command, QAction *> addMenu(QMenuBar *menuBar, const MenuDefinition &definition)
{
    std::map<Command, QAction *> actions;
    std::vector<QMenu *> openMenus{menuBar->addMenu(QString::fromUtf8(definition.title))};
    const auto &lines = definition.lines;
    for (std::size_t index = 0; index < lines.size(); ++index) {
        const MenuLine &line = lines[index];
        openMenus.resize(static_cast<std::size_t>(line.level) + 1);  // a lower level closes the deeper submenus
        QMenu *menu = openMenus.back();
        const QString text = QString::fromUtf8(line.text);
        if (text == QLatin1String(menuSeparator)) {
            menu->addSeparator();
            continue;
        }
        const bool opensSubmenu = index + 1 < lines.size() && lines[index + 1].level > line.level;
        if (opensSubmenu) {
            openMenus.push_back(menu->addMenu(text));
            continue;
        }
        QAction *action = menu->addAction(text);
        QList<QKeySequence> shortcuts{QKeySequence(QString::fromUtf8(line.shortcut), QKeySequence::PortableText)};
        if (*line.secondShortcut)
            shortcuts.append(QKeySequence(QString::fromUtf8(line.secondShortcut), QKeySequence::PortableText));
        action->setShortcuts(shortcuts);  // the menu shows the first
        action->setEnabled(line.command != Command::None);
        if (line.command != Command::None)
            actions[line.command] = action;
    }
    return actions;
}
