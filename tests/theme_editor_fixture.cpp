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
#include "chrono/dialog/c_window_blocker.h"
#include "theme_editor_fixture.h"

// --- Version ------------------------------------------------------------
// theme_editor_fixture.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.172: Also runs on Windows
// v1.2.156: A theme file is compared without the version of the program that wrote it
// v1.2.155: A color whose box is off is ticked before another one is chosen
// v0.2.103: Initial release (before this version in test_theme_editor.cpp)

void ThemeEditorFixture::setUpProgram()
{
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void ThemeEditorFixture::start()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useConfigFolder(m_folder->path());
    QVERIFY(QDir().mkpath(folder() + "themes"));
    m_settings = std::make_unique<QSettings>(folder() + "settings.conf", QSettings::IniFormat);
    open();
}

void ThemeEditorFixture::open()
{
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->documentTabs()->current()->setTextFromFile("int a; // b\n");
    m_window->documentTabs()->current()->setLanguage("cpp");
    m_window->show();
    m_preferences->openThemeEditor();
}

void ThemeEditorFixture::finish()
{
    if (m_preferences == nullptr)
        return;  // a skipped test
    if (window() != nullptr)
        window()->closeWithoutAsking();
    if (m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    m_folder.reset();
}

QByteArray ThemeEditorFixture::read(const QString &file) const
{
    QFile input(file);
    return input.open(QIODevice::ReadOnly) ? input.readAll() : QByteArray("none");
}

void ThemeEditorFixture::write(const QString &file, const QByteArray &bytes) const
{
    QFile output(file);
    QVERIFY(output.open(QIODevice::WriteOnly));
    output.write(bytes);
}

QString ThemeEditorFixture::withoutVersion(const QByteArray &theme)
{
    static const QRegularExpression version(QStringLiteral(R"("version": "[\d.]+",)"));
    return QString::fromUtf8(theme).remove(version);
}

void ThemeEditorFixture::choose(const QString &part) const
{
    QComboBox *parts = page()->partList();
    const int item = parts->findText(part, Qt::MatchExactly | Qt::MatchCaseSensitive);
    QVERIFY2(item >= 0, qPrintable(part));
    parts->setCurrentIndex(item);
    emit parts->activated(item);
}

void ThemeEditorFixture::edit(const QString &theme) const
{
    const int index = window()->themeList()->findData(theme);
    QVERIFY(index >= 0);
    window()->themeList()->setCurrentIndex(index);
    emit window()->themeList()->activated(index);
}

void ThemeEditorFixture::press(const QPoint &place) const
{
    QTest::mouseClick(page()->sample()->textArea()->viewport(), Qt::LeftButton, {}, place);
}

QPoint ThemeEditorFixture::placeOf(const QByteArray &word) const
{
    ScintillaEditBase *sample = page()->sample()->textArea();
    QByteArray text(static_cast<qsizetype>(sample->send(SCI_GETLENGTH)) + 1, '\0');
    sample->send(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.data()));
    const auto first = text.indexOf(word);
    const auto x = [sample](qsizetype position) { return static_cast<int>(sample->send(SCI_POINTXFROMPOSITION, 0, position)); };
    const auto y = static_cast<int>(sample->send(SCI_POINTYFROMPOSITION, 0, first));
    return first < 0 ? QPoint(-1, -1) : QPoint((x(first) + x(first + word.size())) / 2, y + static_cast<int>(sample->send(SCI_TEXTHEIGHT, 0)) / 2);
}

void ThemeEditorFixture::choosesFiles(const QStringList &imports, const QString &exported) const
{
    window()->setFileDialogs({[imports](QWidget *, const QString &, ColorChoices &) { return imports; }, [exported](QWidget *, const QString &) { return exported; }});
}

QString ThemeEditorFixture::name(const QString &typed, const std::function<void()> &action, bool isCopy) const
{
    QString sentence;
    QTimer::singleShot(0, window(), [&] {
        auto *ask = qobject_cast<ThemeNameDialog *>(CWindowBlocker::current());
        QVERIFY(ask != nullptr);
        ask->field()->setText(typed);
        if (isCopy)
            ask->copyChoice()->click();
        ask->okButton()->click();
        sentence = ask->isVisible() ? ask->problem()->text() : QString();
        if (ask->isVisible())
            ask->reject();
    });
    action();
    return sentence;
}

void ThemeEditorFixture::reopen()
{
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_preferences->openThemeEditor();
}

void ThemeEditorFixture::choose(ColorChoice *choice, const QColor &color) const
{
    if (!choice->isOn())
        choice->box()->click();
    QTimer::singleShot(0, choice, [color] {
        auto *dialog = qobject_cast<QColorDialog *>(CWindowBlocker::current());
        QVERIFY(dialog != nullptr);
        dialog->setCurrentColor(color);
        dialog->accept();
    });
    choice->button()->click();
}

QString ThemeEditorFixture::answer(const QString &button, const std::function<void()> &action) const
{
    QString text;
    QTimer::singleShot(0, this, [&] {
        QWidget *message = CWindowBlocker::current();
        QVERIFY(message != nullptr);
        for (const QLabel *label : message->findChildren<QLabel *>())
            text += label->text() + '\n';
        for (QPushButton *each : message->findChildren<QPushButton *>()) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        QFAIL("no such button");
    });
    action();
    return text;
}
