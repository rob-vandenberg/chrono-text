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
#include "c_message_box.h"
#include "settings/program_scale.h"
#include "settings/scaled_style.h"
#include "shared/sections_window/c_settings_section.h"
#include "shared/sections_window/c_search_field.h"
#include "shared/sections_window/c_settings_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QStyleFactory>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_settings_window.cpp 0.3.131

// --- Version history ----------------------------------------------------
// v0.3.131: The smallest size is handed in
// v0.2.109: A section can be taken away
// v0.1.67: The style of the program, whose buttons follow the scaling
// v0.1.53: The window is a dialog with the buttons of a window
// v0.0.29: The window follows the UI scaling
// v0.0.28: Initial release

namespace {

// A page with one tick box that takes effect at once in `live`, and is false by default.
class TickSection : public CSettingsSection
{
public:
    TickSection(const QString &name, bool &live)
        : m_name(name)
        , m_live(live)
        , m_box(new QCheckBox(QStringLiteral("Tick")))
    {
        addGroup(QStringLiteral("Group"))->addWidget(m_box);
        m_box->setChecked(m_live);
        m_saved = m_live;
        connect(m_box, &QCheckBox::toggled, this, [this](bool on) {
            m_live = on;
            emit changed();
        });
    }
    QString title() const override { return m_name; }
    bool hasChanges() const override { return m_box->isChecked() != m_saved; }
    void save() override { m_saved = m_box->isChecked(); }
    void revert() override { m_box->setChecked(m_saved); }
    void restoreDefaults() override { m_box->setChecked(false); }
    QCheckBox *box() const { return m_box; }
    bool saved() const { return m_saved; }

private:
    QString m_name;
    bool &m_live;
    QCheckBox *m_box;
    bool m_saved;
};

// Answers the next CMessageBox that opens with the button whose text is `text`, and keeps its title and text.
struct Answer {
    QString title;
    QString text;
    QStringList buttons;
};

void answerNextBox(QObject *context, const QString &button, Answer &seen)
{
    QTimer::singleShot(0, context, [button, &seen] {
        auto *box = qobject_cast<CMessageBox *>(QApplication::activeModalWidget());
        QVERIFY(box != nullptr);
        seen.title = box->windowTitle();
        seen.text = box->text();
        // Standard buttons may carry a mnemonic ("&Cancel").
        const auto words = [](const QAbstractButton *each) { return each->text().remove(QLatin1Char('&')); };
        QAbstractButton *chosen = nullptr;
        for (QAbstractButton *each : box->buttons()) {
            seen.buttons << words(each);
            if (words(each) == button)
                chosen = each;
        }
        if (chosen != nullptr) {
            chosen->click();
        } else {
            box->reject();  // never leaves the question open
            QFAIL(qPrintable("no button " + button + " among " + seen.buttons.join(", ")));
        }
    });
}

} // namespace

class TestSettingsWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void theTitleNamesTheProgramAndGeneralComesFirst();
    void subSectionsStandIndentedAndTheirSectionOpensTheFirst();
    void aSectionIsTakenAway();
    void applyIsGreyedUntilAChangeAndAfterApply();
    void applyIsGreyedAgainWhenAChangeIsSetBack();
    void okSavesAndCloses();
    void cancelWithoutChangesClosesAtOnce();
    void cancelWithChangesAsksAndDiscardPutsBack();
    void saveInTheQuestionSavesAndCloses();
    void cancelInTheQuestionKeepsTheWindowAsItWas();
    void escapeAndTheCloseButtonAreCancel();
    void restoreDefaultsAsksAndTouchesOnlyTheActiveSection();
    void enterNeverPressesOk();
    void pageUpAndPageDownChangeTheSection();
    void aNumberFieldKeepsPageUpAndPageDown();
    void theSizeIsRemembered();
    void theWindowGrowsAndShrinksWithTheScaling();

private:
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<CSettingsWindow> m_window;
    bool m_general = false;
    bool m_other = false;
    TickSection *m_generalPage = nullptr;
    TickSection *m_otherPage = nullptr;
};

