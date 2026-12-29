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

#include "main_window.h"
#include "settings/appearance.h"
#include "view/window_modes.h"
#include "chrono/look/window_place.h"
#include "chrono_library.h"

#include <QAction>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>

#include <memory>

// --- Version ------------------------------------------------------------
// test_place_after_modes.cpp 2.0.201

// --- Version history ----------------------------------------------------
// v2.0.201: Initial release

using namespace chrono_text;

// Under a real window manager on a closed X11 screen (under_kwin.sh).
class TestPlaceAfterModes : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void theWindowComesBackInItsPlace_data();
    void theWindowComesBackInItsPlace();
    void twiceInARow_data();
    void twiceInARow();

private:
    QPoint frame() const { return m_window->windowHandle()->framePosition(); }
    void tellTitleBar(int height) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestPlaceAfterModes::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    new WindowPlace(m_window.get(), *m_settings, "main-window/place", QSize(700, 500));
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    QTRY_VERIFY(m_window->windowHandle()->frameMargins().top() > 0);
}

void TestPlaceAfterModes::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

// What the window manager says about the title bar.
void TestPlaceAfterModes::tellTitleBar(int height) const
{
    QCOMPARE(QProcess::execute("xprop", {"-id", QString::number(m_window->winId()), "-f", "_NET_FRAME_EXTENTS", "32c", "-set", "_NET_FRAME_EXTENTS", QStringLiteral("0,0,%1,0").arg(height)}), 0);
    QTRY_COMPARE(m_window->windowHandle()->frameMargins().top(), height);
}

void TestPlaceAfterModes::theWindowComesBackInItsPlace_data()
{
    QTest::addColumn<Command>("command");
    QTest::addColumn<bool>("isLate");
    for (const bool isLate : {false, true}) {
        const char *when = isLate ? "title bar told late" : "title bar told in time";
        QTest::addRow("full screen, %s", when) << Command::FullScreen << isLate;
        QTest::addRow("post-it, %s", when) << Command::PostIt << isLate;
        QTest::addRow("distraction free, %s", when) << Command::DistractionFree << isLate;
    }
}

void TestPlaceAfterModes::theWindowComesBackInItsPlace()
{
    QFETCH(Command, command);
    QFETCH(bool, isLate);
    const int height = m_window->windowHandle()->frameMargins().top();
    if (isLate)
        tellTitleBar(0);
    const QPoint start = m_window->geometry().topLeft();
    m_window->move(m_window->pos() + QPoint(40, 60));
    QTRY_COMPARE(m_window->windowHandle()->geometry().topLeft(), start + QPoint(40, 60));
    QTest::qWait(200);  // the desktop's own answer to the move
    if (isLate)
        tellTitleBar(height);
    const QRect inside = m_window->windowHandle()->geometry();
    const QPoint place = frame();
    QCOMPARE(place, inside.topLeft() - QPoint(0, height));
    m_window->actionFor(command)->trigger();
    QTRY_COMPARE(m_window->windowHandle()->frameMargins().top(), 0);
    m_window->actionFor(command)->trigger();
    QTRY_COMPARE(m_window->windowHandle()->frameMargins().top(), height);
    QTRY_COMPARE(m_window->windowHandle()->geometry(), inside);
    QTest::qWait(200);
    QCOMPARE(m_window->windowHandle()->geometry(), inside);
    QCOMPARE(frame(), place);
}

// Before the desktop has given the title bar back: the place that counts is the one the window is on its way to.
void TestPlaceAfterModes::twiceInARow_data()
{
    QTest::addColumn<QList<Command>>("commands");
    QTest::addRow("post-it") << QList<Command>{Command::PostIt, Command::PostIt, Command::PostIt, Command::PostIt};
    QTest::addRow("full screen, post-it") << QList<Command>{Command::FullScreen, Command::FullScreen, Command::PostIt, Command::PostIt};
}

void TestPlaceAfterModes::twiceInARow()
{
    QFETCH(QList<Command>, commands);
    const int height = m_window->windowHandle()->frameMargins().top();
    const QRect inside = m_window->windowHandle()->geometry();
    for (const Command command : commands) {
        m_window->actionFor(command)->trigger();
        QCoreApplication::processEvents();
    }
    QTRY_COMPARE(m_window->windowHandle()->frameMargins().top(), height);
    QTRY_COMPARE(m_window->windowHandle()->geometry(), inside);
    QTest::qWait(200);
    QCOMPARE(m_window->windowHandle()->geometry(), inside);
    // Moved by hand after it: the new place counts.
    const QPoint there = inside.topLeft() + QPoint(30, 50);
    m_window->windowHandle()->setPosition(there);
    QTRY_COMPARE(m_window->windowHandle()->geometry().topLeft(), there);
    QTest::qWait(200);
    m_window->actionFor(Command::PostIt)->trigger();
    QTRY_COMPARE(m_window->windowHandle()->frameMargins().top(), 0);
    m_window->actionFor(Command::PostIt)->trigger();
    QTRY_COMPARE(m_window->windowHandle()->frameMargins().top(), height);
    QTRY_COMPARE(m_window->windowHandle()->geometry().topLeft(), there);
}

QTEST_MAIN(TestPlaceAfterModes)
#include "test_place_after_modes.moc"
