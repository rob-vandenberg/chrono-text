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
#include "documents/languages.h"
#include "documents/questions.h"
#include "files_on_disk/file_types_windows.h"
#include "main_window.h"
#include "settings_pages/file_types_page_windows.h"

#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>

#include <map>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_file_types_windows.cpp 1.3.183

// --- Version history ----------------------------------------------------
// v1.3.183: Gray languages and the explanation
// v1.3.182: Initial release

using namespace chrono_text;

namespace {

// Names of the test's own: the file types of whoever runs it are never touched.
const QString ours = QStringLiteral("ChronoTextTest.Program");
const QString former = QStringLiteral("ChronoTextTest.Former");
const QString application = QStringLiteral("Applications\\chrono-text-test.exe");
const QString kept = QStringLiteral("Software\\Chrono Text Test\\Former programs");
const QString choices = QStringLiteral("Software\\Chrono Text Test\\Choices");
const QString classes = QStringLiteral("HKEY_CURRENT_USER\\Software\\Classes");

QSettings key(const QString &name)
{
    return QSettings(name, QSettings::NativeFormat);
}

void addProgram(const QString &name, const QString &file)
{
    key(classes + '\\' + name + "\\shell\\open\\command").setValue(".", '"' + QDir::toNativeSeparators(file) + "\" \"%1\"");
}

void setDefault(const QString &extension, const QString &program)
{
    key(classes + "\\." + extension).setValue(".", program);
}

QString defaultOf(const QString &extension)
{
    return key(classes + "\\." + extension).value(".").toString();
}

bool isThere(const QString &root, const QString &name)
{
    return key(root).childGroups().contains(name, Qt::CaseInsensitive);
}

// Windows as the page sees it, in the memory of the test alone.
class MadeUpWindows : public FileTypesOfWindows
{
public:
    explicit MadeUpWindows(std::map<QString, State> &states, bool &isInstalled, bool &isWritable)
        : m_states(states), m_isInstalled(isInstalled), m_isWritable(isWritable) {}
    bool isInstalled() const override { return m_isInstalled; }
    State stateOf(const QString &extension) const override
    {
        const auto state = m_states.find(extension);
        return state == m_states.end() ? State() : state->second;
    }
    bool change(const QStringList &taken, const QStringList &givenBack) override
    {
        if (!m_isWritable)
            return false;
        for (const QString &each : taken)
            m_states[each] = {true, false, "Chrono Text"};
        for (const QString &each : givenBack)
            m_states[each] = {false, false, "Former"};
        return true;
    }

private:
    std::map<QString, State> &m_states;
    bool &m_isInstalled;
    bool &m_isWritable;
};

} // namespace

class TestFileTypesWindows : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void takenOverAndGivenBack();
    void oneWithoutAProgram();
    void aFormerProgramThatIsGone();
    void onlyWhatIsAskedChanges();
    void lookingChangesNothing();
    void theNewestChoiceCounts();
    void theUninstallGivesAllBack();

    void languagesAndExtensions();
    void anExtensionOfSeveralLanguages();
    void selectAll();
    void selectNone();
    void selectUnused();
    void onlyApplyChangesWindows();
    void aChoiceInWindowsIsGray();
    void aLanguageWithOnlyGrayExtensions();
    void theExplanation();
    void backFromWindows();
    void whenItCannotBeWritten();
    void notInstalled();

private:
    void open();
    Qt::CheckState stateOf(const QString &language) const { return m_page->rowOf(language)->checkState(); }
    QTreeWidgetItem *show(const QString &language, const QString &extension) const
    {
        m_page->list()->setCurrentItem(m_page->rowOf(language));
        return m_page->rowOfExtension(extension);
    }

    static void clean();

    std::unique_ptr<FileTypesOfWindows> m_types;
    std::map<QString, FileTypesOfWindows::State> m_states;
    bool m_isInstalled = true;
    bool m_isWritable = true;
    std::vector<Question> m_questions;
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<WindowsFileTypesPage> m_page;
};

