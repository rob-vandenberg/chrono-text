#include "main_window.h"

#include "chrono/program_restart/c_program_restart.h"
#include "chrono/updates/c_update_steps.h"
#include "chrono/updates/c_updater.h"

#include <QApplication>
#include <QSettings>

// --- Version ------------------------------------------------------------
// main_window_updates.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: A dialog box for each step of an update
// v1.0.135: Initial release: the update of the Chrono C++ library

void MainWindow::makeUpdates()
{
    if (m_updater != nullptr || m_settings == nullptr)
        return;
    m_updater = new CUpdater({QStringLiteral("Chrono Text"), QStringLiteral("rob-vandenberg/chrono-text"),
                              QStringLiteral(CHRONO_TEXT_VERSION)},
                             *m_settings, this);
    m_updateSteps = new CUpdateSteps(*m_updater, this);
    m_updateSteps->offerWhenFound();
    // **Restart after the install leaves as Exit does**: the open tabs and their unsaved changes are kept in the
    // backup, or asked about when there is none, and a question answered with Cancel keeps the program running. Then
    // the installed new version starts once this one has ended (main() calls CProgramRestart::run()).
    connect(m_updater, &CUpdater::restartRequested, this, [this] {
        if (!exit())
            return;
        CProgramRestart::ask({}, m_updater->installedProgramFile());
        QApplication::quit();
    });
    // A Windows setup has started: never on Linux, and Exit's rules hold here too.
    connect(m_updater, &CUpdater::quitRequested, this, [this] {
        if (exit())
            QApplication::quit();
    });
    // **A check never delays the window coming up**: the first one waits a few seconds after the start.
    m_updater->startAutomaticChecks();
}
