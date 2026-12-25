#include "application_setup.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/settings_folder.h"
#include "documents/text_styler.h"
#include "settings/application_color.h"
#include "chrono/look/contrast.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"

#include <ScintillaEditBase.h>

#include <QApplication>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QFile>
#include <QFileInfo>
#include <QFontInfo>
#include <QStandardPaths>
#include <QMenu>
#include <QMenuBar>
#include <QProxyStyle>
#include <QSettings>
#include <QStyle>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_appearance.cpp 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.3.181: The small tabs have less room at their sides
// v1.3.176: Chrono Text in twelve more languages
// v1.2.172: Also runs on Windows
// v1.1.153: The colours are those of the library's built-in themes
// v1.0.133: Uses the Chrono C++ library
// v0.0.30: The outlines at every scale; the default language
// v0.0.10: Ctrl+Alt++, Ctrl+Alt+= and Ctrl+Alt+- change the scale by a step, Ctrl+Alt+0 resets it, and it is stored
// v0.0.9: The menu bar and a menu row are half and double their size at 50% and 200%, within 1 pixel
// v0.0.6: Initial release: the Chrono palette in both themes, --dark and --light, Noto Sans 10pt and the UI scaling

using chrono_text::Appearance;
using chrono_text::Theme;

using chrono_text::setProgramScale;
using chrono_text::ColourRole;

class TestAppearance : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void theDarkThemeUsesTheChronoPalette();
    void theLightThemeUsesTheChronoPalette();
    void darkAndLightChooseTheThemeOfThisRun();
    void highContrastHasItsOwnColorsAndItsOwnEditorTheme_data();
    void highContrastHasItsOwnColorsAndItsOwnEditorTheme();
    void customIsKeptOnlyWhenSavedAndCanBePutBack();
    void customWithoutItsFileFollowsTheSystem();
    void theProgramFontIsNotoSansAtTenPoints();
    void theMenusScaleWithTheUiScaling();
    void theScaleKeysChangeAndStoreTheScale();
    void theOutlinesStayInsideAtEveryScale();
    void theDefaultLanguageIsOneTheProgramHas();
    void aKeptLanguageWithoutATranslationShowsUsEnglish();

private:
    QTemporaryDir m_folder;
};

namespace {

QString customFile()
{
    return chrono_text::settings_folder::folder() + QStringLiteral("ui-themes/custom.json");
}

} // namespace

void TestAppearance::initTestCase()
{
    QVERIFY(m_folder.isValid());
    QStandardPaths::setTestModeEnabled(true);
    QFile::remove(customFile());
    setUpApplication();
}

void TestAppearance::theDarkThemeUsesTheChronoPalette()
{
    QSettings settings(m_folder.filePath(QStringLiteral("dark.conf")), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Dark);
    QCOMPARE(QApplication::palette().color(QPalette::Window), chrono_text::ColourTable::dark().colour(chrono_text::ColourRole::WindowBackground));
    QCOMPARE(QApplication::palette().color(QPalette::WindowText), chrono_text::ColourTable::dark().colour(chrono_text::ColourRole::Text));
    QCOMPARE(QApplication::palette("QMenu").color(QPalette::Window), chrono_text::ColourTable::dark().colour(chrono_text::ColourRole::MenuBackground));
    const auto *scaled = qobject_cast<QProxyStyle *>(QApplication::style());
    QVERIFY(scaled != nullptr);
    QCOMPARE(qobject_cast<QProxyStyle*>(scaled->baseStyle())->baseStyle()->name(), QStringLiteral("fusion"));
}

void TestAppearance::theLightThemeUsesTheChronoPalette()
{
    QSettings settings(m_folder.filePath(QStringLiteral("light.conf")), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Light);
    QCOMPARE(QApplication::palette().color(QPalette::Window), chrono_text::ColourTable::light().colour(chrono_text::ColourRole::WindowBackground));
    QCOMPARE(QApplication::palette().color(QPalette::WindowText), chrono_text::ColourTable::light().colour(chrono_text::ColourRole::Text));
    QCOMPARE(QApplication::palette("QMenu").color(QPalette::Window), chrono_text::ColourTable::light().colour(chrono_text::ColourRole::MenuBackground));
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
    QCOMPARE(QApplication::palette().color(QPalette::Window), chrono_text::ColourTable::dark().colour(chrono_text::ColourRole::WindowBackground));
    QCOMPARE(settings.value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("light"));
}

