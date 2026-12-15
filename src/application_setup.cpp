#include "application_setup.h"

#include "c_message_box.h"
#include "settings/program_scale.h"
#include "toolbar_icon.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// application_setup.cpp 0.0.12

// --- Version history ----------------------------------------------------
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
                             ":/fonts/NotoSansMono-Regular.ttf"})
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

QStringList filesAsked(const QStringList &arguments)
{
    QStringList files;
    for (const QString &each : arguments.mid(1)) {
        if (!each.startsWith(QLatin1Char('-')))
            files.append(QDir::cleanPath(QFileInfo(each).absoluteFilePath()));
    }
    return files;
}
