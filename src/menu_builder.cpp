#include "menu_builder.h"

#include "keyboard_commands.h"
#include "language_switch.h"
#include "import_export/reference_program.h"
#include <QAction>
#include <QCoreApplication>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QString>

// --- Version ------------------------------------------------------------
// menu_builder.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: The menu item with the name of the reference program
// v0.0.37: The name of a menu in the settings
// v0.0.31: Marks the items that work, for the Keyboard shortcuts section
// v0.0.16: Menu titles keep their untranslated text too
// v0.0.14: Each item keeps its untranslated text as its data, so menus built at run time can find it
// v0.0.5: Every text is translated where it is shown, and again when the language changes
// v0.0.3: An item's second shortcut
// v0.0.2: Initial release

namespace {

// A menu text in the language in use, with the name of the reference program in the place of %1; the menu files mark each with QT_TRANSLATE_NOOP("Menu", ...).
QString translated(const char *text)
{
    return QCoreApplication::translate("Menu", text).replace(QLatin1String("%1"), chrono_text::reference_program::name);
}

} // namespace

std::map<Command, QAction *> addMenu(QMenuBar *menuBar, const MenuDefinition &definition)
{
    std::map<Command, QAction *> actions;
    QMenu *topMenu = menuBar->addMenu(QString());
    topMenu->menuAction()->setData(QString::fromUtf8(definition.savedName != nullptr ? definition.savedName : definition.title));
    showTranslated(topMenu, [topMenu, title = definition.title] { topMenu->setTitle(translated(title)); });
    std::vector<QMenu *> openMenus{topMenu};
    const auto &lines = definition.lines;
    for (std::size_t index = 0; index < lines.size(); ++index) {
        const MenuLine &line = lines[index];
        openMenus.resize(static_cast<std::size_t>(line.level) + 1);  // a lower level closes the deeper submenus
        QMenu *menu = openMenus.back();
        if (QLatin1String(line.text) == QLatin1String(menuSeparator)) {
            menu->addSeparator();
            continue;
        }
        const bool opensSubmenu = index + 1 < lines.size() && lines[index + 1].level > line.level;
        if (opensSubmenu) {
            QMenu *submenu = menu->addMenu(QString());
            submenu->menuAction()->setData(QString::fromUtf8(line.text));
            showTranslated(submenu, [submenu, text = line.text] { submenu->setTitle(translated(text)); });
            openMenus.push_back(submenu);
            continue;
        }
        QAction *action = menu->addAction(QString());
        action->setData(QString::fromUtf8(line.text));
        showTranslated(menu, [action, text = line.text] { action->setText(translated(text)); });
        QList<QKeySequence> shortcuts{QKeySequence(QString::fromUtf8(line.shortcut), QKeySequence::PortableText)};
        if (*line.secondShortcut)
            shortcuts.append(QKeySequence(QString::fromUtf8(line.secondShortcut), QKeySequence::PortableText));
        action->setShortcuts(shortcuts);  // the menu shows the first
        action->setEnabled(line.command != Command::None);
        if (line.command != Command::None) {
            actions[line.command] = action;
            chrono_text::markWorking(action);
        }
    }
    return actions;
}
