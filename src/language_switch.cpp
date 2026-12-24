#include "language_switch.h"

#include "chrono/regional_formats/c_regional_formats.h"
#include "windows_words.h"

#include <QApplication>
#include <QFile>
#include <QEvent>
#include <QTranslator>
#include <QWidget>

#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// language_switch.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The words of Windows stay after another language
// v1.0.146: The names of days and months in Regional Formats follow the program's language (library 2.2.8)
// v0.1.52: shownLanguage
// v0.0.30: Whether a language is carried
// v0.0.5: Initial release, copied from Chrono IP Scanner

namespace {

const QString settersName = QStringLiteral("chrono-translated-texts");

class TextSetters : public QObject
{
public:
    explicit TextSetters(QWidget *owner)
        : QObject(owner)
    {
        setObjectName(settersName);
        owner->installEventFilter(this);
    }

    void add(std::function<void()> setTexts) { m_setters.push_back(std::move(setTexts)); }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == parent() && event->type() == QEvent::LanguageChange) {
            for (const std::function<void()> &setTexts : m_setters)
                setTexts();
        }
        return false;
    }

private:
    std::vector<std::function<void()>> m_setters;
};

QString &shownCode()
{
    static QString code = QStringLiteral("en_US");
    return code;
}

} // namespace

QString shownLanguage()
{
    return shownCode();
}

void showLanguage(const QString &code)
{
    static QTranslator program;
    static QTranslator qtTexts;
    // Also at the start in US English, which installs nothing here: else the names follow the computer's language.
    // Before the texts change, which makes Regional Formats show its legend and examples again.
    CRegionalFormats::setProgramLanguage(code);
    if (code == shownCode())
        return;
    shownCode() = code;
    QApplication::removeTranslator(&qtTexts);
    QApplication::removeTranslator(&program);
    // US English needs nothing above the file setUpApplication installed. A language whose file is missing shows
    // US English too.
    if (code != QLatin1String("en_US") && program.load(QStringLiteral(":/i18n/chrono-text_%1").arg(code))) {
        QApplication::installTranslator(&program);
        if (qtTexts.load(QStringLiteral(":/i18n/qtbase_%1").arg(code)))
            QApplication::installTranslator(&qtTexts);
    }
#ifdef Q_OS_WIN
    chrono_text::useWindowsWords();
#endif
}

bool isLanguageCarried(const QString &code)
{
    return code == QLatin1String("en_US") || QFile::exists(QStringLiteral(":/i18n/chrono-text_%1.qm").arg(code));
}

void showTranslated(QWidget *owner, std::function<void()> setTexts)
{
    setTexts();
    auto *setters = dynamic_cast<TextSetters *>(owner->findChild<QObject *>(settersName, Qt::FindDirectChildrenOnly));
    if (setters == nullptr)
        setters = new TextSetters(owner);
    setters->add(std::move(setTexts));
}
