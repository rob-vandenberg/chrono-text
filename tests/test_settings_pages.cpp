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
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/settings_folder.h"
#include "settings/theme.h"
#include "settings_pages/startup_page.h"
#include "shared/sections_window/c_search_field.h"
#include "shared/sections_window/c_settings_window.h"
#include "shared/sections_window/pages/c_shortcuts_window.h"

#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_settings_pages.cpp 0.2.96

// --- Version history ----------------------------------------------------
// v0.2.96: The window Keyboard Shortcuts too
// v0.2.94: Initial release

using namespace chrono_text;

class TestSettingsPages : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void everyPageFitsInTheWindow_data();
    void everyPageFitsInTheWindow();

private:
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    void start();
    void end();
    template<typename Page> Page *page() const { return m_preferences->window()->findChild<Page *>(); }

    std::vector<Question> m_questions;
    Answer m_answer = Answer::Cancel;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

// The whole home folder is made up: the real settings and file types are never read or written.
void TestSettingsPages::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("HOME", at("home").toLocal8Bit());
    qputenv("XDG_CONFIG_HOME", at("home/.config").toLocal8Bit());
    qputenv("XDG_DATA_HOME", at("home/.local/share").toLocal8Bit());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation).startsWith(m_folder->path()));
    QVERIFY(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation).startsWith(m_folder->path()));
    m_answer = Answer::Cancel;
}

void TestSettingsPages::cleanup()
{
    end();
    m_folder.reset();
    setProgramScale(100);
}

void TestSettingsPages::end()
{
    if (m_window)
        m_window->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestSettingsPages::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestSettingsPages::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

void TestSettingsPages::start()
{
    end();
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at("home/.local/share/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->show();
    m_preferences->open();
}

void TestSettingsPages::everyPageFitsInTheWindow_data()
{
    QTest::addColumn<int>("scale");
    QTest::addColumn<bool>("isOfShortcuts");
    QTest::newRow("100%") << 100 << false;
    QTest::newRow("150%") << 150 << false;
    QTest::newRow("Keyboard Shortcuts, 100%") << 100 << true;
    QTest::newRow("Keyboard Shortcuts, 150%") << 150 << true;
}

void TestSettingsPages::everyPageFitsInTheWindow()
{
    QFETCH(int, scale);
    QFETCH(bool, isOfShortcuts);
    setProgramScale(scale);
    write("home/.config/chrono-text/chrono-text.conf", "[appearance]\nscale=" + QByteArray::number(scale) + "\n");
    start();
    QCOMPARE(programScale(), scale);
    if (isOfShortcuts)
        m_preferences->openShortcuts();
    CSettingsWindow *window = isOfShortcuts ? m_preferences->shortcutsWindow() : m_preferences->window();
    QTRY_VERIFY(window->isVisible());
    constexpr int firstWidth = 840;  // at 100%
    constexpr int frame = 10;
    QVERIFY(qAbs(window->width() - firstWidth * scale / 100) <= frame);
    // The list has the room for its names, and the page starts beside it.
    const auto right = [window](const QWidget *of) { return of->mapTo(window, QPoint(of->width(), 0)).x(); };
    QTRY_VERIFY(window->page(0)->mapTo(window, QPoint()).x() > right(window->sectionList()));
    QVERIFY(window->sectionList()->width() >= window->sectionList()->minimumWidth());
    QCOMPARE(right(window->searchField()), right(window->sectionList()));
    QStringList tooWide;
    for (int section = 0; section < window->sectionCount(); ++section) {
        window->setCurrentSection(section);
        if (window->currentSection() != section)
            continue;  // the header of a group
        QCoreApplication::sendPostedEvents();
        QApplication::processEvents();
        for (const QWidget *each = window->section(section); each != nullptr; each = each->parentWidget()) {
            if (const auto *scroll = qobject_cast<const QScrollArea *>(each)) {
                if (scroll->horizontalScrollBar()->maximum() > 0)
                    tooWide << QStringLiteral("%1: %2 pixels").arg(window->section(section)->title()).arg(scroll->horizontalScrollBar()->maximum());
                break;
            }
        }
    }
    QVERIFY2(tooWide.isEmpty(), qPrintable(QStringLiteral("window %1; ").arg(window->width()) + tooWide.join(", ")));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestSettingsPages test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_settings_pages.moc"
