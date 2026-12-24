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


#include "documents/encodings.h"
#include "documents/document_status_bar.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/languages.h"
#include "documents/recording_sign.h"
#include "documents/status_bar_menu.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QApplication>
#include <QContextMenuEvent>
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QSettings>
#include <QStatusBar>

#include <functional>

// --- Version ------------------------------------------------------------
// document_status_bar.cpp 1.3.176

// --- Version history ----------------------------------------------------
// v1.3.176: Its texts are translated
// v1.0.139: Localization is called Regional Formats
// v0.2.109: Says that a macro runs
// v0.2.106: Says that a macro is recorded
// v0.2.83: Documents with two text areas
// v0.2.81: setAllowed(), for the modes without it
// v0.2.69: A click on the position asks for Go to...
// v0.1.66: Import and Export
// v0.1.54: The status bar can be hidden; a message still shows
// v0.1.52: The short name of an encoding comes from encodings
// v0.1.49: The size follows once for many changes of the text
// v0.1.46: A menu of its sections, and what a click on one does
// v0.1.43: Its numbers follow the Localization settings; the column of a caret past the end of its line
// v0.0.41: Follows a change of language; the short form of the encoding
// v0.0.39: The sections never overlap; their short forms
// v0.0.16: The language's long name
// v0.0.15: Initial release

namespace chrono_text {

namespace {

using Sections = StatusBarSections;

constexpr Scintilla::sptr_t mostSelectionsWithLines = 99;

QString translated(const char *text)
{
    return QCoreApplication::translate("StatusBar", text);
}

// Tells the status bar when Insert switches the typing mode, which the text area does not report itself.
class InsertKeyWatcher : public QObject
{
public:
    InsertKeyWatcher(QObject *parent, std::function<void()> changed)
        : QObject(parent)
        , m_changed(std::move(changed))
    {
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::KeyRelease && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Insert)
            m_changed();
        return QObject::eventFilter(watched, event);
    }

private:
    std::function<void()> m_changed;
};

// A menu opens with the first click of a double click. The second one then belongs to neither the menu nor what lies beside
// it: it is taken away, or it would close the menu or choose something. Lives until the menu closes.
class SecondClick : public QObject
{
public:
    SecondClick(QMenu *menu, const QPoint &first)
        : QObject(menu)
        , m_first(first)
    {
        m_sinceFirst.start();
        menu->installEventFilter(this);
        connect(menu, &QMenu::aboutToHide, this, &QObject::deleteLater);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        const bool isPress = event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonDblClick;
        if (isPress) {
            const QPoint distance = static_cast<QMouseEvent *>(event)->globalPosition().toPoint() - m_first;
            m_isSecond = !m_sinceFirst.hasExpired(QApplication::doubleClickInterval())
                         && distance.manhattanLength() < QApplication::startDragDistance();
        }
        if (m_isSecond && (isPress || event->type() == QEvent::MouseButtonRelease))
            return true;
        return QObject::eventFilter(watched, event);
    }

private:
    QPoint m_first;
    QElapsedTimer m_sinceFirst;
    bool m_isSecond = false;
};

const QString shownKey = QStringLiteral("status-bar/show");

} // namespace

DocumentStatusBar::DocumentStatusBar(QStatusBar *statusBar, DocumentTabs *tabs, QSettings *settings)
    : QObject(statusBar)
    , m_tabs(tabs)
    , m_sections(new StatusBarSections(statusBar))
    , m_boxes(new StatusBarMenu(m_sections, settings))
    , m_recording(new RecordingSign)
    , m_statusBar(statusBar)
    , m_settings(settings)
{
    if (m_settings != nullptr)
        setShown(isKeptShown(*m_settings));
    connect(m_statusBar, &QStatusBar::messageChanged, this, [this](const QString &message) { m_statusBar->setVisible(isWanted() || !message.isEmpty()); });
    statusBar->installEventFilter(this);
    connect(m_sections, &StatusBarSections::clicked, this, &DocumentStatusBar::sectionClicked);
    statusBar->addWidget(m_sections, 1);
    statusBar->addPermanentWidget(m_recording);
    m_recording->hide();
    connect(m_recording, &RecordingSign::clicked, this, &DocumentStatusBar::stopAsked);
    m_sections->installEventFilter(this);
    connect(m_tabs, &DocumentTabs::currentChanged, this, &DocumentStatusBar::follow);
    connect(m_tabs, &DocumentTabs::documentChanged, this, [this](Document *document) {
        if (document == m_document) {
            showLanguage();
            showEncoding();
            showLineEnding();
        }
    });
    follow(m_tabs->current());
}

void DocumentStatusBar::setShown(bool isShown)
{
    m_isShown = isShown;
    m_statusBar->setVisible(isWanted() || !m_statusBar->currentMessage().isEmpty());
}

void DocumentStatusBar::setRecording(bool isRecording)
{
    m_isRecording = isRecording;
    showSign();
}

void DocumentStatusBar::setRunning(bool isRunning)
{
    m_isRunning = isRunning;
    showSign();
}

