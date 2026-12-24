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
#include "chrono/dialog/c_dialog_box.h"
#include "chrono/look/window_colours.h"
#include "chrono_library.h"
#include "dialog_boxes.h"
#include "documents/column_editor.h"
#include "documents/document.h"
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "menu_bar_keys.h"
#include "menu_table.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/underlined_letters.h"
#include "settings_pages/wrapping_choice.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStyle>
#include <QTabBar>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_menu_keys.cpp 1.3.181

// --- Version history ----------------------------------------------------
// v1.3.181: The small tabs have less room at their sides
// v1.2.156: The boxes are a CDialogBox; the tabs have the colours of the theme in use
// v1.0.133: Uses the Chrono C++ library
// v0.2.112: The letters of windows show with Alt only
// v0.2.83: The tab bar in use
// v0.1.67: Every tab has its buttons for the test of their size
// v0.0.38: The buttons of open tabs follow the UI scaling
// v0.0.37: Initial release

class TestMenuKeys : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void altGoesToTheMenuBarAndBack();
    void theKeysOfTheMenuBar();
    void escGoesBackStepByStep();
    void altWithALetterOpensThatMenu();
    void altWhileAMenuIsOpenGoesBackToTheText();
    void movingTheMouseLeavesAltAlone();
    void altUsedForSomethingElseStaysInTheText_data();
    void altUsedForSomethingElseStaysInTheText();
    void columnSelectionStaysInTheText();
    void aClickEndsIt();
    void anotherWindowEndsIt();
    void aShortcutRunsFromTheMenuBar();
    void f10DoesTheSameUnlessACommandHasIt();
    void theLettersOfAWindowShowWithAltOnly();
    void aLetterAloneAnswersAMessage();
    void theMenuIsNamedHelpAndAboutKeepsItsKeys();
    void theTabInFrontHasItsOwnBackground_data();
    void theTabInFrontHasItsOwnBackground();
    void theButtonsOfOpenTabsFollowTheScaling();

private:
    void startProgram();
    void alt();
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = {});
    QMenuBar *bar() const { return m_window->menuBar(); }
    bool letters() const { return m_window->findChild<chrono_text::MenuBarKeys *>()->showsLetters(); }
    QString chosen() const { return bar()->activeAction() == nullptr ? QString() : bar()->activeAction()->text().remove('&'); }
    QMenu *menu() const { return qobject_cast<QMenu *>(QApplication::activePopupWidget()); }
    bool isInText() const { return QApplication::focusWidget() == m_window->textArea() && menu() == nullptr && !letters() && chosen().isEmpty(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<chrono_text::Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestMenuKeys::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestMenuKeys::cleanup()
{
    while (QWidget *popup = QApplication::activePopupWidget())
        popup->close();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    chrono_text::setProgramScale(100);
}

void TestMenuKeys::startProgram()
{
    m_window.reset();
    m_appearance.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<chrono_text::Appearance>(*m_settings, chrono_text::Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->resize(700, 400);
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    m_window->textArea()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("one\ntwo\nthree\n"));
    m_window->textArea()->send(SCI_SETSEL, 1, 3);
    QVERIFY(isInText());
}

// As the desktop sends it: to the window, which gives it to the widget with the focus.
void TestMenuKeys::press(Qt::Key key, Qt::KeyboardModifiers modifiers)
{
    QWidget *popup = QApplication::activePopupWidget();
    QTest::keyClick((popup != nullptr ? popup : m_window.get())->windowHandle(), key, modifiers);
    QCoreApplication::processEvents();
}

void TestMenuKeys::alt()
{
    const auto window = [this] {
        QWidget *popup = QApplication::activePopupWidget();
        return (popup != nullptr ? popup : m_window.get())->windowHandle();
    };
    QTest::keyPress(window(), Qt::Key_Alt, Qt::AltModifier);
    QTest::keyRelease(window(), Qt::Key_Alt);  // the press may have closed a menu
    QCoreApplication::processEvents();
}

void TestMenuKeys::altGoesToTheMenuBarAndBack()
{
    const auto hint = [this](const QWidget *widget) { return widget->style()->styleHint(QStyle::SH_UnderlineShortcut, nullptr, widget); };
    QCOMPARE(hint(bar()), 0);
    const QImage atRest = bar()->grab().toImage();
    QTest::keyPress(m_window->windowHandle(), Qt::Key_Alt, Qt::AltModifier);
    QCoreApplication::processEvents();
    QVERIFY(letters());
    QCOMPARE(hint(bar()), 1);
    QVERIFY(bar()->grab().toImage() != atRest);  // the underlines
    QCOMPARE(QApplication::focusWidget(), m_window->textArea());
    QTest::keyRelease(m_window->windowHandle(), Qt::Key_Alt);
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), bar());
    QCOMPARE(chosen(), QString("File"));
    QVERIFY(menu() == nullptr);
    QVERIFY(letters());
    const QPoint inFile = bar()->actionGeometry(bar()->actions().first()).topLeft() + QPoint(4, 4);
    QCOMPARE(bar()->grab().toImage().pixelColor(inFile), bar()->palette().color(QPalette::Highlight));
    alt();
    QVERIFY(isInText());
    QCOMPARE(bar()->grab().toImage(), atRest);
    QCOMPARE(m_window->textArea()->send(SCI_GETSELECTIONSTART), 1);
    QCOMPARE(m_window->textArea()->send(SCI_GETSELECTIONEND), 3);
    QCOMPARE(m_window->documentTabs()->current()->bytes(), QByteArray("one\ntwo\nthree\n"));
}

