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
#include "main_window.h"
#include "documents/document_tab_bar.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_style.h"

#include <QtTest>
#include <QtWidgets>
#include <QtPlugin>

#include <memory>

#include <private/qguiapplication_p.h>
#include <qpa/qplatformtheme.h>
#include <qpa/qplatformthemeplugin.h>
#include <qpa/qwindowsysteminterface.h>

// --- Version ------------------------------------------------------------
// test_desktop_fonts.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: The tabs have a size of their own
// v1.0.133: Uses the Chrono C++ library
// v0.0.35: Initial release

// Stands in for a desktop that has a font of its own for every kind of widget.
class DesktopTheme : public QPlatformTheme
{
public:
    static inline double points = 9.0;
    const QFont *font(Font type) const override
    {
        // Never a default QFont here: it asks for the application's font, which is being made.
        static QHash<int, QFont *> fonts;
        QFont *&font = fonts[type];
        if (font == nullptr)
            font = new QFont(QStringLiteral("Noto Sans Mono"), 9);
        font->setPointSizeF(points);
        return font;
    }
};

class DesktopThemePlugin : public QPlatformThemePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QPlatformThemeFactoryInterface_iid FILE "test_desktop_fonts.json")

public:
    QPlatformTheme *create(const QString &, const QStringList &) override { return new DesktopTheme; }
};
Q_IMPORT_PLUGIN(DesktopThemePlugin)

class TestDesktopFonts : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void everyPartHasTheProgramsFont();
    void aChangeOfScaleKeepsIt();
    void aChangeOfTheDesktopKeepsIt();
    void aStyleOfTheDesktopIsNotTaken();

private:
    void checkFonts(const char *when) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<chrono_text::Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<QDialog> m_parts;  // the kinds of widgets the main window has none of
};

void TestDesktopFonts::initTestCase()
{
    // The desktop's fonts do reach the program, or this test would prove nothing.
    QCOMPARE(QApplication::font("QMenuBar").family(), QString("Noto Sans Mono"));
    QCOMPARE(QApplication::font("QMenuBar").pointSizeF(), 9.0);
    setUpApplication();
}

void TestDesktopFonts::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    // As at a real start: the program's style is not there yet.
    QApplication::setStyle(QStringLiteral("Fusion"));
    m_appearance = std::make_unique<chrono_text::Appearance>(*m_settings, chrono_text::Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->show();
    m_parts = std::make_unique<QDialog>();
    auto *column = new QVBoxLayout(m_parts.get());
    auto *tree = new QTreeWidget;
    tree->setHeaderLabels({"a", "b"});
    auto *list = new QComboBox;
    list->addItems({"a", "b"});
    auto *bar = new QToolBar;
    bar->addAction("a");
    for (QWidget *part : std::initializer_list<QWidget *>{new QPushButton("a"), new QCheckBox("a"), new QRadioButton("a"), new QLineEdit("a"),
                                                          new QSpinBox, new QListWidget, new QGroupBox("a"), new QTabWidget, tree, list, bar})
        column->addWidget(part);
    m_parts->show();
    list->showPopup();
    QToolTip::showText(QPoint(10, 10), "tip", m_window.get());
}

void TestDesktopFonts::cleanup()
{
    QToolTip::hideText();
    m_parts.reset();
    m_window.reset();
    m_appearance->setScale(100);
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

// Every widget of the program, and the font each kind of widget gets when it is made.
void TestDesktopFonts::checkFonts(const char *when) const
{
    QCoreApplication::processEvents();
    const int pixels = qRound(QFontInfo(chrono_text::programFontAtFullSize()).pixelSize() * m_appearance->scale() / 100.0);
    QVERIFY(QApplication::font().family().startsWith("Noto Sans") && !QApplication::font().family().contains("Mono"));
    QVERIFY2(qAbs(QFontInfo(QApplication::font()).pixelSize() - pixels) <= 1, when);
    for (const char *kind : {"QMenuBar", "QMenu", "QMenuItem", "QTipLabel", "QStatusBar", "QToolBar", "QToolButton", "QTabBar", "QListView",
                             "QPushButton", "QMessageBox", "QHeaderView", "QComboBox", "QLabel", "QDockWidgetTitle", "QMdiSubWindowTitleBar"})
        QVERIFY2(QApplication::font(kind) == QApplication::font(), qPrintable(QString("%1: %2").arg(when, kind)));
    int seen = 0;
    for (const QWidget *widget : QApplication::allWidgets()) {
        const QString name = QString("%1: %2 %3").arg(when, widget->metaObject()->className(), widget->font().toString());
        // The tabs have the program's font in a size of their own, and the exact font of a size can have a name of its own.
        bool isOfTabs = false;
        for (const QWidget *outer = widget; outer != nullptr && !isOfTabs; outer = outer->parentWidget())
            isOfTabs = qobject_cast<const chrono_text::DocumentTabBar *>(outer) != nullptr;
        if (isOfTabs) {
            QVERIFY2(widget->font().family().startsWith("Noto Sans") && !widget->font().family().contains("Mono"), qPrintable(name));
            QVERIFY2(QFontInfo(widget->font()).pixelSize() <= QFontInfo(QApplication::font()).pixelSize(), qPrintable(name));
            ++seen;
            continue;
        }
        QVERIFY2(widget->font().family() == QApplication::font().family(), qPrintable(name));
        QVERIFY2(QFontInfo(widget->font()).pixelSize() == QFontInfo(QApplication::font()).pixelSize(), qPrintable(name));
        ++seen;
    }
    QVERIFY(seen > 20);
}

void TestDesktopFonts::everyPartHasTheProgramsFont()
{
    QCOMPARE(chrono_text::programFontAtFullSize().pointSizeF(), 10.0);
    checkFonts("at the start");
}

void TestDesktopFonts::aChangeOfScaleKeepsIt()
{
    for (const int percent : {150, 50, 100}) {
        m_appearance->setScale(percent);
        checkFonts(qPrintable(QString("at %1%").arg(percent)));
    }
    m_appearance->setTheme(chrono_text::Theme::Dark);
    checkFonts("in dark");
}

void TestDesktopFonts::aChangeOfTheDesktopKeepsIt()
{
    for (const int percent : {100, 150}) {
        m_appearance->setScale(percent);
        DesktopTheme::points += 3;
        // What a desktop does when its fonts change: it tells Qt, and gives the program its own font.
        QWindowSystemInterface::handleThemeChange<QWindowSystemInterface::SynchronousDelivery>();
        QApplication::setFont(*QGuiApplicationPrivate::platformTheme()->font(QPlatformTheme::SystemFont));
        checkFonts(qPrintable(QString("desktop font changed at %1%").arg(percent)));
    }
    DesktopTheme::points = 9;
}

void TestDesktopFonts::aStyleOfTheDesktopIsNotTaken()
{
    m_appearance->setScale(150);
    QCoreApplication::processEvents();
    const int height = m_window->menuBar()->sizeHint().height();
    const QColor menus = QApplication::palette("QMenu").color(QPalette::Base);
    QApplication::setStyle(QStringLiteral("Windows"));
    checkFonts("desktop style changed");
    QVERIFY(qobject_cast<chrono_text::ScaledStyle *>(QApplication::style()) != nullptr);
    QCOMPARE(m_window->menuBar()->sizeHint().height(), height);
    QCOMPARE(QApplication::palette("QMenu").color(QPalette::Base), menus);
}

QTEST_MAIN(TestDesktopFonts)
#include "test_desktop_fonts.moc"
