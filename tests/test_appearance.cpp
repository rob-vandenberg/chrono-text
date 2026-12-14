#include "application_setup.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"

#include <QApplication>
#include <QFontInfo>
#include <QMenu>
#include <QMenuBar>
#include <QProxyStyle>
#include <QSettings>
#include <QStyle>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_appearance.cpp 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release: the Chrono palette in both themes, --dark and --light, Noto Sans 10pt and the UI scaling

using chrono_text::Appearance;
using chrono_text::Theme;

class TestAppearance : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void theDarkThemeUsesTheChronoPalette();
    void theLightThemeUsesTheChronoPalette();
    void darkAndLightChooseTheThemeOfThisRun();
    void theProgramFontIsNotoSansAtTenPoints();
    void theMenusScaleWithTheUiScaling();

private:
    QTemporaryDir m_folder;
};

void TestAppearance::initTestCase()
{
    QVERIFY(m_folder.isValid());
    setUpApplication();
}

void TestAppearance::theDarkThemeUsesTheChronoPalette()
{
    QSettings settings(m_folder.filePath(QStringLiteral("dark.conf")), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Dark);
    QCOMPARE(QApplication::palette().color(QPalette::Window), QColor(QStringLiteral("#202326")));
    QCOMPARE(QApplication::palette().color(QPalette::WindowText), QColor(QStringLiteral("#FCFCFC")));
    QCOMPARE(QApplication::palette("QMenu").color(QPalette::Window), QColor(QStringLiteral("#292C30")));
    const auto *scaled = qobject_cast<QProxyStyle *>(QApplication::style());
    QVERIFY(scaled != nullptr);
    QCOMPARE(scaled->baseStyle()->name(), QStringLiteral("fusion"));
}

void TestAppearance::theLightThemeUsesTheChronoPalette()
{
    QSettings settings(m_folder.filePath(QStringLiteral("light.conf")), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Light);
    QCOMPARE(QApplication::palette().color(QPalette::Window), QColor(QStringLiteral("#EFF0F1")));
    QCOMPARE(QApplication::palette().color(QPalette::WindowText), QColor(QStringLiteral("#232629")));
    QCOMPARE(QApplication::palette("QMenu").color(QPalette::Window), QColor(QStringLiteral("#FFFFFF")));
}

void TestAppearance::darkAndLightChooseTheThemeOfThisRun()
{
    const QString program = QStringLiteral("chrono-text");
    QCOMPARE(themeAsked({program, QStringLiteral("--dark")}), std::optional<Theme>(Theme::Dark));
    QCOMPARE(themeAsked({program, QStringLiteral("--light")}), std::optional<Theme>(Theme::Light));
    QCOMPARE(themeAsked({program}), std::optional<Theme>());

    // The stored theme stays as it was.
    QSettings settings(m_folder.filePath(QStringLiteral("asked.conf")), QSettings::IniFormat);
    settings.setValue(QStringLiteral("appearance/theme"), QStringLiteral("light"));
    Appearance appearance(settings, Theme::Dark);
    QCOMPARE(QApplication::palette().color(QPalette::Window), QColor(QStringLiteral("#202326")));
    QCOMPARE(settings.value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("light"));
}

void TestAppearance::theProgramFontIsNotoSansAtTenPoints()
{
    QSettings settings(m_folder.filePath(QStringLiteral("font.conf")), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Light);
    chrono_text::setProgramScale(100);
    const QFont font = QApplication::font();
    QCOMPARE(QFontInfo(font).family(), QStringLiteral("Noto Sans"));
    QCOMPARE(font.pointSizeF(), 10.0);
}

void TestAppearance::theMenusScaleWithTheUiScaling()
{
    QSettings settings(m_folder.filePath(QStringLiteral("scale.conf")), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Light);
    MainWindow window;
    struct Measured
    {
        int bar = 0;
        qreal line = 0;
    };
    const auto measuredAt = [&window](int percent) {
        chrono_text::setProgramScale(percent);
        QCoreApplication::processEvents();
        return Measured{window.menuBar()->sizeHint().height(), QFontMetricsF(window.menuBar()->font()).height()};
    };
    const Measured full = measuredAt(100);
    const Measured half = measuredAt(50);
    const Measured twice = measuredAt(200);
    // The menus' words scale exactly with every step (exact fonts), and the menu bar grows and shrinks with them.
    QVERIFY2(qAbs(half.line * 2 - full.line) < 0.5, qPrintable(QStringLiteral("%1 %2").arg(half.line).arg(full.line)));
    QVERIFY2(qAbs(twice.line - full.line * 2) < 0.5, qPrintable(QStringLiteral("%1 %2").arg(twice.line).arg(full.line)));
    QVERIFY(half.bar < full.bar);
    QVERIFY(twice.bar > full.bar);
    chrono_text::setProgramScale(100);
}

QTEST_MAIN(TestAppearance)
#include "test_appearance.moc"