void TestSettingsWindow::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_general = false;
    m_other = false;
    m_window = std::make_unique<CSettingsWindow>("Program", m_settings.get(), QSize(800, 500), QSize(760, 0));
    m_generalPage = new TickSection("General", m_general);
    m_otherPage = new TickSection("Other", m_other);
    m_window->addSection(m_generalPage);
    m_window->addSection(m_otherPage);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
}

void TestSettingsWindow::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestSettingsWindow::theTitleNamesTheProgramAndGeneralComesFirst()
{
    QCOMPARE(m_window->windowTitle(), QString("Program - Settings"));
    QCOMPARE(m_window->currentSection(), 0);
    QCOMPARE(m_window->sectionList()->item(0)->text(), QString("General"));
    // A dialog stays above the window it belongs to, also on X11; this one has all buttons and is not modal.
    QCOMPARE(m_window->windowType(), Qt::Dialog);
    for (const Qt::WindowType button : {Qt::WindowMinimizeButtonHint, Qt::WindowMaximizeButtonHint, Qt::WindowCloseButtonHint})
        QVERIFY(m_window->windowFlags().testFlag(button));
    QVERIFY(!m_window->isModal());
    QCOMPARE(m_window->restoreDefaultsButton()->text(), QString("Restore Defaults"));
    QCOMPARE(m_window->okButton()->text(), QString("OK"));
    QCOMPARE(m_window->applyButton()->text(), QString("Apply"));
    QCOMPARE(m_window->cancelButton()->text(), QString("Cancel"));
    // Restore Defaults stands left, at the page's edge; OK, Apply and Cancel at the right.
    QVERIFY(m_window->restoreDefaultsButton()->mapTo(m_window.get(), QPoint()).x() < m_window->okButton()->mapTo(m_window.get(), QPoint()).x());
    QVERIFY(m_window->sectionList()->width() >= 160);
    // 6 px between two buttons, whatever order the desktop gives them.
    std::vector<QPushButton *> buttons{m_window->okButton(), m_window->applyButton(), m_window->cancelButton()};
    std::sort(buttons.begin(), buttons.end(), [](const QPushButton *a, const QPushButton *b) { return a->x() < b->x(); });
    QCOMPARE(buttons[1]->x() - buttons[0]->geometry().right() - 1, 6);
    QCOMPARE(buttons[2]->x() - buttons[1]->geometry().right() - 1, 6);
}

void TestSettingsWindow::subSectionsStandIndentedAndTheirSectionOpensTheFirst()
{
    bool sub = false;
    auto *parentPage = new TickSection("Parent", sub);
    auto *child = new TickSection("Child", sub);
    const int parent = m_window->addSection(parentPage);
    const int childSection = m_window->addSection(child, parent);
    QCOMPARE(m_window->sectionList()->item(3)->text(), QString("Child"));
    m_window->setCurrentSection(parent);
    QCOMPARE(m_window->currentSection(), childSection);
    // Up from the first sub-section goes to the section before its parent, and Down comes back.
    for (const Qt::Key up : {Qt::Key_Up, Qt::Key_PageUp}) {
        QTest::keyClick(m_window->sectionList(), up);
        QCOMPARE(m_window->currentSection(), 1);
        QTest::keyClick(m_window->sectionList(), Qt::Key_Down);
        QCOMPARE(m_window->currentSection(), childSection);
    }
}

