// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Text, a text editor for Linux.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "user_folders.h"
#include "theme_editor_fixture.h"

#include "settings/installed_fonts.h"

#include <QCheckBox>
#include <QDateTime>
#include <QFile>
#include <QSet>

// --- Version ------------------------------------------------------------
// test_installed_fonts.cpp 1.3.177

// --- Version history ----------------------------------------------------
// v1.3.177: The two default themes name Cascadia Mono
// v1.2.172: Also runs on Windows
// v1.2.160: Files with clear names and places
// v0.2.118: Fonts for Chinese, Japanese and Korean and Display fonts of a listed font have no entry of their own
// v0.2.117: A font for one writing system of a listed font has no entry of its own
// v0.2.116: One entry for each font, which are monospaced, the box Only monospaced and the width of the list
// v0.2.115: Initial release

// A font installed or removed while the program runs works at the next opening of Settings or the Theme Editor. The program sees only a font folder
// of the test, never the fonts of the computer.

namespace {

QString fontFolder;

// Cascadia Code under another name, which no computer has.
QByteArray newFont()
{
    QFile shipped(":/fonts/cascadia/CascadiaCode-Regular.ttf");
    if (!shipped.open(QIODevice::ReadOnly))
        return {};
    QByteArray font = shipped.readAll();
    font.replace("Cascadia Code", "Cascadia Test");
    QByteArray wide;
    QByteArray other;
    for (const char sign : QByteArray("Cascadia Code"))
        wide += QByteArray(1, '\0') + sign;
    for (const char sign : QByteArray("Cascadia Test"))
        other += QByteArray(1, '\0') + sign;
    return font.replace(wide, other);
}

// The font library notices changes made after the second in which it last looked.
void nextSecond()
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    QTRY_VERIFY_WITH_TIMEOUT(QDateTime::currentSecsSinceEpoch() > now, 2000);
}

} // namespace

class TestInstalledFonts : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void cleanup() { finish(); }

    void aFontWorksAtTheNextOpening();
    void aFontHasOneEntry();
    void aFontCoveredByAListedFontHasNoEntry();
    void theListHasTheFontsOfTheProgram();
    void onlyMonospacedFontsAtFirst();
    void theBoxIsTheSameInBothWindowsAndKept();

private:
    QByteArray font() const;
    ThemeChoicePage *settingsPage() const { return m_preferences->window()->findChild<ThemeChoicePage *>(); }
};

QByteArray TestInstalledFonts::font() const
{
    QByteArray name(100, '\0');
    area()->send(SCI_STYLEGETFONT, STYLE_DEFAULT, reinterpret_cast<Scintilla::sptr_t>(name.data()));
    return name.left(name.indexOf('\0'));
}

void TestInstalledFonts::aFontWorksAtTheNextOpening()
{
#ifdef Q_OS_WIN
    QSKIP("Windows has other fonts, and tells of new ones by itself");
#endif
    m_folder = std::make_unique<QTemporaryDir>();
    useConfigFolder(m_folder->path());
    QVERIFY(QDir().mkpath(folder() + "themes"));
    m_settings = std::make_unique<QSettings>(folder() + "settings.conf", QSettings::IniFormat);
    m_settings->setValue("editor/font-family", "Cascadia Test");
    m_settings->setValue("editor/themes-choose-font", false);
    open();
    m_preferences->open();
    QCOMPARE(font(), QByteArray("Cascadia Mono"));
    QCOMPARE(settingsPage()->familyList()->currentText(), QString("Cascadia Test (not on this computer)"));
    QCOMPARE(page()->fontList()->findText("Cascadia Test"), -1);
    // Installed.
    const QByteArray bytes = newFont();
    QVERIFY(bytes.contains(QByteArray("\0T\0e\0s\0t", 8)));
    nextSecond();
    QFile file(fontFolder + "/CascadiaTest.ttf");
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
    file.close();
    m_preferences->open();
    QCOMPARE(settingsPage()->familyList()->currentText(), QString("Cascadia Test"));
    QCOMPARE(font(), QByteArray("Cascadia Test"));
    m_preferences->openThemeEditor();
    QVERIFY(page()->fontList()->findText("Cascadia Test") >= 0);
    // Removed.
    nextSecond();
    QVERIFY(QFile::remove(fontFolder + "/CascadiaTest.ttf"));
    m_preferences->openThemeEditor();
    QCOMPARE(page()->fontList()->findText("Cascadia Test"), -1);
    QCOMPARE(font(), QByteArray("Cascadia Mono"));
    m_preferences->open();
    QCOMPARE(settingsPage()->familyList()->currentText(), QString("Cascadia Test (not on this computer)"));
}