void TestMenuKeys::theKeysOfTheMenuBar()
{
    alt();
    press(Qt::Key_Right);
    QCOMPARE(chosen(), QString("Edit"));
    press(Qt::Key_Left);
    press(Qt::Key_Left);  // round, to the last
    QCOMPARE(chosen(), QString("Help"));
    press(Qt::Key_Right);
    QCOMPARE(chosen(), QString("File"));
    for (const Qt::Key opens : {Qt::Key_Down, Qt::Key_Up, Qt::Key_Return, Qt::Key_V}) {
        press(opens);
        QVERIFY2(menu() != nullptr, qPrintable(QKeySequence(opens).toString()));
        QVERIFY(letters());
        QCOMPARE(menu()->title(), opens == Qt::Key_V ? QString("&View") : QString("&File"));
        press(Qt::Key_Escape);
        QVERIFY(menu() == nullptr);
    }
    press(Qt::Key_X);  // no menu has it
    QVERIFY(menu() == nullptr);
    QCOMPARE(QApplication::focusWidget(), bar());
}

void TestMenuKeys::escGoesBackStepByStep()
{
    alt();
    press(Qt::Key_Down);
    press(Qt::Key_Escape);
    QCOMPARE(chosen(), QString("File"));
    QVERIFY(letters());
    press(Qt::Key_Escape);
    QVERIFY(isInText());
}

void TestMenuKeys::altWithALetterOpensThatMenu()
{
    QWindow *window = m_window->windowHandle();
    QTest::keyPress(window, Qt::Key_Alt, Qt::AltModifier);
    QTest::keyClick(window, Qt::Key_F, Qt::AltModifier);
    QVERIFY(menu() != nullptr);
    QTest::keyRelease(menu()->windowHandle(), Qt::Key_Alt);
    QCoreApplication::processEvents();
    QVERIFY(menu() != nullptr);
    QCOMPARE(menu()->title(), QString("&File"));
    QVERIFY(letters());
    // Choosing an item goes back to the text.
    const int tabs = m_window->documentTabs()->count();
    press(Qt::Key_N);
    QCOMPARE(m_window->documentTabs()->count(), tabs + 1);
    QVERIFY(isInText());
}

void TestMenuKeys::altWhileAMenuIsOpenGoesBackToTheText()
{
    alt();
    press(Qt::Key_Down);
    QVERIFY(menu() != nullptr);
    alt();
    QVERIFY(isInText());
    // Opened with the mouse: without letters.
    QTest::mouseClick(m_window->windowHandle(), Qt::LeftButton, {}, bar()->mapTo(m_window.get(), bar()->actionGeometry(bar()->actions().first()).center()));
    QVERIFY(menu() != nullptr);
    QVERIFY(!letters());
    QCOMPARE(menu()->style()->styleHint(QStyle::SH_UnderlineShortcut, nullptr, menu()), 0);
    alt();
    QVERIFY(isInText());
}

void TestMenuKeys::movingTheMouseLeavesAltAlone()
{
    QWindow *window = m_window->windowHandle();
    QTest::keyPress(window, Qt::Key_Alt, Qt::AltModifier);
    QTest::mouseMove(window, QPoint(200, 200));
    QTest::mouseMove(window, QPoint(210, 205));
    QTest::keyRelease(window, Qt::Key_Alt);
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), bar());
    QCOMPARE(chosen(), QString("File"));
}

