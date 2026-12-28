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

#include "chrono/dialog/c_window_blocker.h"
#include "application_setup.h"
#include "chrono/dialog/c_dialog_box.h"
#include "dialog_boxes.h"
#include "documents/document.h"
#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "language_switch.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/program_restart/c_program_restart.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/pages/c_general_section.h"
#include "chrono/sections_window/pages/c_regional_formats_section.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProcess>
#include <QPushButton>
#include <QRadioButton>
#include <QAbstractSpinBox>
#include <QSet>
#include <QSettings>
#include <QSlider>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QWindow>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_general.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.187: One import and one export for every Chrono program
// v1.3.184: A list or a table on a page keeps PgUp and PgDn
// v1.2.172: Also runs on Windows
// v1.2.167: The long date of Regional Formats
// v1.2.162: The title says Preferences
// v1.2.156: The boxes are a CDialogBox
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.3.131: The section numbers after Multi-instance; the Settings window goes no smaller than 760 x 600
// v0.2.122: The slider of the scale is a CArrowSlider
// v0.2.117: Localization stands between Search and Languages
// v0.2.106: Delete All Settings names the macros
// v0.2.102: The search field has the focus after PgUp and PgDn
// v0.2.96: The shortcuts have a window of their own
// v0.1.64: Delete All Settings names more of what goes
// v0.1.59: The clearer names in Settings
// v0.1.58: The factory reset names the themes
// v0.1.57: The sub-sections Styles and File types
// v0.1.56: The sections Languages and Printing
// v0.1.55: The section Files
// v0.1.54: The section Window
// v0.1.53: Settings belongs to the main window and comes back when minimized
// v0.1.52: The warning of the factory reset names the custom texts
// v0.1.49: The status bar counts when the text is painted
// v0.1.45: The section Search
// v0.1.43: The section Editing; the status bar follows Localization
// v0.0.40: Appearance has sub-sections
// v0.0.36: The list has the focus after PgUp and PgDn
// v0.0.35: Only the arrow keys move the slider; PgUp and PgDn change the section from every field
// v0.0.32: The text of the factory reset warning is the program's own
// v0.0.29: Initial release

namespace {

// A program of no name, which keeps what its General section sets.
class FakeProgram : public CGeneralProgram
{
public:
    QList<Language> languages() const override
    {
        return {{"nl", "Nederlands"}, {"en_US", "English (United States)"}, {"de", "Deutsch"}};
    }
    QString language() const override { return m_language; }
    QString defaultLanguage() const override { return "en_US"; }
    void setLanguage(const QString &code) override { m_language = code; }
    Theme theme() const override { return m_theme; }
    void setTheme(Theme theme) override { m_theme = theme; }
    int scale() const override { return chrono_text::programScale(); }
    void setScale(int percent) override { chrono_text::setProgramScale(percent); }
    void save() override { ++saves; }
    CCustomUiTheme &customTheme() override { return m_customTheme; }
    QString factoryResetText() const override { return "What is deleted and what is kept."; }
    void factoryReset() override { ++resets; }

    int saves = 0;
    int resets = 0;

private:
    QString m_language = "en_US";
    Theme m_theme = Theme::System;
    CCustomUiTheme m_customTheme;
};

struct Seen {
    QString title;
    QString text;
};

void answerNextBox(QObject *context, const QString &button, Seen &seen)
{
    QTimer::singleShot(0, context, [button, &seen] {
        auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
        QVERIFY(box != nullptr);
        seen = {box->windowTitle(), box->text()};
        for (QPushButton *each : buttonsOf(*box)) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        box->reject();
        QFAIL(qPrintable("no button " + button));
    });
}

} // namespace

