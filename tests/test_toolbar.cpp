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

#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "function_list/function_list_panel.h"
#include "main_window.h"
#include "preferences.h"
#include "chrono/sections_window/c_settings_window.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "chrono/look/window_colours.h"
#include "settings_pages/color_button.h"
#include "settings_pages/color_choice.h"
#include "settings_pages/toolbar_and_menus_page.h"
#include "toolbar/toolbar.h"
#include "toolbar/toolbar_button.h"
#include "toolbar/toolbar_drawing.h"
#include "view/window_modes.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QMenu>
#include <QContextMenuEvent>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <set>

// --- Version ------------------------------------------------------------
// test_toolbar.cpp 1.2.161

// --- Version history ----------------------------------------------------
// v1.2.161: No color of the interface in the code: from src/ui-themes and the base colours
// v1.1.153: The background and the lines in the colours of the theme
// v1.0.144: The grey button of the own color shows the chosen color, not faded
// v1.0.133: Uses the Chrono C++ library
// v0.2.106: The buttons of the macros
// v0.2.91: Print works
// v0.2.87: Initial release

using namespace chrono_text;

// The toolbar under the menu bar, and its settings in Window › Toolbar and menus.
class TestToolbar : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void itsButtons();
    void aButtonIsItsMenuItem();
    void itNeverTakesTheKeyboard();
    void whatDoesNotFitIsInAMenu();
    void itsOwnMenu();
    void everyDrawingIsThere();
    void itsLook();
    void itsColors_data();
    void itsColors();
    void itsSettings();
    void itIsGoneInTheModes();

private:
    Toolbar *bar() const { return m_window->toolbar(); }
    ToolbarButton *button(const QString &drawing) const;
    ScintillaEditBase *area() const { return m_window->textArea(); }
    QImage picture(const QString &drawing) const { return button(drawing)->icon().pixmap(16, 16, button(drawing)->isEnabled() ? QIcon::Normal : QIcon::Disabled).toImage(); }
    void start();

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

namespace {

// The strongest colors of a picture.
std::set<QRgb> colorsOf(const QImage &picture)
{
    std::set<QRgb> found;
    for (int y = 0; y < picture.height(); ++y) {
        for (int x = 0; x < picture.width(); ++x) {
            if (picture.pixelColor(x, y).alpha() == 255)
                found.insert(picture.pixel(x, y) & 0xffffff);
        }
    }
    return found;
}

QRgb plain(const QColor &color)
{
    return color.rgb() & 0xffffff;
}

} // namespace

void TestToolbar::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestToolbar::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestToolbar::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

ToolbarButton *TestToolbar::button(const QString &drawing) const
{
    auto *found = bar()->findChild<ToolbarButton *>(drawing);
    if (found == nullptr)
        qFatal("%s", qPrintable(drawing));
    return found;
}

void TestToolbar::itsButtons()
{
    QVERIFY(bar()->isVisible());
    QString all;
    for (const ToolbarButton *each : bar()->buttons())
        all += (each->startsGroup() ? "| " : "") + each->drawing() + ' ';
    QCOMPARE(all, QString("new open save save-all close close-all print | cut copy paste | undo redo | find replace | zoom-in zoom-out | "
                          "synchronize-vertical synchronize-horizontal | word-wrap show-all-characters indent-guide | define-language document-map "
                          "document-list function-list folder-as-workspace | monitoring | start-recording stop-recording playback playback-multiple save-macro "));
    QCOMPARE(button("save")->toolTip(), QString("Save (Ctrl+S)"));
    QCOMPARE(button("replace")->toolTip(), QString("Replace (Ctrl+H)"));
    QVERIFY2(button("zoom-in")->toolTip().startsWith("Zoom In (Ctrl+") && button("zoom-in")->toolTip().count('(') == 1, qPrintable(button("zoom-in")->toolTip()));
    QCOMPARE(button("zoom-out")->name(), QString("Zoom Out"));
    QCOMPARE(button("monitoring")->toolTip(), QString("Monitoring"));
    QCOMPARE(button("folder-as-workspace")->toolTip(), QString("Folder as Workspace"));
    QVERIFY(button("start-recording")->isEnabled());
    for (const char *later : {"define-language", "stop-recording", "playback", "playback-multiple", "save-macro"})
        QVERIFY(!button(later)->isEnabled());
    QCOMPARE(button("playback-multiple")->toolTip(), QString("Run a Macro Multiple Times"));
    // The menus have no icons because of it.
    QVERIFY(m_window->actionFor(Command::Save)->icon().isNull());
}

void TestToolbar::aButtonIsItsMenuItem()
{
    QVERIFY(!button("undo")->isEnabled() || m_window->actionFor(Command::Undo)->isEnabled());
    QTest::mouseClick(button("word-wrap"), Qt::LeftButton);
    QVERIFY(m_window->actionFor(Command::WordWrap)->isChecked() && button("word-wrap")->isChecked());
    m_window->actionFor(Command::WordWrap)->trigger();
    QVERIFY(!button("word-wrap")->isChecked());
    QAction *cut = m_window->actionFor(Command::Cut);
    cut->setShortcut(QKeySequence("Ctrl+Alt+F9"));
    QCOMPARE(button("cut")->toolTip(), QString("Cut (Ctrl+Alt+F9)"));
    cut->setEnabled(false);
    QVERIFY(!button("cut")->isEnabled());
    QTest::mouseClick(button("new"), Qt::LeftButton);
    QCOMPARE(m_window->documentTabs()->count(), 2);
}