void TestFileTypesWindows::clean()
{
    for (const QString &name : {ours, former, QString(".chronotexttest5"), QString(".chronotexttest6"), QString(".chronotexttest7")})
        key(classes).remove(name);
    key("HKEY_CURRENT_USER\\Software").remove("Chrono Text Test");
}

void TestFileTypesWindows::init()
{
    clean();
    addProgram(ours, QCoreApplication::applicationFilePath());
    addProgram(former, qEnvironmentVariable("SystemRoot") + "/System32/notepad.exe");
    m_types = std::make_unique<FileTypesOfWindows>(FileTypesOfWindows::Names{ours, application, kept, choices});
    m_states = {{"cpp", {false, true, "Other"}}, {"h", {false, false, "Other"}}, {"txt", {true, true, "Chrono Text"}}, {"py", {false, false, "Runner"}}, {"hpp", {true, false, "Chrono Text"}}};
    m_isInstalled = true;
    m_isWritable = true;
    m_questions.clear();
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
}

void TestFileTypesWindows::cleanup()
{
    m_page.reset();
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
    clean();
}

void TestFileTypesWindows::open()
{
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.front();
    });
    m_page = std::make_unique<WindowsFileTypesPage>(*m_window->fileCommands(), std::make_unique<MadeUpWindows>(m_states, m_isInstalled, m_isWritable), [] {});
    m_page->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_page.get()));
}

void TestFileTypesWindows::takenOverAndGivenBack()
{
    QVERIFY(m_types->isInstalled());
    setDefault("chronotexttest5", former);
    const FileTypesOfWindows::State before = m_types->stateOf("chronotexttest5");
    QVERIFY(!before.isOurs && !before.isChosen);
    QVERIFY(!before.program.isEmpty());

    QVERIFY(m_types->change({"chronotexttest5"}, {}));
    const FileTypesOfWindows::State taken = m_types->stateOf("chronotexttest5");
    QVERIFY(taken.isOurs && !taken.isChosen);
    QCOMPARE(taken.program, QString("test_file_types_windows"));  // a program without a description in its file has the name of that file
    // Taken twice, the former program is still the other one.
    QVERIFY(m_types->change({"chronotexttest5"}, {}));

    QVERIFY(m_types->change({}, {"chronotexttest5"}));
    QCOMPARE(defaultOf("chronotexttest5"), former);
    QCOMPARE(m_types->stateOf("chronotexttest5").program, before.program);
    QVERIFY(!isThere("HKEY_CURRENT_USER\\Software", "Chrono Text Test"));
}

void TestFileTypesWindows::oneWithoutAProgram()
{
    QVERIFY(m_types->stateOf("chronotexttest5").program.isEmpty());
    QVERIFY(m_types->change({"chronotexttest5"}, {}));
    QVERIFY(m_types->stateOf("chronotexttest5").isOurs);
    QVERIFY(m_types->change({}, {"chronotexttest5"}));
    QVERIFY(!isThere(classes, ".chronotexttest5"));

    // Chrono Text only offers itself, as after its setup, and Windows opens the file with it: nobody chose that.
    key(classes + "\\.chronotexttest6\\OpenWithProgids").setValue(ours, "");
    const FileTypesOfWindows::State offered = m_types->stateOf("chronotexttest6");
    QVERIFY(!offered.isOurs);
    QVERIFY(offered.program.isEmpty());
    QVERIFY(m_types->change({"chronotexttest6"}, {}));
    QVERIFY(m_types->stateOf("chronotexttest6").isOurs);
    QVERIFY(m_types->change({}, {"chronotexttest6"}));
    QVERIFY(!m_types->stateOf("chronotexttest6").isOurs);
    QVERIFY(isThere(classes + "\\.chronotexttest6", "OpenWithProgids"));
}