class TestSettingsGeneral : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void theGroupsStandInTheirOrder();
    void theLanguagesStandByNameWithTheCurrentOneFirst();
    void everyChoiceTakesEffectAtOnceAndRevertPutsItBack();
    void theScaleWaitsForTheReleaseOfTheSlider();
    void onlyTheArrowKeysMoveTheSlider();
    void pageUpAndPageDownChangeTheSectionFromEveryField();
    void aScaleTheProgramSetItselfIsNoChange();
    void restoreDefaultsSetsTheDefaultsUnsaved();
    void factoryResetAsksFirst();

    void preferencesOpensOneSettingsWindow();
    void applyKeepsTheChoicesForTheNextStart();
    void discardPutsTheProgramBack();
    void theStatusBarFollowsRegionalFormats();
    void leavingTheProgramAsksAboutUnsavedSettings();
    void aFactoryResetDeletesTheSettingsAndKeepsTheOpenTabs();
    void theNewProgramStartsOnceTheOldOneIsGone();

private:
    void startProgram();
    void endProgram();
    CGeneralSection *general() const { return qobject_cast<CGeneralSection *>(m_preferences->window()->section(0)); }

    std::unique_ptr<FakeProgram> m_fake;
    std::unique_ptr<CGeneralSection> m_section;
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<chrono_text::Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_mainWindow;
    std::unique_ptr<chrono_text::Preferences> m_preferences;
};

void TestSettingsGeneral::init()
{
    chrono_text::setProgramScale(100);
    m_fake = std::make_unique<FakeProgram>();
    m_section = std::make_unique<CGeneralSection>(*m_fake);
    m_folder = std::make_unique<QTemporaryDir>();
}

void TestSettingsGeneral::cleanup()
{
    endProgram();
    m_folder.reset();
    m_section.reset();
    m_fake.reset();
    chrono_text::setProgramScale(100);
    // Page Down in the list of languages chooses another one, for the whole program.
    showLanguage(QStringLiteral("en_US"));
}

void TestSettingsGeneral::startProgram()
{
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<chrono_text::Appearance>(*m_settings);
    m_mainWindow = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_preferences = std::make_unique<chrono_text::Preferences>(*m_mainWindow, *m_appearance, *m_settings);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.get()));
}

void TestSettingsGeneral::endProgram()
{
    m_preferences.reset();
    m_mainWindow.reset();
    m_appearance.reset();
    m_settings.reset();
}

void TestSettingsGeneral::theGroupsStandInTheirOrder()
{
    QCOMPARE(m_section->title(), QString("General"));
    QStringList headings;
    for (int group = 0; group < m_section->groupCount(); ++group)
        headings << m_section->groupHeading(group)->text();
    QCOMPARE(headings, QStringList({"Language", "User-interface theme", "User-interface scaling", "Factory reset"}));
    QCOMPARE(m_section->themeButtons()->button(0)->text(), QString("Light"));
    QCOMPARE(m_section->themeButtons()->button(1)->text(), QString("Dark"));
    QCOMPARE(m_section->themeButtons()->button(2)->text(), QString("Follow the system"));
    QVERIFY(m_section->themeButtons()->button(2)->isChecked());
    QCOMPARE(m_section->scaleText()->text(), QString("100%"));
    QCOMPARE(m_section->scaleSlider()->minimum() * 5, 50);
    QCOMPARE(m_section->scaleSlider()->maximum() * 5, 200);
    QCOMPARE(m_section->factoryResetButton()->text(), QString("Delete All Settings"));
    // A program's own group goes before Factory reset, which stays the last.
    m_section->insertGroup(m_section->groupCount() - 1, "Own");
    QCOMPARE(m_section->groupHeading(3)->text(), QString("Own"));
    QCOMPARE(m_section->groupHeading(4)->text(), QString("Factory reset"));
}

