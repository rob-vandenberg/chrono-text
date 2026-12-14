#include "application_arguments.h"
#include "main_window.h"

#include <QApplication>

// --- Version ------------------------------------------------------------
// main.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

int main(int argc, char *argv[])
{
    std::vector<char *> qtArguments = argumentsForQt(argc, argv);
    int qtArgumentCount = static_cast<int>(qtArguments.size()) - 1;
    QApplication application(qtArgumentCount, qtArguments.data());
    QApplication::setApplicationName(QStringLiteral("Chrono Text"));
    QApplication::setApplicationVersion(QStringLiteral(CHRONO_TEXT_VERSION));

    MainWindow window;
    window.show();
    return QApplication::exec();
}
