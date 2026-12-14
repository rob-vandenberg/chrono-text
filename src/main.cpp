#include "application_arguments.h"
#include "application_setup.h"
#include "main_window.h"

#include <QApplication>

// --- Version ------------------------------------------------------------
// main.cpp 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: The names and the language from setUpApplication
// v0.0.4: The desktop entry's name, so the desktop shows the icon of chrono-text.desktop
// v0.0.2: Initial release

int main(int argc, char *argv[])
{
    std::vector<char *> qtArguments = argumentsForQt(argc, argv);
    int qtArgumentCount = static_cast<int>(qtArguments.size()) - 1;
    QApplication application(qtArgumentCount, qtArguments.data());
    setUpApplication();

    MainWindow window;
    window.show();
    return QApplication::exec();
}