void TestFileTypesWindows::aFormerProgramThatIsGone()
{
    addProgram(former, m_folder->filePath("uninstalled.exe"));
    for (const QString &extension : {QString("chronotexttest5"), QString("chronotexttest6")})
        setDefault(extension, former);
    QVERIFY(m_types->change({"chronotexttest5", "chronotexttest6"}, {}));
    // Its entry is still there, but its file isn't.
    QVERIFY(m_types->change({}, {"chronotexttest5"}));
    QVERIFY(!isThere(classes, ".chronotexttest5"));
    // Its entry is gone too.
    key(classes).remove(former);
    QVERIFY(m_types->change({}, {"chronotexttest6"}));
    QVERIFY(!isThere(classes, ".chronotexttest6"));
}

void TestFileTypesWindows::onlyWhatIsAskedChanges()
{
    for (const QString &extension : {QString("chronotexttest5"), QString("chronotexttest6"), QString("chronotexttest7")})
        setDefault(extension, former);
    QVERIFY(m_types->change({"chronotexttest5", "chronotexttest6"}, {}));
    QCOMPARE(defaultOf("chronotexttest7"), former);
    // Another program took one of them since: it keeps it.
    setDefault("chronotexttest6", "ChronoTextTest.Another");
    QVERIFY(m_types->change({}, {"chronotexttest6"}));
    QCOMPARE(defaultOf("chronotexttest6"), QString("ChronoTextTest.Another"));
    QCOMPARE(defaultOf("chronotexttest5"), ours);
}

void TestFileTypesWindows::lookingChangesNothing()
{
    // Several programs offer themselves: asked about such an extension, Windows makes a key for it.
    const QString explorer = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\FileExts";
    key(classes + "\\.chronotexttest5\\OpenWithProgids").setValue(former, "");
    key(classes + "\\.chronotexttest5\\OpenWithProgids").setValue(ours, "");
    QVERIFY(!m_types->stateOf("chronotexttest5").isOurs);
    setDefault("chronotexttest5", former);
    const QString program = m_types->stateOf("chronotexttest5").program;
    QVERIFY(!program.isEmpty());
    QVERIFY(m_types->change({"chronotexttest5"}, {}));
    QCOMPARE(m_types->stateOf("chronotexttest5").program, QString("test_file_types_windows"));
    QVERIFY(m_types->change({}, {"chronotexttest5"}));
    QCOMPARE(m_types->stateOf("chronotexttest5").program, program);
    QVERIFY(!isThere(explorer, ".chronotexttest5"));
}

void TestFileTypesWindows::theNewestChoiceCounts()
{
    const QString own = "HKEY_CURRENT_USER\\" + choices + "\\.chronotexttest5";
    QVERIFY(!m_types->stateOf("chronotexttest5").isChosen);
    key(own + "\\UserChoice").setValue("ProgId", former);
    QVERIFY(!m_types->stateOf("chronotexttest5").isChosen);  // without its Hash
    key(own + "\\UserChoice").setValue("Hash", "made up");
    QVERIFY(m_types->stateOf("chronotexttest5").isChosen);
    QVERIFY(!m_types->stateOf("chronotexttest5").isOurs);
    // A newer Windows 11 lets the old one stand.
    key(own + "\\UserChoiceLatest\\ProgId").setValue("ProgId", ours);
    QVERIFY(!m_types->stateOf("chronotexttest5").isOurs);
    key(own + "\\UserChoiceLatest").setValue("Hash", "made up");
    QVERIFY(m_types->stateOf("chronotexttest5").isChosen);
    QVERIFY(m_types->stateOf("chronotexttest5").isOurs);
}

void TestFileTypesWindows::theUninstallGivesAllBack()
{
    setDefault("chronotexttest5", former);
    setDefault("chronotexttest7", former);
    QVERIFY(m_types->change({"chronotexttest5", "chronotexttest6", "chronotexttest7"}, {}));
    setDefault("chronotexttest7", "ChronoTextTest.Another");
    QVERIFY(m_types->giveAllBack());
    QCOMPARE(defaultOf("chronotexttest5"), former);
    QVERIFY(!isThere(classes, ".chronotexttest6"));
    QCOMPARE(defaultOf("chronotexttest7"), QString("ChronoTextTest.Another"));
    QVERIFY(!isThere("HKEY_CURRENT_USER\\Software", "Chrono Text Test"));
}