void TestAppearance::highContrastHasItsOwnColorsAndItsOwnEditorTheme_data()
{
    QTest::addColumn<QString>("word");
    QTest::addColumn<QColor>("background");
    QTest::addColumn<QString>("editorTheme");
    QTest::newRow("dark") << "high-contrast-dark" << QColor(0, 0, 0) << QString(chrono_text::text_themes::highContrastDarkDefault);
    QTest::newRow("light") << "high-contrast-light" << QColor(255, 255, 255) << QString(chrono_text::text_themes::highContrastLightDefault);
}

void TestAppearance::highContrastHasItsOwnColorsAndItsOwnEditorTheme()
{
    QFETCH(QString, word);
    QFETCH(QColor, background);
    QFETCH(QString, editorTheme);
    QSettings settings(m_folder.filePath(word + QStringLiteral(".conf")), QSettings::IniFormat);
    settings.setValue(QStringLiteral("appearance/theme"), word);
    Appearance appearance(settings);
    QCOMPARE(chrono::themeName(appearance.theme()), word);
    QCOMPARE(QApplication::palette().color(QPalette::Window), background);
    MainWindow window(&settings);
    QCOMPARE(window.textStyler()->themeInUse(), editorTheme);
    // What only this program draws is seen on it too.
    for (const char *name : {"toolbar_red", "toolbar_green", "toolbar_blue", "toolbar_purple", "toolbar_cyan", "toolbar_olive", "toolbar_yellow", "toolbar_own", "unsaved_changes_dot"})
        QVERIFY2(chrono::contrast(chrono_text::applicationColor(name), background) >= 7, name);
    appearance.save();
    QCOMPARE(settings.value(QStringLiteral("appearance/theme")).toString(), word);
}

void TestAppearance::customIsKeptOnlyWhenSavedAndCanBePutBack()
{
    const QString file = customFile();
    QVERIFY(!QFileInfo::exists(file));
    QSettings settings(m_folder.filePath(QStringLiteral("custom.conf")), QSettings::IniFormat);
    const QColor blue(1, 2, 80);
    const QColor green(1, 80, 2);
    chrono::ColourTable imported = chrono::ColourTable::dark();
    imported.setBase(chrono::BaseColour::Background, blue);
    {
        Appearance appearance(settings, Theme::Light);
        QVERIFY(!appearance.custom().isThere());
        appearance.custom().use(imported);
        appearance.setTheme(Theme::Custom);
        QCOMPARE(appearance.theme(), Theme::Custom);
        QCOMPARE(QApplication::palette().color(QPalette::Window), blue);
        QVERIFY(appearance.custom().isNew() && !QFileInfo::exists(file));
        // Put back: there is none again.
        appearance.custom().putBack();
        appearance.setTheme(Theme::Light);
        QVERIFY(!appearance.custom().isThere() && !appearance.custom().isNew());
        appearance.custom().use(imported);
        appearance.setTheme(Theme::Custom);
        // The theme is not kept before its colors are.
        appearance.save();
        QVERIFY(settings.value(QStringLiteral("appearance/theme")).toString() != QLatin1String("custom"));
        QVERIFY(appearance.custom().keep());
        appearance.save();
        QVERIFY(!appearance.custom().isNew() && QFileInfo::exists(file));
        // One set: another import takes its place, and the former comes back.
        chrono::ColourTable other = chrono::ColourTable::light();
        other.setColour(chrono::ColourRole::WindowBackground, green);
        appearance.custom().use(other);
        appearance.setTheme(Theme::Custom);
        QVERIFY(!chrono::isDark(Theme::Custom));
        QCOMPARE(QApplication::palette().color(QPalette::Window), green);
        appearance.custom().putBack();
        appearance.setTheme(Theme::Custom);
        QCOMPARE(QApplication::palette().color(QPalette::Window), blue);
    }
    Appearance next(settings);
    QCOMPARE(next.theme(), Theme::Custom);
    QCOMPARE(QApplication::palette().color(QPalette::Window), blue);
}