void TestSettingsGeneral::theLanguagesStandByNameWithTheCurrentOneFirst()
{
    QComboBox *list = m_section->languageList();
    QCOMPARE(list->maxVisibleItems(), 20);
    QCOMPARE(list->itemText(0), QString("English (United States)"));
    QCOMPARE(list->itemText(1), QString("Deutsch"));
    QCOMPARE(list->itemText(2), QString("Nederlands"));
    list->setCurrentIndex(2);
    emit list->activated(2);
    QCOMPARE(m_fake->language(), QString("nl"));
    QCOMPARE(list->itemText(0), QString("Nederlands"));
    QCOMPARE(list->currentIndex(), 0);
}

void TestSettingsGeneral::everyChoiceTakesEffectAtOnceAndRevertPutsItBack()
{
    QVERIFY(!m_section->hasChanges());
    emit m_section->languageList()->activated(1);
    m_section->themeButtons()->button(1)->click();
    m_section->scaleSlider()->setValue(30);
    QCOMPARE(m_fake->language(), QString("de"));
    QCOMPARE(m_fake->theme(), CGeneralProgram::Theme::Dark);
    QCOMPARE(chrono_text::programScale(), 150);
    QCOMPARE(m_section->scaleText()->text(), QString("150%"));
    QVERIFY(m_section->hasChanges());
    QCOMPARE(m_fake->saves, 0);
    m_section->revert();
    QCOMPARE(m_fake->language(), QString("en_US"));
    QCOMPARE(m_fake->theme(), CGeneralProgram::Theme::System);
    QCOMPARE(chrono_text::programScale(), 100);
    QVERIFY(m_section->themeButtons()->button(2)->isChecked());
    QVERIFY(!m_section->hasChanges());
}

void TestSettingsGeneral::theScaleWaitsForTheReleaseOfTheSlider()
{
    QSlider *slider = m_section->scaleSlider();
    slider->setSliderDown(true);
    slider->setSliderPosition(24);
    QCOMPARE(m_section->scaleText()->text(), QString("120%"));  // the percentage follows the drag
    QCOMPARE(chrono_text::programScale(), 100);
    slider->setSliderDown(false);
    QCOMPARE(chrono_text::programScale(), 120);
    QTest::keyClick(slider, Qt::Key_Right);  // a key: one step, at once
    QCOMPARE(chrono_text::programScale(), 125);
}

void TestSettingsGeneral::onlyTheArrowKeysMoveTheSlider()
{
    QSlider *slider = m_section->scaleSlider();
    const int start = slider->value();
    for (const Qt::Key key : {Qt::Key_PageUp, Qt::Key_PageDown, Qt::Key_Home, Qt::Key_End}) {
        QTest::keyClick(slider, key);
        QCOMPARE(slider->value(), start);
    }
    QTest::keyClick(slider, Qt::Key_Right);
    QCOMPARE(slider->value(), start + 1);
    QTest::keyClick(slider, Qt::Key_Down);
    QCOMPARE(slider->value(), start);
}

void TestSettingsGeneral::pageUpAndPageDownChangeTheSectionFromEveryField()
{
    startProgram();
    m_preferences->open();
    CSettingsWindow *window = m_preferences->window();
    // The fields of a group that follows the system are grey, and a grey field has no keyboard.
    for (QCheckBox *follow : window->page(25)->findChildren<QCheckBox *>()) {
        if (follow->isChecked())
            follow->click();
    }
    QSet<QString> kinds;
    for (int section = 0; section < window->sectionCount(); ++section) {
        for (QWidget *field : window->page(section)->findChildren<QWidget *>()) {
            if (field->focusPolicy() == Qt::NoFocus || !field->isEnabled() || field->window() != window)  // a dropdown's open list is the dropdown's
                continue;
            window->setCurrentSection(section);
            const bool isFirst = section == 0;
            const bool isList = qobject_cast<QAbstractItemView *>(field) != nullptr;
            if (isList)
                field->setFocus();  // at its end it passes the key on
            QTest::keyClick(field, isFirst ? Qt::Key_PageDown : Qt::Key_PageUp);
            const bool keepsKeys = qobject_cast<QComboBox *>(field) != nullptr || qobject_cast<QAbstractSpinBox *>(field) != nullptr || isList;
            // Moving passes over the row of a section that has sub-sections: Appearance, Editing, Window and Files.
            const int above = section - 1 == 1 || section - 1 == 7 || section - 1 == 12 || section - 1 == 16 ? section - 2 : section - 1;
            const int expected = keepsKeys ? section : isFirst ? 2 : above;
            QVERIFY2(window->currentSection() == expected, qPrintable(QString("%1 in section %2").arg(field->metaObject()->className()).arg(section)));
            if (!keepsKeys)
                QCOMPARE(window->focusWidget(), window->searchField());
            kinds << field->metaObject()->className();
        }
    }
    QVERIFY2(kinds.contains("QLineEdit") && kinds.contains("CArrowSlider") && kinds.contains("QComboBox") && kinds.contains("QPushButton") && kinds.contains("QListWidget"),
             qPrintable(QStringList(kinds.values()).join(' ')));
}

