#include "application_setup.h"

#include "c_message_box.h"
#include "settings/program_scale.h"
#include "toolbar_icon.h"
#include "window_place.h"
#include "shared/popup_placement/c_popup_placement.h"
#include "shared/sections_window/c_window_look.h"
#include "settings/theme.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// application_setup.cpp 0.3.128

// --- Version history ----------------------------------------------------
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

void setUpApplication()
{
    QApplication::setOrganizationName(QStringLiteral("chrono-text"));
    QApplication::setApplicationName(QStringLiteral("chrono-text"));
    QApplication::setApplicationVersion(QStringLiteral(CHRONO_TEXT_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("chrono-text"));
    // The program's text is Noto Sans 10pt, never the desktop's font or size (application-requirements.md, sections
    // 10.1 item 4 and 14); the editing area chooses its own font.
    for (const char *file : {":/fonts/NotoSans-Regular.ttf", ":/fonts/NotoSans-Bold.ttf",
                             ":/fonts/NotoSansMono-Regular.ttf",
                             // Only for the editing area, where a theme can name them.
                             ":/fonts/cascadia/CascadiaCode-Regular.ttf", ":/fonts/cascadia/CascadiaCode-Bold.ttf",
                             ":/fonts/cascadia/CascadiaCode-Italic.ttf", ":/fonts/cascadia/CascadiaCode-BoldItalic.ttf",
                             ":/fonts/cascadia/CascadiaMono-Regular.ttf", ":/fonts/cascadia/CascadiaMono-Bold.ttf",
                             ":/fonts/cascadia/CascadiaMono-Italic.ttf", ":/fonts/cascadia/CascadiaMono-BoldItalic.ttf",
                             ":/fonts/source-code-pro/SourceCodePro-Regular.ttf", ":/fonts/source-code-pro/SourceCodePro-Bold.ttf",
                             ":/fonts/source-code-pro/SourceCodePro-It.ttf", ":/fonts/source-code-pro/SourceCodePro-BoldIt.ttf",
                             ":/fonts/roboto-mono/RobotoMono-Regular.ttf", ":/fonts/roboto-mono/RobotoMono-Bold.ttf",
                             ":/fonts/roboto-mono/RobotoMono-Italic.ttf", ":/fonts/roboto-mono/RobotoMono-BoldItalic.ttf"})
        QFontDatabase::addApplicationFont(QLatin1String(file));
    QFont font = QApplication::font();
    font.setFamily(QStringLiteral("Noto Sans"));
    constexpr double programPoints = 10.0;
    font.setPointSizeF(programPoints);
    QApplication::setFont(font);
    // US English is the primary language: the code holds its words, and its file holds the singular and plural of
    // every count. Another language is installed after it and goes first.
    // The program's own message boxes, drawn at its UI scaling with its own icons (application-requirements.md,
    // section 2.1).
    CMessageBox::setScaling([](int pixels) { return chrono_text::scaledSize(pixels); });
    CMessageBox::setIcons([](CMessageBox::Icon icon) {
        switch (icon) {
        case CMessageBox::Information:
            return chrono_text::toolbarIcon(QStringLiteral("message-information"));
        case CMessageBox::Warning:
            return chrono_text::toolbarIcon(QStringLiteral("message-warning"));
        case CMessageBox::Critical:
            return chrono_text::toolbarIcon(QStringLiteral("message-critical"));
        case CMessageBox::Question:
            return chrono_text::toolbarIcon(QStringLiteral("message-question"));
        case CMessageBox::NoIcon:
            break;
        }
        return QIcon();
    });
    // The same for the windows with sections, such as Settings.
    CWindowLook::setParts({
        .scaledSize = [](double size) { return chrono_text::scaledSize(size); },
        .whenScaled = [](QObject *owner, const std::function<void()> &apply) { chrono_text::whenScaled(owner, apply); },
        .frameColour = [] { return chrono_text::themeColour(chrono_text::ThemeColour::Frame); },
        .icon = [](const QString &name) { return chrono_text::toolbarIcon(name); },
        .keepPlace = [](QWidget *window, QSettings &settings, const QString &key, QSize first, QSize smallest) {
            new chrono_text::WindowPlace(window, settings, key, first, smallest);
        },
    });
    // Every menu and dropdown list opens inside its window when it fits there.
    CPopupPlacement::install();
    static QTranslator usEnglish;
    if (usEnglish.isEmpty() && usEnglish.load(QStringLiteral(":/i18n/chrono-text_en_US")))
        QApplication::installTranslator(&usEnglish);
}

QStringList ownArguments(int argc, char *argv[])
{
    QStringList arguments;
    for (int index = 0; index < argc; ++index)
        arguments.append(QString::fromLocal8Bit(argv[index]));
    return arguments;
}

QString settingsProblemText(const chrono_text::settings_folder::Problem &problem)
{
    switch (problem.kind) {
    case chrono_text::settings_folder::Problem::Kind::None:
        break;
    case chrono_text::settings_folder::Problem::Kind::Unreachable:
        return QCoreApplication::translate("Application", "The folder of the settings, \"%1\", can't be reached: Chrono Text uses the settings of this computer until the next start, and doesn't keep changes to them.").arg(problem.folder);
    case chrono_text::settings_folder::Problem::Kind::NotMoved:
        return QCoreApplication::translate("Application", "The settings could not be moved to \"%1\", so they stay where they were.").arg(problem.folder);
    }
    return {};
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
