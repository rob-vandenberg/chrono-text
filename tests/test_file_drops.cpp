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
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "sessions/session_commands.h"
#include "workspace/folder_tree.h"
#include "workspace/workspace_panel.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QDir>
#include <QDropEvent>
#include <QFileInfo>
#include <QMimeData>
#include <QMenuBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <functional>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_file_drops.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.92: Initial release

using namespace chrono_text;

// Files and folders dropped on the window.
class TestFileDrops : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void anywhere();
    void neverTheirPath();
    void neverAMove();
    void theAreaUnderTheMouse();
    void folders();
    void filesOfAFolder();
    void manyFiles();
    void aSession();
    void whatCannotBeOpened();
    void textStaysText();

private:
    // Drags over the widget and drops there; gives whether that was accepted.
    bool drop(QWidget *widget, const QMimeData &data, Qt::DropActions possible = Qt::CopyAction | Qt::MoveAction | Qt::LinkAction) const;
    bool dropFiles(QWidget *widget, const QStringList &names) const;
    ScintillaEditBase *area() const { return tabs()->current()->textArea(); }

    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    FileCommands *files() const { return m_window->fileCommands(); }
    QStringList names() const;
    void start();
    void use(const std::function<void(FileSettings &)> &change) const;

    std::vector<Question> m_questions;
    Answer m_answer = Answer::No;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestFileDrops::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestFileDrops::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestFileDrops::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    files()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestFileDrops::use(const std::function<void(FileSettings &)> &change) const
{
    FileSettings settings = files()->settings();
    change(settings);
    files()->setSettings(settings);
}

void TestFileDrops::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestFileDrops::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

QStringList TestFileDrops::names() const
{
    QStringList names;
    for (const Document *document : tabs()->documents())
        names << document->displayName();
    return names;
}