void TestInstalledFonts::aFontHasOneEntry()
{
    start();
    using font_names::mainFont;
    QCOMPARE(font_names::withoutMaker("Nimbus Sans [urw]"), QString("Nimbus Sans"));
    QCOMPARE(font_names::withoutMaker("Nimbus Sans"), QString("Nimbus Sans"));
    const QSet<QString> all{"IBM Plex Sans", "Nimbus Sans", "Cascadia Code", "Noto Sans CJK JP", "Noto Sans CJK KR"};
    for (const char *weight : {"IBM Plex Sans Medm", "IBM Plex Sans SmBld", "IBM Plex Sans Text", "IBM Plex Sans Light", "IBM Plex Sans Thin",
                               "IBM Plex Sans Var", "IBM Plex Sans Condensed", "IBM Plex Sans Condensed SemiBold"})
        QCOMPARE(mainFont(weight, all, "JP"), QString("IBM Plex Sans"));
    QCOMPARE(mainFont("Cascadia Code NF", all, "JP"), QString("Cascadia Code"));
    QCOMPARE(mainFont("Cascadia Code PL", all, "JP"), QString("Cascadia Code"));
    QCOMPARE(mainFont("Noto Sans CJK KR", all, "JP"), QString("Noto Sans CJK JP"));
    QCOMPARE(mainFont("Noto Sans CJK JP", all, "KR"), QString("Noto Sans CJK KR"));
    // Without the font it belongs to, it stays itself; Narrow is a font of its own.
    QCOMPARE(mainFont("Source Sans Light", all, "JP"), QString("Source Sans Light"));
    QCOMPARE(mainFont("Nimbus Sans Narrow", all, "JP"), QString("Nimbus Sans Narrow"));
    QCOMPARE(mainFont("Noto Sans CJK TC", {"Noto Sans CJK TC"}, "JP"), QString("Noto Sans CJK TC"));
}

void TestInstalledFonts::aFontCoveredByAListedFontHasNoEntry()
{
    start();
    using font_names::isCoveredByAListedFont;
    const QStringList listed{"IBM Plex Sans", "Noto Sans", "Noto Serif", "Noto Sans Mono", "Noto Mono", "P052"};
    for (const char *family : {"IBM Plex Sans Arabic", "IBM Plex Sans Devanagari", "IBM Plex Sans Hebrew", "IBM Plex Sans Thai",
                               "IBM Plex Sans Thai Looped", "Noto Sans Hebrew", "Noto Serif Bengali", "Noto Sans Arabic UI",
                               "Noto Sans CJK JP", "Noto Sans Mono CJK JP", "Noto Serif CJK JP", "Noto Sans CJK KR", "Noto Sans CJK SC",
                               "Noto Sans CJK TC", "Noto Sans CJK HK", "Noto Sans CJK", "Noto Sans Display", "Noto Serif Display"})
        QVERIFY2(isCoveredByAListedFont(family, listed), family);
    // Without its font in the list, or with another word behind it, it stays; so do fonts of their own.
    for (const char *family : {"Source Sans Thai", "Source Han Sans CJK JP", "Noto Sans Mono", "Noto Mono", "P052", "Noto Sans Thaiish",
                               "Noto Sans CJKV", "Noto Sans Displayed", "Noto Sans", "Thai", "Display"})
        QVERIFY2(!isCoveredByAListedFont(family, listed), family);
}

void TestInstalledFonts::theListHasTheFontsOfTheProgram()
{
    start();
    InstalledFonts &fonts = InstalledFonts::instance();
    for (const char *family : {"Cascadia Code", "Cascadia Mono", "Source Code Pro", "Roboto Mono", "Noto Sans Mono", "Noto Sans"}) {
        QVERIFY2(fonts.families().contains(family), family);
        QVERIFY(fonts.isInstalled(QString(family).toUpper()));
    }
    for (const char *family : {"Cascadia Code", "Cascadia Mono", "Source Code Pro", "Roboto Mono", "Noto Sans Mono"})
        QVERIFY2(fonts.isMonospaced(family), family);
    QVERIFY(!fonts.isMonospaced("Noto Sans"));
#ifndef Q_OS_WIN
    QVERIFY(!fonts.isInstalled("Consolas"));
#endif
    QVERIFY(std::is_sorted(fonts.families().cbegin(), fonts.families().cend(), [](const QString &one, const QString &other) {
        return QString::compare(one, other, Qt::CaseInsensitive) < 0;
    }));
}