void TestFileTypesWindows::languagesAndExtensions()
{
    open();
    // .hpp is ticked, .cpp can only be changed in Windows, the others are not: some of them.
    QCOMPARE(stateOf("cpp"), Qt::PartiallyChecked);
    QVERIFY(show("cpp", "hpp")->checkState(0) == Qt::Checked);
    QCOMPARE(show("cpp", "hpp")->text(0), QString(".hpp"));
    QCOMPARE(show("cpp", "hpp")->text(1), QString("Chrono Text"));
    // The language ticks all its extensions that can be ticked.
    QSignalSpy changes(m_page.get(), &WindowsFileTypesPage::changed);
    m_page->rowOf("cpp")->setCheckState(Qt::Checked);
    QCOMPARE(changes.count(), 1);
    QCOMPARE(stateOf("cpp"), Qt::Checked);
    for (const QString &extension : languages::extensionsOf("cpp"))
        QCOMPARE(show("cpp", extension)->checkState(0), extension == "cpp" ? Qt::Unchecked : Qt::Checked);
    m_page->rowOf("cpp")->setCheckState(Qt::Unchecked);
    QCOMPARE(stateOf("cpp"), Qt::Unchecked);
    QCOMPARE(show("cpp", "hpp")->checkState(0), Qt::Unchecked);
    // The space bar ticks the chosen row.
    m_page->extensions()->setCurrentItem(show("cpp", "hpp"), 1);
    QTest::keyClick(m_page->extensions(), Qt::Key_Space);
    QCOMPARE(show("cpp", "hpp")->checkState(0), Qt::Checked);
    QCOMPARE(stateOf("cpp"), Qt::PartiallyChecked);
    QVERIFY(!m_page->hasChanges());
}

void TestFileTypesWindows::anExtensionOfSeveralLanguages()
{
    // One that two languages have.
    QString one;
    QString other;
    QString shared;
    for (const LanguageInfo &first : languages::all()) {
        for (const LanguageInfo &second : languages::all()) {
            for (const QString &extension : languages::extensionsOf(first.name)) {
                if (shared.isEmpty() && first.name != second.name && languages::extensionsOf(second.name).contains(extension)) {
                    one = first.name;
                    other = second.name;
                    shared = extension;
                }
            }
        }
    }
    QVERIFY(!shared.isEmpty());
    open();
    show(one, shared)->setCheckState(0, Qt::Checked);
    QCOMPARE(show(other, shared)->checkState(0), Qt::Checked);
    QVERIFY(stateOf(other) != Qt::Unchecked);
    show(other, shared)->setCheckState(0, Qt::Unchecked);
    QCOMPARE(show(one, shared)->checkState(0), Qt::Unchecked);
}

void TestFileTypesWindows::selectAll()
{
    m_states["bat"] = {true, false, "Chrono Text"};
    open();
    m_page->selectAll()->click();
    QVERIFY(m_page->hasChanges());
    QCOMPARE(show("cpp", "h")->checkState(0), Qt::Checked);
    QCOMPARE(show("cpp", "cpp")->checkState(0), Qt::Unchecked);  // the user's own choice in Windows
    QCOMPARE(stateOf("cpp"), Qt::Checked);
    // Those that Windows runs stay as they are.
    QCOMPARE(show("python", "py")->checkState(0), Qt::Unchecked);
    QCOMPARE(show("batch", "bat")->checkState(0), Qt::Checked);
    QCOMPARE(show("batch", "cmd")->checkState(0), Qt::Unchecked);
    // The user can still tick them.
    m_page->rowOf("python")->setCheckState(Qt::Checked);
    QCOMPARE(show("python", "py")->checkState(0), Qt::Checked);
}

