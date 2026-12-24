#include "application_setup.h"

#include "chrono/look/library_look.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/toolbar_icon.h"
#include "chrono/look/window_place.h"
#include "chrono/popup_placement/c_popup_placement.h"
#include "chrono/sections_window/c_window_look.h"
#include "chrono/look/theme.h"
#include "files_on_disk/shown_path.h"
#include "windows_words.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QTranslator>
#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

// --- Version ------------------------------------------------------------
// application_setup.cpp 1.3.176

// --- Version history ----------------------------------------------------
// v1.3.176: Noto Sans JP where the computer has no Japanese font
// v1.2.174: On Windows the program's own arguments are read as Windows gives them, and its own words are used
// v1.2.162: Comment: the window is called Preferences
// v1.2.156: Without the header of CMessageBox, which it did not use
// v1.2.155: The message about older themes
// v1.0.133: The library's look in one call
// v0.3.128: movedTabAsked: -movedTab=<list>
// v0.3.127: positionAsked: -position=X,Y
// v0.3.126: multiInstanceAsked: -multiInst
// v0.2.125: trayAsked: -systemtray
// v0.2.116: The fonts Source Code Pro and Roboto Mono
// v0.2.114: The fonts Cascadia Code and Cascadia Mono
// v0.2.93: What to say about the folder of the settings
// v0.1.48: Menus and lists open inside the window
// v0.0.29: Hands the look to the windows with sections
// v0.0.12: filesAsked: the files given at start
// v0.0.6: The program's fonts, Noto Sans 10pt, the message boxes' scaling and icons, and the theme asked with --dark or --light; the language comes from
//         Appearance
// v0.0.5: Initial release: the names, the settings' place and the language

namespace {

// Japanese needs a font with its characters. A computer without one gets the Noto Sans JP that comes with the program,
// for this program only: nothing is installed into the system. It only fills in what the other fonts don't have.
void useJapaneseFontWhenMissing()
{
    if (!QFontDatabase::families(QFontDatabase::Japanese).isEmpty())
        return;
    const QDir fonts(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("fonts")));
    for (const QString &file : {QStringLiteral("NotoSansJP-Regular.otf"), QStringLiteral("NotoSansJP-Bold.otf")}) {
        const int id = QFontDatabase::addApplicationFont(fonts.filePath(file));
        for (const QString &family : QFontDatabase::applicationFontFamilies(id)) {
            for (const QChar::Script script : {QChar::Script_Common, QChar::Script_Han, QChar::Script_Hiragana, QChar::Script_Katakana}) {
                if (!QFontDatabase::applicationFallbackFontFamilies(script).contains(family))
                    QFontDatabase::addApplicationFallbackFontFamily(script, family);
            }
        }
    }
}

} // namespace

