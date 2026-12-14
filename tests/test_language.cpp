#include "main_window.h"
#include "menus/menus.h"

#include <QAction>
#include <QFile>
#include <QMenu>
#include <QMenuBar>
#include <QSet>
#include <QTranslator>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_language.cpp 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: The menu "?" too
// v0.0.5: Initial release: the menus change language at once, and every menu text is in the template

namespace {

// The msgid lines of a .pot file, with their escapes undone.
QSet<QString> templateTexts(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    QSet<QString> texts;
    const QString prefix = QStringLiteral("msgid \"");
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (!line.startsWith(prefix) || !line.endsWith(QLatin1Char('"')))
            continue;
        QString text = line.mid(prefix.size(), line.size() - prefix.size() - 1);
        text.replace(QStringLiteral("\\\""), QStringLiteral("\""));
        text.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
        texts.insert(text);
    }
    return texts;
}

QAction *firstItem(QMenu *menu)
{
    for (QAction *action : menu->actions()) {
        if (!action->isSeparator())
            return action;
    }
    return nullptr;
}

} // namespace

class TestLanguage : public QObject
{
    Q_OBJECT

private slots:
    void theMenusChangeLanguageWithoutARestart();
    void everyMenuTextIsInTheTemplate();
};

void TestLanguage::theMenusChangeLanguageWithoutARestart()
{
    MainWindow window;
    QAction *fileMenu = window.menuBar()->actions().first();
    QCOMPARE(fileMenu->text(), QStringLiteral("&File"));
    QCOMPARE(firstItem(fileMenu->menu())->text(), QStringLiteral("&New"));

    QTranslator german;
    QVERIFY(german.load(QStringLiteral(":/test-i18n/test_language_de.qm")));
    QCoreApplication::installTranslator(&german);
    QCoreApplication::processEvents();
    QCOMPARE(fileMenu->text(), QStringLiteral("&Datei"));
    QCOMPARE(firstItem(fileMenu->menu())->text(), QStringLiteral("&Neu"));

    QCoreApplication::removeTranslator(&german);
    QCoreApplication::processEvents();
    QCOMPARE(fileMenu->text(), QStringLiteral("&File"));
    QCOMPARE(firstItem(fileMenu->menu())->text(), QStringLiteral("&New"));
}

void TestLanguage::everyMenuTextIsInTheTemplate()
{
    const QSet<QString> texts = templateTexts(QStringLiteral(CHRONO_TEXT_SOURCE_DIR "/translations/chrono-text.pot"));
    QVERIFY(!texts.isEmpty());
    for (const MenuDefinition *menu : {&fileMenu(), &editMenu(), &searchMenu(), &viewMenu(), &encodingMenu(), &helpMenu()}) {
        QVERIFY2(texts.contains(QString::fromUtf8(menu->title)), menu->title);
        for (const MenuLine &line : menu->lines) {
            if (QLatin1String(line.text) == QLatin1String(menuSeparator))
                continue;
            QVERIFY2(texts.contains(QString::fromUtf8(line.text)), line.text);
        }
    }
}

QTEST_MAIN(TestLanguage)
#include "test_language.moc"