void TestFileTypesWindows::selectNone()
{
    open();
    m_page->selectAll()->click();
    m_page->selectNone()->click();
    for (int row = 0; row < m_page->list()->count(); ++row)
        QCOMPARE(m_page->list()->item(row)->checkState(), m_page->list()->item(row) == m_page->rowOf("normal") ? Qt::Checked : Qt::Unchecked);
    QCOMPARE(show("cpp", "hpp")->checkState(0), Qt::Unchecked);
    m_page->save();
    QVERIFY(!m_states.at("hpp").isOurs);
    QVERIFY(m_states.at("txt").isOurs);  // only Windows can change it
}

void TestFileTypesWindows::selectUnused()
{
    open();
    m_page->selectUnused()->click();
    QCOMPARE(show("cpp", "h")->checkState(0), Qt::Unchecked);    // has a program
    QCOMPARE(show("cpp", "hpp")->checkState(0), Qt::Checked);    // was ticked
    QCOMPARE(show("cpp", "cxx")->checkState(0), Qt::Checked);    // had none
    QCOMPARE(show("cpp", "cxx")->text(1), QString("no program chosen yet"));  // until it is applied
    QCOMPARE(show("python", "py")->checkState(0), Qt::Unchecked);
}

void TestFileTypesWindows::onlyApplyChangesWindows()
{
    const auto before = m_states;
    open();
    m_page->selectAll()->click();
    m_page->revert();
    QVERIFY(!m_page->hasChanges());
    QCOMPARE(m_states.size(), before.size());
    QCOMPARE(show("cpp", "h")->checkState(0), Qt::Unchecked);
    show("cpp", "h")->setCheckState(0, Qt::Checked);
    show("cpp", "hpp")->setCheckState(0, Qt::Unchecked);
    QVERIFY(!m_states.at("h").isOurs);
    m_page->save();
    QVERIFY(m_states.at("h").isOurs);
    QCOMPARE(m_states.at("hpp").program, QString("Former"));
    QCOMPARE(m_states.size(), before.size());  // no other one
    QCOMPARE(show("cpp", "hpp")->text(1), QString("Former"));
    QVERIFY(!m_page->hasChanges());
    QVERIFY(m_questions.empty());
}

void TestFileTypesWindows::aChoiceInWindowsIsGray()
{
    open();
    QTreeWidgetItem *other = show("cpp", "cpp");
    QVERIFY(other->isDisabled());
    QCOMPARE(other->checkState(0), Qt::Unchecked);
    QCOMPARE(other->text(1), QString("Other"));
    QTreeWidgetItem *own = show("normal", "txt");
    QVERIFY(own->isDisabled());
    QCOMPARE(own->checkState(0), Qt::Checked);
    QCOMPARE(own->text(1), QString("Chrono Text"));
}

void TestFileTypesWindows::aLanguageWithOnlyGrayExtensions()
{
    for (const QString &extension : languages::extensionsOf("yaml"))
        m_states[extension] = {true, true, "Chrono Text"};
    for (const QString &extension : languages::extensionsOf("rust"))
        m_states[extension] = {false, true, "Other"};
    open();
    const auto isGray = [this](const QString &language) { return LanguageList::isGray(m_page->rowOf(language)); };
    QVERIFY(isGray("yaml"));
    QCOMPARE(stateOf("yaml"), Qt::Checked);
    QVERIFY(isGray("rust"));
    QCOMPARE(stateOf("rust"), Qt::Unchecked);
    QVERIFY(!isGray("cpp"));  // some of them
    // Nothing changes a gray one, but it can be chosen.
    auto *list = static_cast<LanguageList *>(m_page->list());
    list->scrollToItem(m_page->rowOf("rust"));
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->tickBox(m_page->rowOf("rust")).center());
    QCOMPARE(list->currentItem(), m_page->rowOf("rust"));
    QTest::keyClick(list, Qt::Key_Space);
    QCOMPARE(stateOf("rust"), Qt::Unchecked);
    QVERIFY(!m_page->hasChanges());
    // One of the others becomes Chrono Text's in Windows, one not: off.
    m_states[languages::extensionsOf("yaml").constFirst()] = {false, true, "Other"};
    QEvent back(QEvent::WindowActivate);
    QCoreApplication::sendEvent(m_page.get(), &back);
    QVERIFY(isGray("yaml"));
    QCOMPARE(stateOf("yaml"), Qt::Unchecked);
}