void TestToolbar::itNeverTakesTheKeyboard()
{
    area()->setFocus();
    QTest::mouseClick(button("show-all-characters"), Qt::LeftButton);
    QVERIFY(area()->hasFocus());
    // Also when the button opens a panel, that would take it.
    QTest::mouseClick(button("function-list"), Qt::LeftButton);
    QVERIFY(m_window->functionListPanel()->isVisible() && button("function-list")->isChecked());
    QVERIFY(area()->hasFocus());
    QTest::keyClicks(area(), "text");
    QCOMPARE(m_window->documentTabs()->current()->bytes(), QByteArray("text"));
    QTest::mouseClick(button("function-list"), Qt::LeftButton);
    QVERIFY(!m_window->functionListPanel()->isVisible() && area()->hasFocus());
}

void TestToolbar::whatDoesNotFitIsInAMenu()
{
    QVERIFY(!bar()->moreButton()->isVisible());
    m_window->resize(320, 300);
    QCoreApplication::processEvents();
    QCOMPARE(m_window->width(), 320);
    QVERIFY(bar()->moreButton()->isVisible());
    QVERIFY(bar()->moreButton()->mapTo(m_window.get(), QPoint(bar()->moreButton()->width(), 0)).x() <= 320);
    QStringList hidden;
    for (const ToolbarButton *each : bar()->buttons()) {
        if (!each->isVisible())
            hidden += each->name();
        else
            QVERIFY(hidden.isEmpty());  // only from the end
    }
    QVERIFY(hidden.contains("Word wrap"));
    QTest::mouseClick(bar()->moreButton(), Qt::LeftButton);
    auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    QVERIFY(menu != nullptr);
    QStringList items;
    QAction *wrap = nullptr;
    for (QAction *item : menu->actions()) {
        if (item->isSeparator())
            continue;
        items += item->text();
        QVERIFY(!item->icon().isNull());
        if (item->text() == "Word wrap")
            wrap = item;
    }
    QCOMPARE(items, hidden);
    QVERIFY(menu->geometry().right() <= m_window->mapToGlobal(QPoint(320, 0)).x());
    wrap->trigger();
    menu->close();
    QVERIFY(m_window->actionFor(Command::WordWrap)->isChecked());
    m_window->resize(1200, 300);
    QCoreApplication::processEvents();
    QVERIFY(!bar()->moreButton()->isVisible() && bar()->buttons().back()->isVisible());
}

void TestToolbar::itsOwnMenu()
{
    QSignalSpy asked(m_window.get(), &MainWindow::toolbarSettingsAsked);
    QContextMenuEvent click(QContextMenuEvent::Mouse, QPoint(5, 5), button("save")->mapToGlobal(QPoint(5, 5)));
    QCoreApplication::sendEvent(button("save"), &click);
    QVERIFY(bar()->menu()->isVisible());
    QCOMPARE(bar()->menu()->actions().size(), 2);
    QCOMPARE(bar()->menu()->actions()[1]->text(), QString("Toolbar Settings..."));
    bar()->menu()->actions()[1]->trigger();
    QCOMPARE(asked.count(), 1);
    QVERIFY(bar()->menu()->actions()[0]->isChecked());
    bar()->menu()->actions()[0]->trigger();
    bar()->menu()->close();
    QVERIFY(!bar()->isVisible());
    start();
    QVERIFY(!bar()->isVisible());
}

void TestToolbar::everyDrawingIsThere()
{
    for (const IconStyle style : {IconStyle::Fluent, IconStyle::Filled, IconStyle::Standard}) {
        for (const ToolbarButton *each : bar()->buttons()) {
            const QIcon icon = toolbarDrawing(each->drawing(), style, {.body = Qt::black, .part = Qt::red});
            const QImage normal = icon.pixmap(16, 16).toImage();
            QVERIFY2(!colorsOf(icon.pixmap(48, 48).toImage()).empty(), qPrintable(each->drawing()));
            QVERIFY(icon.pixmap(16, 16, QIcon::Disabled).toImage() != normal);
        }
    }
}

