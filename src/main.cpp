#include "application_arguments.h"
#include "application_setup.h"
#include "language_switch.h"
#include "main_window.h"
#include "settings/appearance.h"

#include <QApplication>
#include <QSettings>

// --- Version ------------------------------------------------------------
// main.cpp 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: The theme, the scale and the language from Appearance before the first window; --dark and --light
// v0.0.5: The names and the language from setUpApplication
// v0.0.4: The desktop entry's name, so the desktop shows the icon of chrono-text.desktop
// v0.0.2: Initial release

int main(int argc, char *argv[])
{
    const QStringList arguments = ownArguments(argc, argv);
    std::vector<char *> qtArguments = argumentsForQt(argc, argv);
    int qtArgumentCount = static_cast<int>(qtArguments.size()) - 1;
    QApplication application(qtArgumentCount, qtArguments.data());
    setUpApplication();
    QSettings settings;
    // The theme, the scaling and the language, before the first window; --dark or --light chooses the theme of
    // this run.
    chrono_text::Appearance appearance(settings, themeAsked(arguments));
    showLanguage(appearance.language());

    MainWindow window;
    window.show();
    return QApplication::exec();
}