void TestSettingsGeneral::aScaleTheProgramSetItselfIsNoChange()
{
    chrono_text::setProgramScale(110);  // the program's own keys, which keep it at once
    QCOMPARE(m_section->scaleText()->text(), QString("110%"));
    QVERIFY(!m_section->hasChanges());
}

void TestSettingsGeneral::restoreDefaultsSetsTheDefaultsUnsaved()
{
    emit m_section->languageList()->activated(1);
    m_section->themeButtons()->button(0)->click();
    m_section->scaleSlider()->setValue(20 + 4);
    m_section->save();
    QCOMPARE(m_fake->saves, 1);
    QVERIFY(!m_section->hasChanges());
    m_section->restoreDefaults();
    QCOMPARE(m_fake->language(), QString("en_US"));
    QCOMPARE(m_fake->theme(), CGeneralProgram::Theme::System);
    QCOMPARE(chrono_text::programScale(), 100);
    QVERIFY(m_section->hasChanges());
    QCOMPARE(m_fake->saves, 1);
}

void TestSettingsGeneral::factoryResetAsksFirst()
{
    Seen seen;
    answerNextBox(this, "Cancel", seen);
    m_section->factoryResetButton()->click();
    QCOMPARE(seen.title, QString("Factory reset"));
    QCOMPARE(seen.text, QString("What is deleted and what is kept."));  // the program's own text
    QCOMPARE(m_fake->resets, 0);
    answerNextBox(this, "Reset", seen);
    m_section->factoryResetButton()->click();
    QCOMPARE(m_fake->resets, 1);
}

void TestSettingsGeneral::preferencesOpensOneSettingsWindow()
{
    startProgram();
    QVERIFY(m_preferences->window() == nullptr);
    m_mainWindow->actionFor(Command::Preferences)->trigger();
    CSettingsWindow *window = m_preferences->window();
    QVERIFY(window != nullptr && window->isVisible());
    QCOMPARE(window->windowTitle(), QString("Chrono Text - Preferences"));
    m_mainWindow->actionFor(Command::Preferences)->trigger();
    QCOMPARE(m_preferences->window(), window);
    QCOMPARE(window->windowHandle()->transientParent(), m_mainWindow->windowHandle());
    window->showMinimized();
    m_mainWindow->actionFor(Command::Preferences)->trigger();
    QVERIFY(!window->isMinimized());
    // Only the languages this version carries.
    QCOMPARE(general()->languageList()->count(), 13);
    QCOMPARE(general()->languageList()->itemText(0), QString("English (United States)"));
    // At its smallest the General page needs no scroll bar, at every scale, and has no room to spare.
    // The words take the room they need at every scale, also after a larger one. First the window gets its place,
    // which it takes once more right after it is shown.
    QTest::qWait(50);
    const int slider = general()->scaleSlider()->width();
    general()->scaleSlider()->setValue(20 + 4);
    QCoreApplication::processEvents();
    general()->scaleSlider()->setValue(20);
    QTRY_COMPARE(general()->scaleSlider()->width(), slider);
    const QWidget *page = window->page(0);
    for (const int percent : {50, 100}) {
        general()->scaleSlider()->setValue(percent / 5);
        // Made as small as it goes, until it has taken the new scale: 760 x 600, and the page fills its place without a scroll bar.
        const auto fits = [window, page, percent] {
            window->resize(window->minimumSize());
            return std::abs(window->minimumWidth() - 760 * percent / 100) <= 1 && std::abs(window->minimumHeight() - 600 * percent / 100) <= 1
                   && page->height() == page->parentWidget()->height() && page->height() >= page->sizeHint().height() - 2;
        };
        QTRY_VERIFY(fits());
    }
}