void setUpApplication()
{
    QApplication::setOrganizationName(QStringLiteral("chrono-text"));
    QApplication::setApplicationName(QStringLiteral("chrono-text"));
    QApplication::setApplicationVersion(QStringLiteral(CHRONO_TEXT_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("chrono-text"));
    // The fonts only for the editing area, where a theme can name them; Noto Sans, the program's text, comes with the
    // library.
    for (const char *file : {":/fonts/cascadia/CascadiaCode-Regular.ttf", ":/fonts/cascadia/CascadiaCode-Bold.ttf",
                             ":/fonts/cascadia/CascadiaCode-Italic.ttf", ":/fonts/cascadia/CascadiaCode-BoldItalic.ttf",
                             ":/fonts/cascadia/CascadiaMono-Regular.ttf", ":/fonts/cascadia/CascadiaMono-Bold.ttf",
                             ":/fonts/cascadia/CascadiaMono-Italic.ttf", ":/fonts/cascadia/CascadiaMono-BoldItalic.ttf",
                             ":/fonts/source-code-pro/SourceCodePro-Regular.ttf", ":/fonts/source-code-pro/SourceCodePro-Bold.ttf",
                             ":/fonts/source-code-pro/SourceCodePro-It.ttf", ":/fonts/source-code-pro/SourceCodePro-BoldIt.ttf",
                             ":/fonts/roboto-mono/RobotoMono-Regular.ttf", ":/fonts/roboto-mono/RobotoMono-Bold.ttf",
                             ":/fonts/roboto-mono/RobotoMono-Italic.ttf", ":/fonts/roboto-mono/RobotoMono-BoldItalic.ttf"})
        QFontDatabase::addApplicationFont(QLatin1String(file));
    useJapaneseFontWhenMissing();
    // The library's look: the program's text in Noto Sans 10pt, never the desktop's font or size
    // (cpp-application-requirements.md, sections 10.1 item 4 and 14); the message boxes and the windows with sections drawn
    // at the program's UI scaling with its own icons (section 2.1); every menu and dropdown list inside its window.
    chrono::useLibraryLook();
    // US English is the primary language: the code holds its words, and its file holds the singular and plural of
    // every count. Another language is installed after it and goes first.
    static QTranslator usEnglish;
    if (usEnglish.isEmpty() && usEnglish.load(QStringLiteral(":/i18n/chrono-text_en_US")))
        QApplication::installTranslator(&usEnglish);
#ifdef Q_OS_WIN
    chrono_text::useWindowsWords();
#endif
}

QStringList ownArguments(int argc, char *argv[])
{
    QStringList arguments;
#ifdef Q_OS_WIN
    // What Windows gives in `argv` lacks every letter that the code page of the computer doesn't have.
    Q_UNUSED(argc)
    Q_UNUSED(argv)
    int count = 0;
    if (LPWSTR *all = CommandLineToArgvW(GetCommandLineW(), &count); all != nullptr) {
        for (int index = 0; index < count; ++index)
            arguments.append(QString::fromWCharArray(all[index]));
        LocalFree(all);
    }
#else
    for (int index = 0; index < argc; ++index)
        arguments.append(QString::fromLocal8Bit(argv[index]));
#endif
    return arguments;
}

QString settingsProblemText(const chrono_text::settings_folder::Problem &problem)
{
    switch (problem.kind) {
    case chrono_text::settings_folder::Problem::Kind::None:
        break;
    case chrono_text::settings_folder::Problem::Kind::Unreachable:
        return QCoreApplication::translate("Application", "The folder of the settings, \"%1\", can't be reached: Chrono Text uses the settings of this computer until the next start, and doesn't keep changes to them.").arg(chrono_text::shownPath(problem.folder));
    case chrono_text::settings_folder::Problem::Kind::NotMoved:
        return QCoreApplication::translate("Application", "The settings could not be moved to \"%1\", so they stay where they were.").arg(chrono_text::shownPath(problem.folder));
    }
    return {};
}

QString olderThemesText(const QStringList &files)
{
    if (files.isEmpty())
        return {};
    return QCoreApplication::translate("Application", "Chrono Text has a new kind of theme files. These themes of yours could not be converted to it:\n\n%1").arg(chrono_text::shownPath(files.join(QLatin1Char('\n'))));
}

std::optional<chrono_text::Theme> themeAsked(const QStringList &arguments)
{
    std::optional<chrono_text::Theme> asked;
    for (const QString &each : arguments.mid(1)) {
        if (each == QLatin1String("--dark"))
            asked = chrono_text::Theme::Dark;
        else if (each == QLatin1String("--light"))
            asked = chrono_text::Theme::Light;
    }
    return asked;
}

bool trayAsked(const QStringList &arguments)
{
    return arguments.mid(1).contains(QStringLiteral("-systemtray"));
}

std::optional<QPoint> positionAsked(const QStringList &arguments)
{
    const QString option = QStringLiteral("-position=");
    for (const QString &each : arguments.mid(1)) {
        if (!each.startsWith(option))
            continue;
        const QStringList numbers = each.mid(option.size()).split(QLatin1Char(','));
        bool isX = false;
        bool isY = false;
        const int x = numbers.size() == 2 ? numbers[0].toInt(&isX) : 0;
        const int y = numbers.size() == 2 ? numbers[1].toInt(&isY) : 0;
        if (isX && isY)
            return QPoint(x, y);
    }
    return std::nullopt;
}

bool multiInstanceAsked(const QStringList &arguments)
{
    return arguments.mid(1).contains(QStringLiteral("-multiInst"));
}

QString movedTabAsked(const QStringList &arguments)
{
    const QString option = QStringLiteral("-movedTab=");
    for (const QString &each : arguments.mid(1)) {
        if (each.startsWith(option))
            return each.mid(option.size());
    }
    return {};
}

QStringList filesAsked(const QStringList &arguments)
{
    QStringList files;
    for (const QString &each : arguments.mid(1)) {
        if (!each.startsWith(QLatin1Char('-')))
            files.append(QDir::cleanPath(QFileInfo(each).absoluteFilePath()));
    }
    return files;
}