void TestSettingsWindow::aSectionIsTakenAway()
{
    CSectionsWindow window(nullptr, QString(), QSize(600, 400), QSize(400, 300));
    window.enableSearch();
    const auto add = [&window](const QString &name, int parent = -1) { return window.addSection(name, new QLabel("page of " + name), parent); };
    const auto rows = [&window] {
        QStringList all;
        for (int row = 0; row < window.sectionList()->count(); ++row)
            all += window.sectionList()->item(row)->text();
        return all.join(' ');
    };
    const auto open = [&window] { return static_cast<QLabel *>(window.page(window.currentSection()))->text(); };
    add("One");
    const int group = add("Group");
    add("Two");
    add("Sub", group);
    add("Subtoo", group);
    window.show();
    window.setCurrentSection(3);
    window.removeSection(0);
    QCOMPARE(rows(), QString("Group Sub Subtoo Two"));
    QCOMPARE(open(), QString("page of Sub"));
    window.removeSection(window.currentSection());
    QCOMPARE(open(), QString("page of Subtoo"));
    window.searchField()->setText("sub");
    QCOMPARE(rows(), QString("Group Subtoo"));
    window.removeSection(0);  // with the sub-sections
    QVERIFY(window.nothingFound()->isVisible());
    QCOMPARE(window.currentSection(), -1);
    window.searchField()->clear();
    QCOMPARE(rows(), QString("Two"));
    QCOMPARE(open(), QString("page of Two"));
    window.removeSection(0);
    QCOMPARE(window.sectionCount(), 0);
    QCOMPARE(window.currentSection(), -1);
    window.searchField()->setText("x");
    window.searchField()->clear();
    add("New");
    QCOMPARE(open(), QString("page of New"));
}

void TestSettingsWindow::applyIsGreyedUntilAChangeAndAfterApply()
{
    QVERIFY(!m_window->applyButton()->isEnabled());
    m_generalPage->box()->setChecked(true);
    QVERIFY(m_general);  // at once, before any button
    QVERIFY(m_window->applyButton()->isEnabled());
    m_window->applyButton()->click();
    QVERIFY(m_generalPage->saved());
    QVERIFY(!m_window->applyButton()->isEnabled());
    QVERIFY(m_window->isVisible());
}

void TestSettingsWindow::applyIsGreyedAgainWhenAChangeIsSetBack()
{
    m_generalPage->box()->setChecked(true);
    m_generalPage->box()->setChecked(false);
    QVERIFY(!m_window->applyButton()->isEnabled());
}

void TestSettingsWindow::okSavesAndCloses()
{
    m_otherPage->box()->setChecked(true);
    m_window->okButton()->click();
    QVERIFY(m_otherPage->saved());
    QVERIFY(!m_window->isVisible());
}

void TestSettingsWindow::cancelWithoutChangesClosesAtOnce()
{
    m_window->cancelButton()->click();
    QVERIFY(!m_window->isVisible());
}

void TestSettingsWindow::cancelWithChangesAsksAndDiscardPutsBack()
{
    m_generalPage->box()->setChecked(true);
    m_otherPage->box()->setChecked(true);
    Answer seen;
    answerNextBox(this, "Discard", seen);
    m_window->cancelButton()->click();
    QCOMPARE(seen.title, QString("Unsaved changes"));
    QCOMPARE(seen.text, QString("Save the changes you made in Settings?"));
    QVERIFY(seen.buttons.contains("Save"));
    QVERIFY(seen.buttons.contains("Cancel"));
    QVERIFY(!m_window->isVisible());
    QVERIFY(!m_general && !m_other);  // every section back, at once
}

void TestSettingsWindow::saveInTheQuestionSavesAndCloses()
{
    m_generalPage->box()->setChecked(true);
    Answer seen;
    answerNextBox(this, "Save", seen);
    m_window->cancelButton()->click();
    QVERIFY(!m_window->isVisible());
    QVERIFY(m_generalPage->saved());
}

void TestSettingsWindow::cancelInTheQuestionKeepsTheWindowAsItWas()
{
    m_generalPage->box()->setChecked(true);
    Answer seen;
    answerNextBox(this, "Cancel", seen);
    m_window->cancelButton()->click();
    QVERIFY(m_window->isVisible());
    QVERIFY(m_general);
    QVERIFY(m_window->applyButton()->isEnabled());
}