void TestAppearance::customWithoutItsFileFollowsTheSystem()
{
    QSettings settings(m_folder.filePath(QStringLiteral("custom.conf")), QSettings::IniFormat);
    const QString file = customFile();
    QVERIFY(QFileInfo::exists(file));
    QFile broken(file);
    QVERIFY(broken.open(QIODevice::WriteOnly) && broken.write("{\"ui-theme\": {") > 0);
    broken.close();
    {
        Appearance appearance(settings);
        QCOMPARE(appearance.theme(), Theme::System);
        QVERIFY(!appearance.custom().isThere());
    }
    QVERIFY(QFile::remove(file));
    const Appearance appearance(settings);
    QCOMPARE(appearance.theme(), Theme::System);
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
    QMenu *file = window.menuBar()->actions().first()->menu();
    QAction *firstItem = file->actions().first();
    struct Measured
    {
        int bar = 0;
        QSize row;
        qreal line = 0;
    };
    const auto measuredAt = [&window, file, firstItem](int percent) {
        chrono_text::setProgramScale(percent);
        QCoreApplication::processEvents();
        file->adjustSize();
        return Measured{window.menuBar()->sizeHint().height(), file->actionGeometry(firstItem).size(),
                        QFontMetricsF(window.menuBar()->font()).height()};
    };
    const Measured full = measuredAt(100);
    const Measured half = measuredAt(50);
    const Measured twice = measuredAt(200);
    const auto near = [](qreal measured, qreal expected) { return qAbs(measured - expected) <= 1.0; };
    const auto report = [](const char *what, qreal measured, qreal atFull) {
        return qPrintable(QStringLiteral("%1: %2, at 100%: %3").arg(QLatin1String(what)).arg(measured).arg(atFull));
    };
    // The words scale exactly, and so does the room around them: the menu bar and a menu row are half and double.
    QVERIFY2(qAbs(half.line * 2 - full.line) < 0.5, report("line at 50%", half.line, full.line));
    QVERIFY2(qAbs(twice.line - full.line * 2) < 0.5, report("line at 200%", twice.line, full.line));
    QVERIFY2(near(half.bar, full.bar / 2.0), report("menu bar at 50%", half.bar, full.bar));
    QVERIFY2(near(twice.bar, full.bar * 2.0), report("menu bar at 200%", twice.bar, full.bar));
    QVERIFY2(near(half.row.height(), full.row.height() / 2.0), report("row height at 50%", half.row.height(), full.row.height()));
    QVERIFY2(near(twice.row.height(), full.row.height() * 2.0), report("row height at 200%", twice.row.height(), full.row.height()));
#ifndef Q_OS_WIN  // small letters are fitted to whole pixels there
    QVERIFY2(near(half.row.width(), full.row.width() / 2.0), report("row width at 50%", half.row.width(), full.row.width()));
    QVERIFY2(near(twice.row.width(), full.row.width() * 2.0), report("row width at 200%", twice.row.width(), full.row.width()));
#endif
    chrono_text::setProgramScale(100);
}