void TestMenuKeys::altUsedForSomethingElseStaysInTheText_data()
{
    QTest::addColumn<int>("use");
    QTest::newRow("an arrow") << 0;
    QTest::newRow("a shortcut") << 1;
    QTest::newRow("a click") << 2;
    QTest::newRow("the wheel") << 3;
    QTest::newRow("Shift") << 4;
}

void TestMenuKeys::altUsedForSomethingElseStaysInTheText()
{
    QFETCH(int, use);
    QWindow *window = m_window->windowHandle();
    QTest::keyPress(window, Qt::Key_Alt, Qt::AltModifier);
    QCoreApplication::processEvents();
    QVERIFY(letters());
    switch (use) {
    case 0:
        QTest::keyClick(window, Qt::Key_Home, Qt::AltModifier);
        break;
    case 1:
        QTest::keyClick(window, Qt::Key_S, Qt::AltModifier | Qt::MetaModifier);
        break;
    case 2:
        QTest::mouseClick(window, Qt::LeftButton, Qt::AltModifier, QPoint(300, 200));
        break;
    case 3: {
        QWheelEvent wheel(QPointF(10, 10), QPointF(10, 10), {}, QPoint(0, 120), Qt::NoButton, Qt::AltModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(m_window->textArea()->viewport(), &wheel);
        break;
    }
    default:
        QTest::keyPress(window, Qt::Key_Shift, Qt::AltModifier | Qt::ShiftModifier);
        QTest::keyRelease(window, Qt::Key_Shift, Qt::AltModifier);
    }
    QTest::keyRelease(window, Qt::Key_Alt);
    QCoreApplication::processEvents();
    QVERIFY(isInText());
}

void TestMenuKeys::columnSelectionStaysInTheText()
{
    QWindow *window = m_window->windowHandle();
    ScintillaEditBase *area = m_window->textArea();
    // With the keys.
    area->send(SCI_GOTOPOS, 0);
    QTest::keyPress(window, Qt::Key_Alt, Qt::AltModifier);
    QTest::keyClick(window, Qt::Key_Down, Qt::AltModifier | Qt::ShiftModifier);
    QTest::keyClick(window, Qt::Key_Right, Qt::AltModifier | Qt::ShiftModifier);
    QTest::keyRelease(window, Qt::Key_Alt);
    QCoreApplication::processEvents();
    QVERIFY(isInText());
    QVERIFY(area->send(SCI_SELECTIONISRECTANGLE) != 0);
    QCOMPARE(area->send(SCI_GETSELECTIONS), 2);
    // With the mouse.
    area->send(SCI_SETEMPTYSELECTION, 0);
    const auto place = [this, area](int position) {
        return area->viewport()->mapTo(m_window.get(), QPoint(static_cast<int>(area->send(SCI_POINTXFROMPOSITION, 0, position)) + 1,
                                                              static_cast<int>(area->send(SCI_POINTYFROMPOSITION, 0, position)) + 4));
    };
    QTest::keyPress(window, Qt::Key_Alt, Qt::AltModifier);
    QTest::mousePress(window, Qt::LeftButton, Qt::AltModifier, place(0));
    QTest::mouseMove(window, place(10));
    QTest::mouseRelease(window, Qt::LeftButton, Qt::AltModifier, place(10));
    QTest::keyRelease(window, Qt::Key_Alt);
    QCoreApplication::processEvents();
    QVERIFY(isInText());
    QVERIFY(area->send(SCI_SELECTIONISRECTANGLE) != 0);
    QCOMPARE(area->send(SCI_GETSELECTIONS), 3);
}

void TestMenuKeys::aClickEndsIt()
{
    alt();
    QTest::mouseClick(m_window->windowHandle(), Qt::LeftButton, {}, QPoint(300, 200));
    QCoreApplication::processEvents();
    QVERIFY(isInText());
    // Also while a menu is open.
    alt();
    press(Qt::Key_Down);
    QTest::mouseClick(menu()->windowHandle(), Qt::LeftButton, {}, QPoint(-5, 300));
    QCoreApplication::processEvents();
    QVERIFY(isInText());
}

void TestMenuKeys::anotherWindowEndsIt()
{
    alt();
    QWidget other;
    other.show();
    other.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&other));
    QVERIFY(!letters());
    other.close();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    QVERIFY(isInText());
    // Alt+Tab: the release of Alt goes to the other program.
    QTest::keyPress(m_window->windowHandle(), Qt::Key_Alt, Qt::AltModifier);
    QWidget another;
    another.show();
    another.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&another));
    another.close();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    QTest::keyRelease(m_window->windowHandle(), Qt::Key_Alt);
    QCoreApplication::processEvents();
    QVERIFY(isInText());
}