void DocumentStatusBar::showSign()
{
    m_recording->setRunning(m_isRunning);
    m_recording->setVisible(m_isRecording || m_isRunning);
    setShown(m_isShown);
}

void DocumentStatusBar::setAllowed(bool isAllowed)
{
    m_isAllowed = isAllowed;
    setShown(m_isShown);
}

void DocumentStatusBar::keepShown()
{
    if (m_settings != nullptr)
        writeShown(*m_settings);
}

void DocumentStatusBar::writeShown(QSettings &settings) const
{
    settings.setValue(shownKey, m_isShown);
}

bool DocumentStatusBar::isKeptShown(const QSettings &settings)
{
    return settings.value(shownKey, true).toBool();
}

bool DocumentStatusBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_sections && event->type() == QEvent::LanguageChange && m_document != nullptr)
        showAll();
    // Anywhere on the bar: what a section doesn't take comes here.
    if (watched == parent() && event->type() == QEvent::ContextMenu) {
        m_boxes->popup(static_cast<QContextMenuEvent *>(event)->globalPos());
        return true;
    }
    return QObject::eventFilter(watched, event);
}

void DocumentStatusBar::setRegionalFormats(const CRegionalFormats &regionalFormats)
{
    if (regionalFormats == m_regionalFormats)
        return;
    m_regionalFormats = regionalFormats;
    if (m_document != nullptr)
        showAll();
}

QString DocumentStatusBar::number(qint64 value) const
{
    return m_regionalFormats.number(static_cast<double>(value), 0);
}

QStringList DocumentStatusBar::fieldTexts() const
{
    QStringList texts;
    for (int section = 0; section < Sections::sectionCount; ++section)
        texts.append(m_sections->fullText(static_cast<Sections::Section>(section)));
    return texts;
}

void DocumentStatusBar::showLanguage()
{
    if (m_document != nullptr)
        m_sections->setText(Sections::Language, languages::longName(m_document->language()));
}

void DocumentStatusBar::follow(Document *document)
{
    if (m_area != nullptr)
        disconnect(m_area, nullptr, this, nullptr);
    m_document = document;
    m_area = document == nullptr ? nullptr : document->textArea();
    if (document == nullptr)
        return;
    ScintillaEditBase *area = document->textArea();
    // Once before each painting, however many changes came before it: Replace All and its Undo can make a hundred thousand.
    connect(area, &ScintillaEditBase::updateUi, this, [this] {
        showSize();
        showPosition();
        showTypingMode();
    });
    if (!area->property("insertWatched").toBool()) {
        area->setProperty("insertWatched", true);
        area->installEventFilter(new InsertKeyWatcher(area, [this, area] {
            if (m_document != nullptr && m_document->textArea() == area)
                showTypingMode();
        }));
    }
    showAll();
}

void DocumentStatusBar::showAll()
{
    showLanguage();
    showSize();
    showPosition();
    showLineEnding();
    showEncoding();
    showTypingMode();
    m_sections->startAfresh();
}

void DocumentStatusBar::showSize()
{
    if (m_document == nullptr)
        return;
    ScintillaEditBase *area = m_document->textArea();
    // The length is the number of bytes of the text as UTF-8, which is how the text area holds it.
    const QString length = number(area->send(SCI_GETLENGTH));
    const QString lines = number(area->send(SCI_GETLINECOUNT));
    m_sections->setText(Sections::Size, translated(QT_TRANSLATE_NOOP("StatusBar", "length: %1    lines: %2")).arg(length, lines),
                        length + QStringLiteral(" / ") + lines);
}