void TestSettingsGeneral::applyKeepsTheChoicesForTheNextStart()
{
    startProgram();
    m_preferences->open();
    general()->themeButtons()->button(1)->click();
    general()->scaleSlider()->setValue(24);
    QVERIFY(m_preferences->window()->applyButton()->isEnabled());
    m_preferences->window()->applyButton()->click();
    QVERIFY(!m_preferences->window()->applyButton()->isEnabled());
    endProgram();
    startProgram();
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::Dark);
    QCOMPARE(m_appearance->scale(), 120);
}

void TestSettingsGeneral::discardPutsTheProgramBack()
{
    startProgram();
    m_preferences->open();
    general()->themeButtons()->button(1)->click();
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::Dark);
    Seen seen;
    answerNextBox(this, "Discard", seen);
    m_preferences->window()->cancelButton()->click();
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::System);
}

void TestSettingsGeneral::theStatusBarFollowsRegionalFormats()
{
    startProgram();
    const auto size = [this] {
        m_mainWindow->textArea()->repaint();
        return m_mainWindow->documentStatusBar()->fieldTexts()[1];
    };
    const auto position = [this] { return m_mainWindow->documentStatusBar()->fieldTexts()[2]; };
    const QByteArray text(12345, 'x');
    m_mainWindow->textArea()->send(SCI_ADDTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.constData()));
    const QString computers = CRegionalFormats().number(12345, 0);
    QCOMPARE(size(), QString("length: %1    lines: 1").arg(computers));
    m_preferences->open();
    CSettingsWindow *window = m_preferences->window();
    auto *regionalFormats = qobject_cast<CRegionalFormatsSection *>(window->section(25));
    QVERIFY(regionalFormats->longDateFormat() != nullptr);
    regionalFormats->followSystem(CRegionalFormats::Group::Numbers)->click();
    const auto choose = [regionalFormats](const QString &separator) {
        regionalFormats->thousandsSeparator()->setText(separator);
        emit regionalFormats->thousandsSeparator()->textEdited(separator);
    };
    choose("'");
    QCOMPARE(size(), QString("length: 12'345    lines: 1"));
    QCOMPARE(position(), QString("Ln: 1    Col: 12'346    Pos: 12'346"));
    // The short form and its tooltip too.
    m_mainWindow->resize(320, m_mainWindow->height());
    QCoreApplication::processEvents();
    QStringList shown;
    for (const QLabel *label : m_mainWindow->statusBar()->findChildren<QLabel *>())
        shown << label->text() << label->toolTip();
    QVERIFY2(shown.contains("12'345 / 1") && shown.contains("length: 12'345    lines: 1"), qPrintable(shown.join('|')));
    choose("");
    QCOMPARE(size(), QString("length: 12345    lines: 1"));
    regionalFormats->revert();  // Discard
    QCOMPARE(size(), QString("length: %1    lines: 1").arg(computers));
    regionalFormats->followSystem(CRegionalFormats::Group::Numbers)->click();
    choose("_");
    window->apply();
    endProgram();
    startProgram();
    m_mainWindow->textArea()->send(SCI_ADDTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.constData()));
    QCOMPARE(size(), QString("length: 12_345    lines: 1"));
    m_preferences->open();
    m_preferences->window()->section(25)->restoreDefaults();
    QCOMPARE(m_mainWindow->documentStatusBar()->fieldTexts()[1], QString("length: %1    lines: 1").arg(computers));
}