void TestFileTypesWindows::theExplanation()
{
    const QStringList extensions = languages::extensionsOf("cpp");
    const QString first = extensions.at(0).toLower();
    const QString second = extensions.at(1).toLower();
    const QString sentence = "Grayed out extensions can't be changed here, because you already chose a program for them in Windows.";
    for (auto &[extension, state] : m_states)
        state.isChosen = false;
    // Gray, and one of them opens with another program: how to change it, for the first of those.
    m_states[first] = {true, true, "Chrono Text"};
    m_states[second] = {false, true, "Other"};
    open();
    show("cpp", second);
    QVERIFY(m_page->explanation()->isVisible());
    QVERIFY(m_page->explanation()->text().startsWith(sentence + " To open them"));
    QVERIFY(m_page->explanation()->text().contains("right-click a ." + second + " file"));
    QVERIFY(m_page->explanation()->text().contains("open ." + second + " files"));
    // Chosen in Windows as the text says, and back: only why it is gray.
    m_states[second] = {true, true, "Chrono Text"};
    QEvent back(QEvent::WindowActivate);
    QCoreApplication::sendEvent(m_page.get(), &back);
    QVERIFY(m_page->explanation()->isVisible());
    QCOMPARE(m_page->explanation()->text(), sentence);
    // Nothing gray.
    show("python", "py");
    QVERIFY(!m_page->explanation()->isVisible());
}

void TestFileTypesWindows::backFromWindows()
{
    open();
    show("cpp", "h")->setCheckState(0, Qt::Checked);
    show("cpp", "hxx")->setCheckState(0, Qt::Checked);
    // In Windows the user chose a program for one of the two, and for another one.
    m_states["hxx"] = {false, true, "Other"};
    m_states["cc"] = {true, true, "Chrono Text"};
    QEvent back(QEvent::WindowActivate);
    QCoreApplication::sendEvent(m_page.get(), &back);
    QCOMPARE(show("cpp", "h")->checkState(0), Qt::Checked);
    QVERIFY(show("cpp", "hxx")->isDisabled());
    QCOMPARE(show("cpp", "hxx")->checkState(0), Qt::Unchecked);
    QVERIFY(show("cpp", "cc")->isDisabled());
    QCOMPARE(show("cpp", "cc")->checkState(0), Qt::Checked);
    m_page->save();
    QVERIFY(m_states.at("h").isOurs);
    QVERIFY(!m_states.at("hxx").isOurs);
}

void TestFileTypesWindows::whenItCannotBeWritten()
{
    open();
    m_isWritable = false;
    show("cpp", "h")->setCheckState(0, Qt::Checked);
    m_page->save();
    QCOMPARE(m_questions.size(), std::size_t(1));
    QCOMPARE(show("cpp", "h")->checkState(0), Qt::Unchecked);
    QVERIFY(!m_page->hasChanges());
}

void TestFileTypesWindows::notInstalled()
{
    m_isInstalled = false;
    open();
    QVERIFY(m_page->note()->isVisible());
    QVERIFY(m_page->note()->text().contains("isn't installed"));
    for (int row = 0; row < m_page->list()->count(); ++row)
        QVERIFY(LanguageList::isGray(m_page->list()->item(row)));
    QVERIFY(show("cpp", "h")->isDisabled());
    QVERIFY(!m_page->explanation()->isVisible());  // the sentence says why
    QVERIFY(!m_page->selectAll()->isEnabled());
}

QTEST_MAIN(TestFileTypesWindows)
#include "test_file_types_windows.moc"