bool TestFileDrops::drop(QWidget *widget, const QMimeData &data, Qt::DropActions possible) const
{
    const QPoint place = widget->rect().center();
    QDragEnterEvent enter(place, possible, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(widget, &enter);
    if (!enter.isAccepted())
        return false;
    QDragMoveEvent move(place, possible, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(widget, &move);
    QDropEvent drop(place, possible, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(widget, &drop);
    if (data.hasUrls() && drop.dropAction() == Qt::MoveAction)
        qFatal("a dropped file was moved");
    QCoreApplication::processEvents();
    return drop.isAccepted();
}

bool TestFileDrops::dropFiles(QWidget *widget, const QStringList &names) const
{
    QMimeData data;
    QList<QUrl> urls;
    for (const QString &name : names)
        urls << QUrl::fromLocalFile(at(name));
    data.setUrls(urls);
    data.setText(at(names.front()));  // as file managers add
    return drop(widget, data);
}

void TestFileDrops::anywhere()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt", "d.txt"})
        write(name, name);
    QVERIFY(dropFiles(area()->viewport(), {"a.txt", "b.txt"}));
    QCOMPARE(names(), QStringList({"a.txt", "b.txt"}));
    QCOMPARE(tabs()->current()->displayName(), QString("b.txt"));  // the last one is in front
    QVERIFY(dropFiles(m_window->menuBar(), {"c.txt"}));
    QVERIFY(dropFiles(m_window.get(), {"d.txt"}));
    QCOMPARE(names(), QStringList({"a.txt", "b.txt", "c.txt", "d.txt"}));
    QVERIFY(dropFiles(area()->viewport(), {"a.txt"}));  // open already
    QCOMPARE(names().size(), 4);
    QCOMPARE(tabs()->current()->displayName(), QString("a.txt"));
    QVERIFY(area()->hasFocus());
}

void TestFileDrops::neverTheirPath()
{
    write("a.txt", "a");
    files()->newFile();
    const Document *typed = tabs()->current();
    area()->send(SCI_REPLACESEL, 0, reinterpret_cast<Scintilla::sptr_t>("typed"));
    QVERIFY(dropFiles(area()->viewport(), {"a.txt"}));
    QCOMPARE(typed->bytes(), QByteArray("typed"));
    QCOMPARE(tabs()->current()->bytes(), QByteArray("a"));
    // Also one that can't be opened.
    QVERIFY(dropFiles(area()->viewport(), {"gone.txt"}));
    QCOMPARE(typed->bytes(), QByteArray("typed"));
    QCOMPARE(tabs()->current()->bytes(), QByteArray("a"));
}

void TestFileDrops::neverAMove()
{
    write("a.txt", "a");
    QMimeData data;
    data.setUrls({QUrl::fromLocalFile(at("a.txt"))});
    QVERIFY(!drop(area()->viewport(), data, Qt::MoveAction));
    QCOMPARE(names(), QStringList({"new 1"}));
}

void TestFileDrops::theAreaUnderTheMouse()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt"})
        write(name, name);
    files()->openPath(at("a.txt"));
    files()->openPath(at("b.txt"));
    tabs()->moveToOther();
    QCOMPARE(tabs()->areaInUse(), 1);
    QVERIFY(dropFiles(tabs()->textAreaIn(0)->viewport(), {"c.txt"}));
    QCOMPARE(tabs()->areaInUse(), 0);
    QCOMPARE(tabs()->documentsIn(0).size(), std::size_t(2));
    QCOMPARE(tabs()->documentsIn(1).size(), std::size_t(1));
}

void TestFileDrops::folders()
{
    write("a.txt", "a");
    write("one/b.txt", "b");
    QVERIFY(dropFiles(area()->viewport(), {"one", "a.txt"}));
    QCOMPARE(names(), QStringList({"a.txt"}));
    QCOMPARE(m_window->workspacePanel()->tree()->roots(), QStringList({at("one")}));
    QVERIFY(m_window->workspacePanel()->isVisible());
    QVERIFY(m_questions.empty());
}

void TestFileDrops::filesOfAFolder()
{
    use([](FileSettings &each) { each.opensDroppedFolders = true; });
    write("a.txt", "a");
    write("one/b.txt", "b");
    write("one/deeper/c.txt", "c");
    QVERIFY(dropFiles(area()->viewport(), {"one", "a.txt"}));
    QCOMPARE(names(), QStringList({"b.txt", "c.txt", "a.txt"}));
    QVERIFY(m_window->workspacePanel()->tree()->roots().isEmpty());
}

void TestFileDrops::manyFiles()
{
    use([](FileSettings &each) { each.opensDroppedFolders = true; });
    for (int number = 0; number < 201; ++number)
        write(QString("many/%1.txt").arg(number), "x");
    write("a.txt", "a");
    QVERIFY(dropFiles(area()->viewport(), {"many", "a.txt"}));
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY(m_questions.front().text.startsWith("202 files"));
    QCOMPARE(names(), QStringList({"a.txt"}));  // the answer is No
}

void TestFileDrops::aSession()
{
    write("a.txt", "a");
    write("b.txt", "b");
    use([](FileSettings &each) { each.sessionExtension = "tabs"; });
    files()->openPath(at("a.txt"));
    files()->openPath(at("b.txt"));
    m_window->sessionCommands()->setDialogs({.chooseToLoad = {}, .chooseToSave = [this](QWidget *, const QString &, const QString &, bool) {
        return SessionSaveChoice{.path = at("my.tabs"), .withFolders = false};
    }});
    m_window->actionFor(Command::SaveSession)->trigger();
    files()->closeAll();
    QCOMPARE(names(), QStringList({"new 1"}));
    QVERIFY(dropFiles(area()->viewport(), {"my.tabs"}));
    QCOMPARE(names(), QStringList({"a.txt", "b.txt"}));
}

void TestFileDrops::whatCannotBeOpened()
{
#ifdef Q_OS_WIN
    QSKIP("the rights of files are other ones on Windows");
#endif
    write("a.txt", "a");
    write("secret.txt", "a");
    QVERIFY(QFile::setPermissions(at("secret.txt"), QFile::Permissions()));
    QVERIFY(dropFiles(area()->viewport(), {"gone.txt", "a.txt", "secret.txt"}));
    QCOMPARE(names(), QStringList({"a.txt"}));
    QCOMPARE(m_questions.size(), std::size_t(1));
    QCOMPARE(m_questions.front().text, "These can't be opened:\n" + at("gone.txt") + '\n' + at("secret.txt"));
}

void TestFileDrops::textStaysText()
{
    QMimeData data;
    data.setText("dropped");
    QVERIFY(drop(area()->viewport(), data));
    QCOMPARE(tabs()->current()->bytes(), QByteArray("dropped"));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestFileDrops test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_file_drops.moc"
