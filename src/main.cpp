#include "application_arguments.h"
#include "application_setup.h"
#include "language_switch.h"
#include "documents/file_commands.h"
#include "editor_themes/older_themes.h"
#include "documents/text_styler.h"
#include "main_window.h"
#include "preferences.h"
#include "chrono/program_restart/c_program_restart.h"
#include "chrono/look/theme.h"
#include "chrono/look/window_colours.h"
#include "chrono_library.h"
#include "settings/appearance.h"
#include "settings/settings_folder.h"
#include "documents/file_settings.h"
#include "instance_start.h"
#include "single_instance.h"
#ifdef Q_OS_WIN
#include "files_on_disk/file_types_windows.h"
#endif
#include "tabs/instance_tabs.h"
#include "system_tray.h"
#include "chrono/look/window_place.h"

#include <QApplication>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

#include <memory>

// --- Version ------------------------------------------------------------
// main.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v1.3.182: -give-back-file-types, for the uninstall on Windows
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.2.155: Converts the older themes of the user at the first start
// v1.1.153: Light or dark from the colour table of the library
// v1.0.137: The main window first opens at 1000 x 800
// v1.0.135: The update starts with the main window; its restart runs last
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: A tab with unsaved changes that comes from another instance
// v0.3.127: A window of a tab dragged out of another opens where it was let go (-position)
// v0.3.126: More than one instance: the setting, -multiInst, and a session in a window of its own
// v0.2.125: -systemtray starts in the system tray; Close Tray Icon can end the program
// v0.2.93: The folder of the settings can be another one
// v0.0.29: The Settings window, and the restart after a factory reset
// v0.0.21: The text area follows light or dark
// v0.0.13: The open tabs are kept in the person's data folder between starts
// v0.0.12: The files given at start open in tabs; a later start hands its files to the running window
// v0.0.8: The window keeps the About box's place in the settings
// v0.0.7: One Chrono Text per person; the main window keeps its size and place
// v0.0.6: The theme, the scale and the language from Appearance before the first window; --dark and --light
// v0.0.5: The names and the language from setUpApplication
// v0.0.4: The desktop entry's name, so the desktop shows the icon of chrono-text.desktop
// v0.0.2: Initial release

// The whole run; when it returns, the windows and the settings are gone.
static int run(int argc, char *argv[])
{
    const QStringList arguments = ownArguments(argc, argv);
    std::vector<char *> qtArguments = argumentsForQt(argc, argv);
    int qtArgumentCount = static_cast<int>(qtArguments.size()) - 1;
    QApplication application(qtArgumentCount, qtArguments.data());
    setUpApplication();
    // Once per person: a later start brings the first to the front and ends (cpp-application-requirements.md, section 17), unless
    // Preferences › Files › Startup › More than one instance or -multiInst give it a window of its own.
    const QByteArray activationToken = qgetenv("XDG_ACTIVATION_TOKEN");
    const chrono_text::InstanceStart start = chrono_text::instanceStart(
        chrono_text::keptFileSettings(chrono_text::settings_folder::settingsAtStart().get()), filesAsked(arguments), multiInstanceAsked(arguments));
    chrono_text::SingleInstance single;
    bool isFirst = false;  // only the first window keeps the tabs between starts: a later one never replaces them
    if (!start.hasOwnWindow) {
        if (!single.becomeTheOnlyOne(activationToken, filesAsked(arguments)))
            return 0;
        isFirst = true;
    } else if (start.session.isEmpty()) {
        isFirst = single.runAlongside();
    }  // the window of a session never listens: the files of later starts go elsewhere
    const chrono_text::settings_folder::Problem problem = chrono_text::settings_folder::begin();
    const std::unique_ptr<QSettings> settingsInUse = chrono_text::settings_folder::settings();
    QSettings &settings = *settingsInUse;
    const QStringList olderThemes = chrono_text::older_themes::convert();
    // The theme, the scaling and the language, before the first window; --dark or --light chooses the theme of
    // this run.
    chrono_text::Appearance appearance(settings, themeAsked(arguments));
    showLanguage(appearance.language());

    // The open tabs and their unsaved changes between starts (decision 12).
    const QString backupFolder = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/chrono-text/backup");
    MainWindow window(&settings, isFirst ? backupFolder : QString());
    window.makeUpdates();
    window.showBackupFolder(backupFolder);
    if (!start.session.isEmpty())
        window.saveSessionAtClose(start.session);
    QObject::connect(&single, &chrono_text::SingleInstance::openRequested, &window,
                     [&window](const QStringList &files) { window.fileCommands()->openPaths(files); });
    QObject::connect(&single, &chrono_text::SingleInstance::showRequested, &window, &MainWindow::comeToFront);
    // The text area's theme follows Chrono's Light, Dark or Follow the system at once (description 03 section 7).
    QObject::connect(&appearance, &chrono_text::Appearance::themeChanged, &window,
                     [&window] { window.textStyler()->showMode(chrono_text::textModeOf(&window)); });
    chrono_text::Preferences preferences(window, appearance, settings);
    // Its size and place at 100% (section 2.3); the first time 1000 x 800 at 100%, centred on the desktop.
    constexpr int firstWidth = 1000;
    constexpr int firstHeight = 800;
    auto *place = new chrono_text::WindowPlace(&window, settings, QStringLiteral("main-window/place"), QSize(firstWidth, firstHeight));
    if (const std::optional<QPoint> where = positionAsked(arguments); where.has_value())
        place->setPlace(*where);
    // -systemtray: only the icon in the system tray, where the desktop has one; else the window as always.
    if (trayAsked(arguments) && chrono_text::SystemTray::isAvailable())
        window.systemTray()->startInTray();
    else
        window.show();
    QObject::connect(window.systemTray(), &chrono_text::SystemTray::exited, &application, &QApplication::quit);
    QStringList sentences{settingsProblemText(problem), olderThemesText(olderThemes)};
    sentences.removeAll(QString());
    if (const QString sentence = sentences.join(QStringLiteral("\n\n")); !sentence.isEmpty())
        QTimer::singleShot(0, &window, [&window, sentence] { window.fileCommands()->askQuestion({.kind = chrono_text::Question::Kind::Warning, .title = QStringLiteral("Chrono Text"), .text = sentence}); });
    // The files given at start (decision 20), through Open's own rules.
    window.fileCommands()->openPaths(filesAsked(arguments));
    // A tab that another instance moved here with its unsaved text.
    if (const QString moved = movedTabAsked(arguments); !moved.isEmpty())
        window.instanceTabs()->takeMoved(moved);
    return QApplication::exec();
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    // The uninstall starts it like this: no window, only the file types back to the programs they had before.
    if (argc == 2 && qstrcmp(argv[1], "-give-back-file-types") == 0)
        return chrono_text::FileTypesOfWindows().giveAllBack() ? 0 : 1;
#endif
    const int result = run(argc, argv);
    // After a factory reset: deletes the settings file and starts the program again (cpp-application-requirements.md,
    // section 12.2); after an update's Restart, starts the installed new version (section 11.5).
    CProgramRestart::run();
    return result;
}