void DocumentStatusBar::showPosition()
{
    if (m_document == nullptr)
        return;
    ScintillaEditBase *area = m_document->textArea();
    const auto caret = area->send(SCI_GETCURRENTPOS);
    const auto line = area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(caret));
    // A tab counts as the columns it takes; a caret past the end of its line stands in the column it is in.
    const auto main = static_cast<Scintilla::uptr_t>(area->send(SCI_GETMAINSELECTION));
    const auto pastEnd = area->send(SCI_SELECTIONISRECTANGLE) != 0 ? 0 : area->send(SCI_GETSELECTIONNCARETVIRTUALSPACE, main);
    const auto column = area->send(SCI_GETCOLUMN, static_cast<Scintilla::uptr_t>(caret)) + pastEnd;
    const QString place = translated(QT_TRANSLATE_NOOP("StatusBar", "Ln: %1    Col: %2    ")).arg(number(line + 1), number(column + 1));
    const auto selections = area->send(SCI_GETSELECTIONS);
    auto charactersOf = [area](Scintilla::sptr_t index) {
        return area->send(SCI_COUNTCHARACTERS, static_cast<Scintilla::uptr_t>(area->send(SCI_GETSELECTIONNSTART, static_cast<Scintilla::uptr_t>(index))),
                          area->send(SCI_GETSELECTIONNEND, static_cast<Scintilla::uptr_t>(index)));
    };
    auto linesOf = [area](Scintilla::sptr_t index) {
        const auto start = area->send(SCI_GETSELECTIONNSTART, static_cast<Scintilla::uptr_t>(index));
        const auto end = area->send(SCI_GETSELECTIONNEND, static_cast<Scintilla::uptr_t>(index));
        if (start == end)
            return Scintilla::sptr_t(0);
        return area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(end))
               - area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(start)) + 1;
    };
    // The short forms leave the words out; the numbers and the signs stay.
    const QString briefPlace = number(line + 1) + QStringLiteral(" : ") + number(column + 1) + QStringLiteral(" : ");
    QString selection;
    QString briefSelection;
    if (area->send(SCI_SELECTIONISRECTANGLE) != 0) {
        // Rows of the column selection: "=" when every row has as many characters, else "->".
        const auto firstRow = charactersOf(0);
        Scintilla::sptr_t total = 0;
        Scintilla::sptr_t widest = 0;
        bool even = true;
        for (Scintilla::sptr_t index = 0; index < selections; ++index) {
            const auto characters = charactersOf(index);
            even = even && characters == firstRow;
            total += characters;
            widest = qMax(widest, characters);
        }
        const QString sum = (even ? QStringLiteral(" = ") : QStringLiteral(" -> ")) + number(total);
        selection = translated(QT_TRANSLATE_NOOP("StatusBar", "Sel: %1x%2")).arg(number(selections), number(widest)) + sum;
        briefSelection = number(selections) + QLatin1Char('x') + number(widest) + sum;
    } else if (selections > 1) {
        Scintilla::sptr_t characters = 0;
        Scintilla::sptr_t lines = 0;
        for (Scintilla::sptr_t index = 0; index < selections; ++index) {
            characters += charactersOf(index);
            lines += linesOf(index);
        }
        const QString linesText = selections > mostSelectionsWithLines ? QStringLiteral("...") : number(lines);
        selection = translated(QT_TRANSLATE_NOOP("StatusBar", "Sel %1 : %2 | %3")).arg(number(selections), number(characters), linesText);
        briefSelection = number(selections) + QStringLiteral(" : ") + number(characters) + QStringLiteral(" | ") + linesText;
    } else if (area->send(SCI_GETSELECTIONEMPTY) == 0) {
        const QString characters = number(charactersOf(0));
        const QString lines = number(linesOf(0));
        selection = translated(QT_TRANSLATE_NOOP("StatusBar", "Sel: %1 | %2")).arg(characters, lines);
        briefSelection = characters + QStringLiteral(" | ") + lines;
    } else {
        briefSelection = number(caret + 1);
        selection = translated(QT_TRANSLATE_NOOP("StatusBar", "Pos: %1")).arg(briefSelection);
    }
    m_sections->setText(Sections::Position, place + selection, briefPlace + briefSelection);
}

void DocumentStatusBar::showLineEnding()
{
    if (m_document == nullptr)
        return;
    switch (m_document->lineEnding()) {
    case SC_EOL_CRLF:
        m_sections->setText(Sections::LineEnding, translated(QT_TRANSLATE_NOOP("StatusBar", "Windows (CR LF)")), QStringLiteral("CR LF"));
        break;
    case SC_EOL_CR:
        m_sections->setText(Sections::LineEnding, translated(QT_TRANSLATE_NOOP("StatusBar", "Macintosh (CR)")), QStringLiteral("CR"));
        break;
    default:
        m_sections->setText(Sections::LineEnding, translated(QT_TRANSLATE_NOOP("StatusBar", "Unix (LF)")), QStringLiteral("LF"));
        break;
    }
}

void DocumentStatusBar::showEncoding()
{
    if (m_document == nullptr)
        return;
    const QString name = m_document->encoding();
    m_sections->setText(Sections::Encoding, name, encodings::shortName(name));
}

void DocumentStatusBar::showTypingMode()
{
    if (m_document == nullptr)
        return;
    const bool isOver = m_document->textArea()->send(SCI_GETOVERTYPE) != 0;
    m_sections->setText(Sections::TypingMode, isOver ? translated(QT_TRANSLATE_NOOP("StatusBar", "OVR")) : translated(QT_TRANSLATE_NOOP("StatusBar", "INS")));
    m_sections->setHelp(Sections::TypingMode,
                        isOver ? translated(QT_TRANSLATE_NOOP("StatusBar", "Overtype: typing replaces the text behind it. Click or press Insert to change."))
                               : translated(QT_TRANSLATE_NOOP("StatusBar", "Insert: typing moves the text behind it. Click or press Insert to change.")));
}

void DocumentStatusBar::sectionClicked(Sections::Section section, const QPoint &globalPosition)
{
    if (section == Sections::TypingMode && m_document != nullptr) {
        ScintillaEditBase *area = m_document->textArea();
        area->send(SCI_SETOVERTYPE, area->send(SCI_GETOVERTYPE) == 0 ? 1 : 0);
        showTypingMode();
    } else if (section == Sections::Position) {
        emit goToAsked();
    } else if (QMenu *menu = m_menus[section]; menu != nullptr) {
        new SecondClick(menu, globalPosition);
        menu->popup(globalPosition);
    }
}

} // namespace chrono_text