void TestAppearance::theScaleKeysChangeAndStoreTheScale()
{
    QSettings settings(m_folder.filePath(QStringLiteral("keys.conf")), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Light);
    chrono_text::setProgramScale(100);
    MainWindow window(&settings);
    window.show();
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    QWidget *typing = window.textArea();
    const auto press = [typing](Qt::Key key, Qt::KeyboardModifiers more = {}) {
        QTest::keyClick(typing, key, Qt::ControlModifier | Qt::AltModifier | more);
        QCoreApplication::processEvents();
    };
    const auto stored = [&settings] { return settings.value(QStringLiteral("appearance/scale")).toInt(); };

    press(Qt::Key_Plus);
    QCOMPARE(chrono_text::programScale(), 105);
    QCOMPARE(stored(), 105);
    press(Qt::Key_Equal);
    QCOMPARE(chrono_text::programScale(), 110);
    press(Qt::Key_Minus);
    QCOMPARE(chrono_text::programScale(), 105);
    QCOMPARE(stored(), 105);
    press(Qt::Key_0);
    QCOMPARE(chrono_text::programScale(), 100);
    QCOMPARE(stored(), 100);

    // It stops at 200% and at 50%.
    chrono_text::setProgramScale(200);
    press(Qt::Key_Equal);
    QCOMPARE(chrono_text::programScale(), 200);
    chrono_text::setProgramScale(50);
    press(Qt::Key_Minus);
    QCOMPARE(chrono_text::programScale(), 50);
    press(Qt::Key_0);
    QCOMPARE(chrono_text::programScale(), 100);
}

void TestAppearance::theOutlinesStayInsideAtEveryScale()
{
    QSettings settings(m_folder.filePath("outlines.conf"), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Light);
    QWidget window;
    auto *column = new QVBoxLayout(&window);
    auto *button = new QPushButton("Restore Defaults");
    auto *field = new QLineEdit;
    auto *box = new QSpinBox;
    for (QWidget *each : std::initializer_list<QWidget *>{button, field, box}) {
        each->setFocusPolicy(Qt::NoFocus);
        column->addWidget(each, 0, Qt::AlignLeft);
    }
    window.show();
    for (const int percent : {50, 75, 100, 110, 125, 150, 175, 200}) {
        setProgramScale(percent);
        QCoreApplication::processEvents();
        for (const auto &[widget, line] : std::initializer_list<std::pair<QWidget *, ColourRole>>{
                 {button, ColourRole::ButtonBorder}, {field, ColourRole::FieldBorder}, {box, ColourRole::FieldBorder}}) {
            const QImage picture = widget->grab().toImage();
            const int right = picture.width() - 1;
            const int bottom = picture.height() - 1;
            for (const QPoint &edge : {QPoint(right / 2, 0), QPoint(right / 2, bottom), QPoint(0, bottom / 2), QPoint(right, bottom / 2)}) {
                QVERIFY2(picture.pixelColor(edge) == chrono_text::coloursOf(widget).colour(line),
                         qPrintable(QString("%1 at %2%: %3 at %4,%5").arg(widget->metaObject()->className()).arg(percent)
                                        .arg(picture.pixelColor(edge).name()).arg(edge.x()).arg(edge.y())));
            }
        }
    }
    setProgramScale(100);
}

void TestAppearance::theDefaultLanguageIsOneTheProgramHas()
{
    QCOMPARE(Appearance::languages().size(), 13);
    QCOMPARE(Appearance::defaultLanguage("nl_NL"), QString("nl"));
    QCOMPARE(Appearance::defaultLanguage("no_NO"), QString("nb"));
    QCOMPARE(Appearance::defaultLanguage("pt_BR"), QString("en_US"));
    const QList<Appearance::Language> more = {{"en_US", ""}, {"en_GB", ""}, {"nl", ""}, {"nb", ""}};
    QCOMPARE(Appearance::defaultLanguage("nl_BE", more), QString("nl"));
    QCOMPARE(Appearance::defaultLanguage("no_NO", more), QString("nb"));
    QCOMPARE(Appearance::defaultLanguage("en_GB", more), QString("en_GB"));
    QCOMPARE(Appearance::defaultLanguage("fr_FR", more), QString("en_US"));
}

void TestAppearance::aKeptLanguageWithoutATranslationShowsUsEnglish()
{
    QSettings settings(m_folder.filePath("language.conf"), QSettings::IniFormat);
    settings.setValue("appearance/language", "pl");
    Appearance appearance(settings);
    QCOMPARE(appearance.language(), QString("en_US"));
}

QTEST_MAIN(TestAppearance)
#include "test_appearance.moc"