void TestInstalledFonts::onlyMonospacedFontsAtFirst()
{
#ifdef Q_OS_WIN
    QSKIP("Windows has other fonts, and tells of new ones by itself");
#endif
    start();
    m_preferences->open();
    ThemeChoicePage *settings = settingsPage();
    QComboBox *list = settings->familyList();
    settings->themesDecideBox()->setChecked(false);  // the default theme sets the font
    QVERIFY(settings->onlyMonospacedBox()->isChecked());
    QCOMPARE(list->findText("Noto Sans"), -1);
    QVERIFY(list->findText("Source Code Pro") >= 0);
    const int width = list->width();
    QVERIFY(width >= list->fontMetrics().horizontalAdvance("Noto Sans Mono"));
    settings->onlyMonospacedBox()->setChecked(false);
    QVERIFY(list->findText("Noto Sans") >= 0);
    QCOMPARE(list->width(), width);  // the list doesn't change its width
    // A font that is chosen stays, also when it isn't monospaced.
    list->setCurrentIndex(list->findText("Noto Sans"));
    emit list->activated(list->currentIndex());
    settings->onlyMonospacedBox()->setChecked(true);
    QCOMPARE(list->currentText(), QString("Noto Sans"));
    QCOMPARE(list->findText("Noto Sans Mono") >= 0, true);
    QCOMPARE(font(), QByteArray("Noto Sans"));
    m_preferences->window()->okButton()->click();
}

void TestInstalledFonts::theBoxIsTheSameInBothWindowsAndKept()
{
    start();
    m_preferences->open();
    m_preferences->openThemeEditor();
    window()->showLanguage({});
    QVERIFY(page()->onlyMonospacedBox()->isChecked());
    QCOMPARE(page()->fontList()->findText("Noto Sans"), -1);
    page()->onlyMonospacedBox()->setChecked(false);
    QVERIFY(page()->fontList()->findText("Noto Sans") >= 0);
    QVERIFY(!settingsPage()->onlyMonospacedBox()->isChecked());
    QVERIFY(settingsPage()->familyList()->findText("Noto Sans") >= 0);
    QCOMPARE(m_settings->value("editor/only-monospaced-fonts").toBool(), false);
    // Export, import and Restore Defaults.
    QSettings exported(m_folder->filePath("exported.ini"), QSettings::IniFormat);
    settingsPage()->write(exported);
    QCOMPARE(exported.value("editor/only-monospaced-fonts").toBool(), false);
    exported.setValue("editor/only-monospaced-fonts", true);
    settingsPage()->load(exported);
    QVERIFY(page()->onlyMonospacedBox()->isChecked());
    settingsPage()->onlyMonospacedBox()->setChecked(false);
    settingsPage()->restoreDefaults();
    QVERIFY(settingsPage()->onlyMonospacedBox()->isChecked());
    QVERIFY(m_settings->value("editor/only-monospaced-fonts").toBool());
    InstalledFonts::instance().setOnlyMonospaced(true);
}

int main(int argc, char **argv)
{
    // Before Qt reads the fonts: a font folder of the test alone.
    const QTemporaryDir fonts;
    fontFolder = fonts.filePath("fonts");
    QDir().mkpath(fontFolder);
    const QString configuration = fonts.filePath("fonts.conf");
    QFile file(configuration);
    if (!file.open(QIODevice::WriteOnly))
        return 1;
    file.write("<?xml version=\"1.0\"?><!DOCTYPE fontconfig SYSTEM \"fonts.dtd\"><fontconfig><dir>" + fontFolder.toUtf8() + "</dir><cachedir>" +
               fonts.filePath("cache").toUtf8() + "</cachedir></fontconfig>");
    file.close();
    qputenv("FONTCONFIG_FILE", configuration.toUtf8());
    QApplication application(argc, argv);
    TestInstalledFonts test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_installed_fonts.moc"
