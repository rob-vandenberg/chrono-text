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
#include "application_setup.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings/settings_folder.h"
#include "chrono/look/theme.h"
#include "settings_pages/startup_page.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"
#include "theme_editor/theme_editor_window.h"

#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_settings_pages.cpp 2.0.192

// --- Version history ----------------------------------------------------
// v2.0.192: Preferences and Keyboard Shortcuts stay 760 wide with a wider font or longer words
// v1.2.173: No page scrolls sideways at any size
// v1.2.172: Also runs on Windows
// v1.2.162: Comment: the window is called Preferences
// v1.2.159: The Theme Editor is ThemeEditorWindow
// v1.0.133: Uses the Chrono C++ library
// v0.3.132: Keyboard Shortcuts starts at 760, the Theme Editor at 840
// v0.3.131: The Settings window starts at 760; with a wider font and longer words a page may scroll sideways there
// v0.3.129: Indentation gets no vertical scroll bar of its own at the first size, and its list fills its group
// v0.2.98: With a wider font and longer words too, and in the Theme Editor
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
    void noPageScrollsSideways_data();
    void noPageScrollsSideways();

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
    useHomeIn(m_folder->path());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation), m_folder->path()));
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation), m_folder->path()));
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
    m_window = std::make_unique<MainWindow>(m_settings.get(), at(HOME_DATA "/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->show();
    m_preferences->open();
}

enum class Which { Preferences, KeyboardShortcuts, ThemeEditor };

// A language with words that are so much longer than the English ones.
class LongWords : public QTranslator
{
public:
    explicit LongWords(int percentMore) : m_percentMore(percentMore) {}

    bool isEmpty() const override { return false; }

    QString translate(const char *, const char *text, const char *, int) const override
    {
        const QString english = QString::fromUtf8(text);
        constexpr int all = 100;
        const auto more = (english.size() * m_percentMore + all - 1) / all;
        return english + QStringLiteral(" nemo enim ipsam voluptatem quia voluptas sit aspernatur aut odit aut fugit sed quia consequuntur magni dolores").left(more);
    }

private:
    int m_percentMore;
};

void TestSettingsPages::everyPageFitsInTheWindow_data()
{
    QTest::addColumn<int>("scale");
    QTest::addColumn<Which>("which");
    QTest::addColumn<int>("widerFont");  // percent
    QTest::addColumn<int>("longerWords");
    constexpr int wider = 115;
    constexpr int longer = 40;
    for (const auto &[name, which] : {std::pair("Preferences", Which::Preferences), std::pair("Keyboard Shortcuts", Which::KeyboardShortcuts), std::pair("Theme Editor", Which::ThemeEditor)}) {
        QTest::addRow("%s, 100%%", name) << 100 << which << 100 << 0;
        QTest::addRow("%s, 150%%", name) << 150 << which << 100 << 0;
        QTest::addRow("%s, a wider font", name) << 100 << which << wider << 0;
        QTest::addRow("%s, longer words", name) << 100 << which << 100 << longer;
        QTest::addRow("%s, a wider font and longer words", name) << 100 << which << wider << longer;
    }
}

void TestSettingsPages::everyPageFitsInTheWindow()
{
    QFETCH(int, scale);
    QFETCH(Which, which);
    QFETCH(int, widerFont);
    QFETCH(int, longerWords);
    LongWords words(longerWords);
    if (longerWords > 0)
        QCoreApplication::installTranslator(&words);
    setProgramScale(scale);
    write(HOME_CONFIG "/chrono-text/chrono-text.conf", "[appearance]\nscale=" + QByteArray::number(scale) + "\n");
    start();
    QCOMPARE(programScale(), scale);
    CSectionsWindow *window = m_preferences->window();
    if (which == Which::KeyboardShortcuts) {
        m_preferences->openShortcuts();
        window = m_preferences->shortcutsWindow();
    } else if (which == Which::ThemeEditor) {
        m_preferences->openThemeEditor();
        window = m_preferences->themeEditor();
    }
    QTRY_VERIFY(window->isVisible());
    const int firstWidth = which == Which::ThemeEditor ? 854 : 760;  // at 100%
    constexpr int frame = 10;
    if (longerWords == 0 || which != Which::ThemeEditor)
        QVERIFY2(qAbs(window->width() - firstWidth * scale / 100) <= frame, qPrintable(QString::number(window->width())));
    if (widerFont != 100) {
        QFont font = window->font();
        font.setLetterSpacing(QFont::PercentageSpacing, widerFont);
        window->setFont(font);
    }
    // The list has the room for its names, and the page starts beside it.
    const auto right = [window](const QWidget *of) { return of->mapTo(window, QPoint(of->width(), 0)).x(); };
    QTRY_VERIFY(window->page(0)->mapTo(window, QPoint()).x() > right(window->sectionList()));
    QVERIFY(window->sectionList()->width() >= window->sectionList()->minimumWidth());
    QCOMPARE(right(window->searchField()), right(window->sectionList()));
    QStringList tooWide;
    // Indentation, with its long list of languages: the list scrolls, the page doesn't.
    bool hasSeenIndentation = false;
    for (int section = 0; section < window->sectionCount(); ++section) {
        window->setCurrentSection(section);
        if (window->currentSection() != section)
            continue;  // the header of a group
        if (widerFont != 100)
            QCOMPARE(window->page(section)->font().letterSpacing(), double(widerFont));
        QCoreApplication::sendPostedEvents();
        QApplication::processEvents();
        for (const QWidget *each = window->page(section); each != nullptr; each = each->parentWidget()) {
            if (const auto *scroll = qobject_cast<const QScrollArea *>(each)) {
                if (scroll->horizontalScrollBar()->maximum() > 0)
                    tooWide << QStringLiteral("%1: %2 pixels").arg(window->sectionList()->currentItem()->text()).arg(scroll->horizontalScrollBar()->maximum());
                if (which == Which::Preferences && widerFont == 100 && longerWords == 0
                    && window->sectionList()->currentItem()->text() == QStringLiteral("Indentation")) {
                    QCOMPARE(scroll->verticalScrollBar()->maximum(), 0);
                    // The list reaches down to the bottom of its group.
                    const auto *list = window->page(section)->findChild<QListWidget *>();
                    const QWidget *group = list->parentWidget();
                    const int below = group->height() - (list->geometry().y() + list->height());
                    QVERIFY2(below <= group->layout()->contentsMargins().bottom(), qPrintable(QString::number(below)));
                    // And never shorter than the values beside it.
                    for (const QCheckBox *tick : group->findChildren<QCheckBox *>())
                        QVERIFY(tick->mapTo(group, QPoint(0, tick->height())).y() <= list->geometry().y() + list->height());
                    hasSeenIndentation = true;
                }
                break;
            }
        }
    }
    // Preferences and Keyboard Shortcuts stay 760 wide: with a wider font or longer words a page may scroll sideways there.
    const bool mayScrollSideways = which != Which::ThemeEditor && (widerFont != 100 || longerWords > 0);
    QVERIFY2(mayScrollSideways || tooWide.isEmpty(), qPrintable(QStringLiteral("window %1; ").arg(window->width()) + tooWide.join(", ")));
    if (which == Which::Preferences && widerFont == 100 && longerWords == 0)
        QVERIFY(hasSeenIndentation);
}

void TestSettingsPages::noPageScrollsSideways_data()
{
    QTest::addColumn<int>("scale");
    QTest::addColumn<Which>("which");
    for (const auto &[name, which] : {std::pair("Preferences", Which::Preferences), std::pair("Keyboard Shortcuts", Which::KeyboardShortcuts), std::pair("Theme Editor", Which::ThemeEditor)}) {
        for (const int scale : {100, 125, 150})
            QTest::addRow("%s, %d%%", name, scale) << scale << which;
    }
}

// At the first size of the window and at its smallest one: the list of sections leaves the page the width it needs.
void TestSettingsPages::noPageScrollsSideways()
{
    QFETCH(int, scale);
    QFETCH(Which, which);
    write(HOME_CONFIG "/chrono-text/chrono-text.conf", "[appearance]\nscale=" + QByteArray::number(scale) + "\n");
    setProgramScale(scale);
    start();
    CSectionsWindow *window = m_preferences->window();
    if (which == Which::KeyboardShortcuts) {
        m_preferences->openShortcuts();
        window = m_preferences->shortcutsWindow();
    } else if (which == Which::ThemeEditor) {
        m_preferences->openThemeEditor();
        window = m_preferences->themeEditor();
    }
    QTRY_VERIFY(window->isVisible());
    QStringList tooWide;
    for (const bool isSmallest : {false, true}) {
        if (isSmallest)
            window->resize(window->minimumSize());
        QCoreApplication::processEvents();
        for (int section = 0; section < window->sectionCount(); ++section) {
            window->setCurrentSection(section);
            if (window->currentSection() != section)
                continue;  // the header of a group
            QCoreApplication::sendPostedEvents();
            QCoreApplication::processEvents();
            for (const QWidget *each = window->page(section); each != nullptr; each = each->parentWidget()) {
                const auto *scroll = qobject_cast<const QScrollArea *>(each);
                if (scroll == nullptr)
                    continue;
                if (const int more = scroll->horizontalScrollBar()->maximum(); more > 0)
                    tooWide << QStringLiteral("%1 at %2 x %3: %4 pixels").arg(window->sectionList()->currentItem()->text()).arg(window->width()).arg(window->height()).arg(more);
                break;
            }
        }
    }
    QVERIFY2(tooWide.isEmpty(), qPrintable(tooWide.join(", ")));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestSettingsPages test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_settings_pages.moc"