void TestSettingsWindow::escapeAndTheCloseButtonAreCancel()
{
    m_generalPage->box()->setChecked(true);
    Answer seen;
    answerNextBox(this, "Cancel", seen);
    QTest::keyClick(m_window.get(), Qt::Key_Escape);
    QCOMPARE(seen.title, QString("Unsaved changes"));
    QVERIFY(m_window->isVisible());
    Answer again;
    answerNextBox(this, "Discard", again);
    m_window->close();  // the title bar's close button
    QCOMPARE(again.title, QString("Unsaved changes"));
    QVERIFY(!m_window->isVisible());
    QVERIFY(!m_general);
}

void TestSettingsWindow::restoreDefaultsAsksAndTouchesOnlyTheActiveSection()
{
    m_generalPage->box()->setChecked(true);
    m_otherPage->box()->setChecked(true);
    m_window->apply();
    m_window->setCurrentSection(1);
    Answer refused;
    answerNextBox(this, "Cancel", refused);
    m_window->restoreDefaultsButton()->click();
    QCOMPARE(refused.title, QString("Restore defaults"));
    QCOMPARE(refused.text, QString("Restore the default values on this page?"));
    QVERIFY(refused.buttons.contains("Restore Defaults"));
    QVERIFY(m_other);
    Answer seen;
    answerNextBox(this, "Restore Defaults", seen);
    m_window->restoreDefaultsButton()->click();
    QVERIFY(!m_other);
    QVERIFY(m_general);  // the other section is not touched
    QVERIFY(m_otherPage->saved());  // nothing is saved
    QVERIFY(m_window->applyButton()->isEnabled());
}

void TestSettingsWindow::enterNeverPressesOk()
{
    m_generalPage->box()->setChecked(true);
    QVERIFY(!m_window->okButton()->isDefault());
    QVERIFY(!m_window->restoreDefaultsButton()->isDefault());
    m_generalPage->box()->setFocus();
    QTest::keyClick(m_generalPage->box(), Qt::Key_Return);
    QVERIFY(m_window->isVisible());
    QVERIFY(!m_generalPage->saved());
}

void TestSettingsWindow::pageUpAndPageDownChangeTheSection()
{
    m_generalPage->box()->setFocus();
    QTest::keyClick(m_generalPage->box(), Qt::Key_PageDown);
    QCOMPARE(m_window->currentSection(), 1);
    QTest::keyClick(m_window->sectionList(), Qt::Key_PageUp);
    QCOMPARE(m_window->currentSection(), 0);
    QTest::keyClick(m_window->sectionList(), Qt::Key_PageUp);  // nothing before the first
    QCOMPARE(m_window->currentSection(), 0);
}

void TestSettingsWindow::aNumberFieldKeepsPageUpAndPageDown()
{
    auto *number = new QSpinBox;
    number->setRange(0, 100);
    m_generalPage->addGroup("Number")->addWidget(number);
    number->setFocus();
    QTest::keyClick(number, Qt::Key_PageUp);
    QCOMPARE(m_window->currentSection(), 0);
    QVERIFY(number->value() > 0);
}

void TestSettingsWindow::theSizeIsRemembered()
{
    m_window->resize(780, 640);  // fits the offscreen screen, which bounds a remembered size
    const QSize shown = m_window->size();
    m_window->close();
    m_window = std::make_unique<CSettingsWindow>("Program", m_settings.get(), QSize(800, 500), QSize(760, 0));
    bool unused = false;
    m_window->addSection(new TickSection("General", unused));
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    QCOMPARE(m_window->size(), shown);
}

void TestSettingsWindow::theWindowGrowsAndShrinksWithTheScaling()
{
    QApplication::setStyle(new chrono_text::ScaledStyle(QStyleFactory::create("Fusion")));  // as the program does
    QCoreApplication::processEvents();
    const QSize full = m_window->size();
    for (const int percent : {50, 75, 100}) {
        chrono_text::setProgramScale(percent);
        QTRY_VERIFY(std::abs(m_window->width() - full.width() * percent / 100) <= 1);
        QTRY_VERIFY(std::abs(m_window->height() - full.height() * percent / 100) <= 1);
    }
}

QTEST_MAIN(TestSettingsWindow)
#include "test_settings_window.moc"
