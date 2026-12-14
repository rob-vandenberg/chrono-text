#include "application_setup.h"

#include "language_switch.h"

#include <QApplication>
#include <QFile>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// application_setup.cpp 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Initial release: the names, the settings' place and the language

namespace {

bool programHasLanguage(const QString &code)
{
    return QFile::exists(QStringLiteral(":/i18n/chrono-text_%1.qm").arg(code));
}

} // namespace

void setUpApplication()
{
    QApplication::setOrganizationName(QStringLiteral("chrono-text"));
    QApplication::setApplicationName(QStringLiteral("chrono-text"));
    QApplication::setApplicationVersion(QStringLiteral(CHRONO_TEXT_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("chrono-text"));
    // US English is the primary language: the code holds its words, and its file holds the singular and plural of
    // every count. Another language is installed after it and goes first.
    static QTranslator usEnglish;
    if (usEnglish.isEmpty() && usEnglish.load(QStringLiteral(":/i18n/chrono-text_en_US")))
        QApplication::installTranslator(&usEnglish);
    showLanguage(languageAtStart());
}

QString languageAtStart()
{
    // The group is never named "general": Qt writes it as [%General] and reads it back as General.
    const QString stored = QSettings().value(QStringLiteral("appearance/language")).toString();
    if (!stored.isEmpty() && programHasLanguage(stored))
        return stored;
    const QString computer = QLocale::system().name();
    if (programHasLanguage(computer))
        return computer;
    return QStringLiteral("en_US");
}