void TestSettingsGeneral::leavingTheProgramAsksAboutUnsavedSettings()
{
    startProgram();
    m_preferences->open();
    general()->themeButtons()->button(1)->click();
    Seen seen;
    answerNextBox(this, "Cancel", seen);
    QVERIFY(!m_mainWindow->close());
    QCOMPARE(seen.title, QString("Unsaved changes"));
    QVERIFY(m_mainWindow->isVisible());
    answerNextBox(this, "Discard", seen);
    QVERIFY(m_mainWindow->close());
}

void TestSettingsGeneral::aFactoryResetDeletesTheSettingsAndKeepsTheOpenTabs()
{
    startProgram();
    m_mainWindow->textArea()->send(SCI_ADDTEXT, 7, reinterpret_cast<Scintilla::sptr_t>("unsaved"));
    m_preferences->open();
    general()->themeButtons()->button(1)->click();
    m_preferences->window()->applyButton()->click();
    general()->scaleSlider()->setValue(30);  // not applied: lost with the rest, without a question
    Seen seen;
    answerNextBox(this, "Reset", seen);
    general()->factoryResetButton()->click();
    QCOMPARE(seen.text, QString("Every setting will be deleted, your keyboard shortcuts, custom texts, macros, own keywords and extensions, and your changes to the themes "
                                "that come with the program included. Your files, unsaved texts and your own themes are kept. A factory reset cannot be undone."));
    QVERIFY(!m_mainWindow->isVisible());
    QVERIFY(CProgramRestart::isAsked());
    const QString file = m_settings->fileName();
    endProgram();
    QVERIFY(QFile::exists(file));
    QString started;
    CProgramRestart::setStarter([&started](const QString &program) {
        started = program;
        return true;
    });
    QVERIFY(CProgramRestart::run());
    QCOMPARE(started, QCoreApplication::applicationFilePath());
    QVERIFY(!QFile::exists(file));
    QVERIFY(!CProgramRestart::isAsked());
    startProgram();  // as the restart does
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::System);
    QCOMPARE(m_appearance->scale(), 100);
    QCOMPARE(m_mainWindow->documentTabs()->current()->bytes(), QByteArray("unsaved"));
    QVERIFY(m_mainWindow->documentTabs()->current()->isUnsaved());
}

void TestSettingsGeneral::theNewProgramStartsOnceTheOldOneIsGone()
{
#ifdef Q_OS_WIN
    QSKIP("a script of Linux");
#endif
    // The new program, in a folder with a space and a quote in its name: it writes whether the old one still lived.
    QProcess old;
    old.start("sleep", {"15"});
    QVERIFY(old.waitForStarted());
    QVERIFY(QDir(m_folder->path()).mkdir("it's new"));
    const QString program = m_folder->filePath("it's new/program");
    const QString answer = m_folder->filePath("answer");
    QFile script(program);
    QVERIFY(script.open(QIODevice::WriteOnly));
    script.write(QString("#!/bin/sh\nif kill -0 %1 2>/dev/null; then echo lives > '%2.part'; else echo gone > '%2.part'; fi\n"
                         "mv '%2.part' '%2'\n").arg(QString::number(old.processId()), answer).toUtf8());
    script.close();
    QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QVERIFY(CProgramRestart::startAfter(old.processId(), program));
    old.kill();
    QVERIFY(old.waitForFinished());
    QTRY_VERIFY(QFile::exists(answer));
    QFile said(answer);
    QVERIFY(said.open(QIODevice::ReadOnly));
    QCOMPARE(said.readAll(), QByteArray("gone\n"));
}

QTEST_MAIN(TestSettingsGeneral)
#include "test_settings_general.moc"
