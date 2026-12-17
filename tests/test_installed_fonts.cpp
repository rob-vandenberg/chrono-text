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

#include "theme_editor_fixture.h"

#include "settings/installed_fonts.h"

#include <QDateTime>
#include <QFile>

// --- Version ------------------------------------------------------------
// test_installed_fonts.cpp 0.2.115

// --- Version history ----------------------------------------------------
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

private:
    QByteArray font() const;
    ColorsPage *settingsPage() const { return m_preferences->window()->findChild<ColorsPage *>(); }
};

QByteArray TestInstalledFonts::font() const
{
    QByteArray name(100, '\0');
    area()->send(SCI_STYLEGETFONT, STYLE_DEFAULT, reinterpret_cast<Scintilla::sptr_t>(name.data()));
    return name.left(name.indexOf('\0'));
}

void TestInstalledFonts::aFontWorksAtTheNextOpening()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("XDG_CONFIG_HOME", m_folder->path().toUtf8());
    QVERIFY(QDir().mkpath(folder() + "themes"));
    m_settings = std::make_unique<QSettings>(folder() + "settings.conf", QSettings::IniFormat);
    m_settings->setValue("editor/font-family", "Cascadia Test");
    m_settings->setValue("editor/themes-choose-font", false);
    open();
    m_preferences->open();
    QCOMPARE(font(), QByteArray("Noto Sans Mono"));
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
    QCOMPARE(font(), QByteArray("Noto Sans Mono"));
    m_preferences->open();
    QCOMPARE(settingsPage()->familyList()->currentText(), QString("Cascadia Test (not on this computer)"));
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