void TestToolbar::itsColors_data()
{
    QTest::addColumn<bool>("isDark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

void TestToolbar::itsColors()
{
    QFETCH(bool, isDark);
    m_appearance->setTheme(isDark ? Theme::Dark : Theme::Light);
    QCoreApplication::processEvents();
    const ColourTable colours = isDark ? ColourTable::dark() : ColourTable::light();
    const QImage picture = bar()->grab().toImage();
    const ToolbarButton *cut = button("cut");  // the first of its group
    QVERIFY(cut->startsGroup());
    const QPoint start = cut->mapTo(bar(), QPoint(0, cut->height() / 2));
    QCOMPARE(picture.pixelColor(start - QPoint(1, 0)), colours.colour(ColourRole::ToolbarBackground));
    int lines = 0;
    for (int x = start.x() - 14; x < start.x(); ++x)
        lines += picture.pixelColor(x, start.y()) == colours.colour(ColourRole::WindowSeparator) ? 1 : 0;
    QCOMPARE(lines, 1);
}

void TestToolbar::itsLook()
{
    ToolbarLook look = bar()->look();
    QVERIFY(look.style == IconStyle::Standard && !look.isLarge);
    look.style = IconStyle::Filled;
    look.color = IconColor::Red;
    bar()->setLook(look);
    QCOMPARE(colorsOf(picture("open")), std::set<QRgb>{plain(iconColor(IconColor::Red))});
    look.isPartial = true;
    bar()->setLook(look);
    const std::set<QRgb> partial = colorsOf(picture("open"));
    QVERIFY(partial.contains(plain(iconColor(IconColor::Red))) && partial.contains(plain(QApplication::palette().color(QPalette::WindowText))));
    m_appearance->setTheme(Theme::Dark);
    QTRY_VERIFY(colorsOf(picture("open")).contains(plain(iconColor(IconColor::Red))));
    look.color = IconColor::Own;
    look.ownColor = QColor(1, 2, 250);
    bar()->setLook(look);
    QVERIFY(colorsOf(picture("open")).contains(plain(look.ownColor)));
    const int before = bar()->height();
    look.isLarge = true;
    bar()->setLook(look);
    QCoreApplication::processEvents();
    QCOMPARE(button("open")->iconSize(), QSize(24, 24));
    QVERIFY(bar()->height() > before);
    m_appearance->setScale(200);
    QCoreApplication::processEvents();
    QCOMPARE(button("open")->iconSize(), QSize(48, 48));
    QCOMPARE(bar()->height(), bar()->buttons().front()->height() + 2);
}

void TestToolbar::itsSettings()
{
    Preferences preferences(*m_window, *m_appearance, *m_settings);
    emit m_window->toolbarSettingsAsked();
    auto *page = preferences.window()->findChild<ToolbarAndMenusPage *>();
    QVERIFY(page->isVisible());
    QVERIFY(page->toolbarBox()->isEnabled() && page->toolbarBox()->isChecked());
    QVERIFY(!page->colorList()->isEnabled());  // Standard has its own colors
    QCOMPARE(page->colorings()->checkedButton()->text(), QString("Complete"));
    page->iconStyles()->button(1)->setChecked(true);
    QVERIFY(page->colorList()->isEnabled() && !page->ownColor()->isEnabled());
    // A named color: the grey button shows it, its code and its circle at full strength; the own color stays.
    const std::optional<QColor> own = page->ownColor()->color();
    page->colorList()->setCurrentIndex(static_cast<int>(IconColor::Olive));
    const QColor olive = bar()->chosenColor();
    QCOMPARE(page->ownColor()->button()->shown(), std::optional<QColor>(olive));
    QCOMPARE(page->ownColor()->button()->text(), olive.name().toUpper());
    QVERIFY(!page->ownColor()->button()->isEnabled());
    QVERIFY(colorsOf(page->ownColor()->button()->grab().toImage()).contains(plain(olive)));
    page->colorList()->setCurrentIndex(static_cast<int>(IconColor::Own));
    QVERIFY(page->ownColor()->isEnabled());
    QCOMPARE(page->ownColor()->color(), own);
    QCOMPARE(page->ownColor()->button()->shown(), own);
    page->iconSizes()->button(1)->setChecked(true);
    page->colorings()->button(1)->setChecked(true);
    const ToolbarLook look = bar()->look();
    QVERIFY(look.isLarge && look.isPartial && look.style == IconStyle::Filled && look.color == IconColor::Own);
    QVERIFY(page->hasChanges());
    // Hidden with its own menu: kept at once, and no change of the page.
    page->revert();
    QCOMPARE(bar()->look(), ToolbarLook());
    bar()->menu()->actions()[0]->trigger();
    QVERIFY(!page->toolbarBox()->isChecked() && !page->hasChanges());
    QVERIFY(!page->iconStyles()->button(0)->isEnabled());
    page->toolbarBox()->setChecked(true);
    QVERIFY(bar()->isVisible());
    page->iconStyles()->button(0)->setChecked(true);
    page->save();
    preferences.window()->close();
    QVERIFY(keptToolbarLook(*m_settings).style == IconStyle::Fluent && keptToolbarLook(*m_settings).isShown);
}

void TestToolbar::itIsGoneInTheModes()
{
    for (const Command mode : {Command::FullScreen, Command::PostIt, Command::DistractionFree}) {
        m_window->actionFor(mode)->trigger();
        QVERIFY(!bar()->isVisible());
        m_window->actionFor(mode)->trigger();
        QTRY_VERIFY(bar()->isVisible());
    }
}

QTEST_MAIN(TestToolbar)
#include "test_toolbar.moc"