void TestMenuKeys::aShortcutRunsFromTheMenuBar()
{
    const int tabs = m_window->documentTabs()->count();
    alt();
    press(Qt::Key_N, Qt::ControlModifier);
    QCOMPARE(m_window->documentTabs()->count(), tabs + 1);
    QVERIFY(isInText());
    // A command of the text area too.
    m_window->textArea()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("one\n"));
    alt();
    press(Qt::Key_D, Qt::ControlModifier);
    QVERIFY(isInText());
    QCOMPARE(m_window->documentTabs()->current()->bytes(), QByteArray("one\none\n"));
}

void TestMenuKeys::f10DoesTheSameUnlessACommandHasIt()
{
    press(Qt::Key_F10);
    QCOMPARE(QApplication::focusWidget(), bar());
    QCOMPARE(chosen(), QString("File"));
    QVERIFY(letters());
    press(Qt::Key_F10);
    QVERIFY(isInText());
    chrono_text::KeyboardCommands &commands = m_window->keyboardCommands();
    const QList<QKeySequence> before = commands.keys("File/New");
    commands.setKeys({{"File/New", {QKeySequence(Qt::Key_F10)}}});
    const int tabs = m_window->documentTabs()->count();
    press(Qt::Key_F10);
    QCOMPARE(m_window->documentTabs()->count(), tabs + 1);
    QVERIFY(isInText());
    commands.setKeys({{"File/New", before}});
}

void TestMenuKeys::theLettersOfAWindowShowWithAltOnly()
{
    QWidget window;
    auto *rows = new QVBoxLayout(&window);
    auto *button = new QPushButton("&Button");
    auto *field = new QLineEdit;
    auto *label = new QLabel("&Field");
    label->setBuddy(field);
    auto *wrapping = new chrono_text::WrappingChoice<QCheckBox>;
    wrapping->setText("&Words that need more lines than one, because this window is narrow");
    auto *box = new QGroupBox("&Group");
    auto *tabs = new QTabBar;
    tabs->addTab("&Page");
    const QList<QWidget *> all{button, new QCheckBox("&Tick"), new QRadioButton("&Round"), wrapping, label, box, tabs};
    for (QWidget *each : all)
        rows->addWidget(each);
    rows->addWidget(field);
    window.setFixedWidth(260);
    window.show();
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    field->setFocus();
    const auto pictures = [&all] {
        QCoreApplication::processEvents();
        QList<QImage> seen;
        for (QWidget *each : all)
            seen.append(each->grab().toImage());
        return seen;
    };
    const QList<QImage> hidden = pictures();
    const auto isShown = [&] {
        const QList<QImage> now = pictures();
        int shown = 0;
        for (qsizetype each = 0; each < now.size(); ++each) {
            if (now[each].size() != hidden[each].size())
                return QString("a size changed");
            shown += now[each] != hidden[each] ? 1 : 0;
        }
        return QString::number(shown);
    };
    QTest::keyPress(window.windowHandle(), Qt::Key_Alt);
    QCOMPARE(isShown(), QString::number(all.size()));
    QVERIFY(!chrono_text::UnderlinedLetters::showIn(m_window.get()));  // in the window in use only
    QTest::keyRelease(window.windowHandle(), Qt::Key_Alt);
    QCOMPARE(isShown(), QString("0"));
    // Another window comes while Alt is held.
    QTest::keyPress(window.windowHandle(), Qt::Key_Alt);
    QCOMPARE(isShown(), QString::number(all.size()));
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    field->clearFocus();
    QVERIFY(!chrono_text::UnderlinedLetters::showIn(button));
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    field->setFocus();
    // The desktop kept the release for itself.
    QTest::keyPress(window.windowHandle(), Qt::Key_Alt);
    QVERIFY(chrono_text::UnderlinedLetters::showIn(button));
    QTest::mouseMove(window.windowHandle(), QPoint(20, 20));
    QCoreApplication::processEvents();
    QVERIFY(!chrono_text::UnderlinedLetters::showIn(button));
    // The letter works, also when nothing shows it.
    QSignalSpy clicked(button, &QPushButton::clicked);
    QTest::keyClick(window.windowHandle(), Qt::Key_B, Qt::AltModifier);
    QTRY_COMPARE(clicked.count(), 1);
    button->setFocus();
    QTest::keyClick(window.windowHandle(), Qt::Key_F, Qt::AltModifier);
    QVERIFY(field->hasFocus());
}

void TestMenuKeys::aLetterAloneAnswersAMessage()
{
    CDialogBox box("Title", "A question", CDialogBox::Type::Confirmation, {CDialogBox::Yes, CDialogBox::No}, m_window.get());
    box.show();
    QVERIFY(QTest::qWaitForWindowActive(&box));
    QPushButton *no = box.pushButton(CDialogBox::No);
    QVERIFY(no != nullptr && no->text().contains('&'));
    QCOMPARE(no->style()->styleHint(QStyle::SH_UnderlineShortcut, nullptr, no), 0);
    QTest::keyPress(box.windowHandle(), Qt::Key_Alt);
    QCOMPARE(no->style()->styleHint(QStyle::SH_UnderlineShortcut, nullptr, no), 1);
    QTest::keyRelease(box.windowHandle(), Qt::Key_Alt);
    QTest::keyClick(box.windowHandle(), no->shortcut()[0].key());
    QTRY_VERIFY(!box.isVisible());
    QVERIFY(box.clickedButton() == CDialogBox::No);
}

void TestMenuKeys::theMenuIsNamedHelpAndAboutKeepsItsKeys()
{
    QCOMPARE(bar()->actions().last()->text(), QString("Help"));
    QCOMPARE(m_window->actionFor(Command::About)->shortcut(), QKeySequence(Qt::Key_F1));
    // As 0.0.36 saved them.
    m_settings->setValue("keyboard-shortcuts/%3F%2FAbout", "F1 Ctrl+F1");
    startProgram();
    QCOMPARE(m_window->actionFor(Command::About)->shortcuts(), QList<QKeySequence>({QKeySequence(Qt::Key_F1), QKeySequence("Ctrl+F1")}));
    m_window->keyboardCommands().saveKeys();
    QVERIFY(m_settings->contains("keyboard-shortcuts/%3F%2FAbout"));
}

void TestMenuKeys::theTabInFrontHasItsOwnBackground_data()
{
    QTest::addColumn<int>("scale");
    QTest::newRow("50%") << 50;
    QTest::newRow("100%") << 100;
    QTest::newRow("200%") << 200;
}

void TestMenuKeys::theTabInFrontHasItsOwnBackground()
{
    QFETCH(int, scale);
    chrono_text::setProgramScale(scale);
    m_window->actionFor(Command::New)->trigger();
    auto *tabs = m_window->documentTabs()->tabBar();
    const auto colour = [tabs](int index) {
        QCoreApplication::processEvents();
        const QRect tab = tabs->tabRect(index);
        return tabs->grab().toImage().pixelColor(tab.left() + chrono_text::scaledSize(4), tab.center().y()).name().toUpper();
    };
    // The colours of the theme in use.
    const auto themes = [tabs](chrono_text::ColourRole role) { return chrono_text::coloursOf(tabs).colour(role).name().toUpper(); };
    for (const chrono_text::Theme theme : {chrono_text::Theme::Light, chrono_text::Theme::Dark}) {
        m_appearance->setTheme(theme);
        for (const int inFront : {0, 1}) {
            tabs->setCurrentIndex(inFront);
            QCOMPARE(colour(inFront), themes(chrono_text::ColourRole::SelectedTab));
            QCOMPARE(colour(1 - inFront), themes(chrono_text::ColourRole::Tab));
        }
        QVERIFY(themes(chrono_text::ColourRole::SelectedTab) != themes(chrono_text::ColourRole::Tab));
    }
}

void TestMenuKeys::theButtonsOfOpenTabsFollowTheScaling()
{
    m_window->actionFor(Command::New)->trigger();
    auto *tabs = m_window->documentTabs()->tabBar();
    chrono_text::TabSettings settings;
    settings.othersHaveButtons = true;
    m_window->documentTabs()->setSettings(settings);
    const auto size = [tabs](int index) { return tabs->tabButton(index, QTabBar::RightSide)->size(); };
    const QSize atFull = size(0);
    for (const int scale : {200, 50, 150, 100}) {
        m_appearance->setScale(scale);
        QCoreApplication::processEvents();
        // As in a tab opened at this scale, inside their own tab, and as the widget needs.
        m_window->actionFor(Command::New)->trigger();
        QCoreApplication::processEvents();
        for (int index = 0; index < tabs->count() - 1; ++index) {
            const QWidget *buttons = tabs->tabButton(index, QTabBar::RightSide);
            QCOMPARE(size(index), size(tabs->count() - 1));
            QCOMPARE(size(index), buttons->sizeHint());
            QVERIFY(tabs->tabRect(index).contains(buttons->geometry()));
        }
    }
    QCOMPARE(size(0), atFull);
}

QTEST_MAIN(TestMenuKeys)
#include "test_menu_keys.moc"
