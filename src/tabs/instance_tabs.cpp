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

#include "tabs/instance_tabs.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono/drag_and_drop/drop_answer.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "documents/session_store.h"
#include "single_instance.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QCursor>
#include <QDrag>
#include <QDropEvent>
#include <QFileInfo>
#include <QJsonObject>
#include <QKeyEvent>
#include <QMimeData>
#include <QPointer>
#include <QProcess>
#include <QTimer>
#include <QWidget>
#include <QWindow>

#include <algorithm>

// --- Version ------------------------------------------------------------
// instance_tabs.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.174: Windows are placed by the program on Windows too
// v1.2.160: Files with clear names and places
// v1.2.156: One refusal of a drop, which the other window learns of (decisions 230 and 584); our own modal in place of Qt's
// v0.3.128: Unsaved and new tabs go too, through a copy
// v0.3.127: Initial release

namespace chrono_text {

namespace {

// Wayland leaves the place of a window to the desktop.
bool canPlaceWindows()
{
    return QGuiApplication::platformName() == QLatin1String("xcb") || QGuiApplication::platformName() == QLatin1String("windows");
}

bool startProcess(const QStringList &arguments)
{
    letOtherComeForward();
    return QProcess::startDetached(QCoreApplication::applicationFilePath(), arguments);
}

// Sees Escape during a drag, before the drag itself takes the key: the button is still down for Qt after a drop too.
class EscapeWatch : public QObject
{
public:
    bool isPressed = false;
    bool eventFilter(QObject *, QEvent *event) override
    {
        if (event->type() == QEvent::KeyPress && static_cast<const QKeyEvent *>(event)->key() == Qt::Key_Escape)
            isPressed = true;
        return false;
    }
};

InstanceTabs::DragEnd runDrag(QDrag *drag)
{
    EscapeWatch escape;
    // The filter installed last sees the events first, and the drag installs its own when it starts: this one goes in once the drag's
    // loop runs. The timer goes with the watch when the drag ends at once.
    QTimer::singleShot(0, &escape, [&escape] { qApp->installEventFilter(&escape); });
    InstanceTabs::DragEnd end;
    end.action = drag->exec(Qt::MoveAction | Qt::CopyAction | CDropSender::refusal, Qt::MoveAction);
    qApp->removeEventFilter(&escape);
    end.place = QCursor::pos();
    end.isCtrlHeld = QGuiApplication::queryKeyboardModifiers().testFlag(Qt::ControlModifier);
    end.isCancelled = end.action == Qt::IgnoreAction && escape.isPressed;
    return end;
}

} // namespace

InstanceTabs::InstanceTabs(const Parts &parts, const std::map<Command, QAction *> &actions)
    : QObject(parts.window)
    , m_parts(parts)
    , m_actions(actions)
    , m_starter(startProcess)
    , m_dragger(runDrag)
{
    m_parts.window->setAcceptDrops(true);
    qApp->installEventFilter(this);  // as the drops of files: before the text areas, the fields and the lists
    m_parts.tabs->setMayLeave([this](const Document *document) { return canLeave(document); });
    connect(m_parts.tabs, &DocumentTabs::draggedOut, this, &InstanceTabs::drag);
    connect(m_parts.tabs, &DocumentTabs::currentChanged, this, &InstanceTabs::showUsable);
    connect(m_parts.tabs, &DocumentTabs::documentChanged, this, &InstanceTabs::showUsable);
    showUsable();
}

// The 2: since 1.2.156 the window that takes a tab says so. An older window that is still open after an update knows neither name and
// leaves the tab alone, where it would take it without a word.
QString InstanceTabs::mimeType()
{
    return QStringLiteral("application/x-chrono-text-tab-2");
}

QString InstanceTabs::movedMimeType()
{
    return QStringLiteral("application/x-chrono-text-moved-tab-2");
}

QString InstanceTabs::movedOption()
{
    return QStringLiteral("-movedTab=");
}

namespace {

// Its text goes with a copy: a file's path would bring only what is saved.
bool needsCopy(const Document *document)
{
    return document->isNew() || document->isUnsaved();
}

} // namespace

bool InstanceTabs::canLeave(const Document *document) const
{
    return document != nullptr && !document->isTemporary() && (!needsCopy(document) || (m_parts.copiesFolder && !m_parts.copiesFolder().isEmpty()));
}

std::optional<QString> InstanceTabs::handOver(Document *document, int area)
{
    if (!needsCopy(document))
        return QString();
    const QString list = SessionStore::handOver(m_parts.tabs, document, area, m_parts.copiesFolder());
    if (list.isEmpty()) {
        tellNotStarted();  // nothing went: the tab stays
        return std::nullopt;
    }
    return list;
}

void InstanceTabs::forget(const QString &list) const
{
    if (!list.isEmpty())
        SessionStore::forgetHandedOver(list, m_parts.copiesFolder());
}

void InstanceTabs::showUsable()
{
    const bool canGo = canLeave(m_parts.tabs->current());
    for (const Command command : {Command::MoveToNewInstance, Command::OpenInNewInstance}) {
        if (const auto found = m_actions.find(command); found != m_actions.end())
            found->second->setEnabled(canGo);
    }
}

bool InstanceTabs::run(Command command)
{
    if (command != Command::MoveToNewInstance && command != Command::OpenInNewInstance)
        return false;
    Document *document = m_parts.tabs->current();
    if (!canLeave(document))
        return true;
    const int area = m_parts.tabs->areaInUse();
    const std::optional<QString> list = handOver(document, area);
    if (!list.has_value())
        return true;
    if (!startNew(list->isEmpty() ? document->path() : movedOption() + *list, std::nullopt))
        forget(*list);
    else if (command == Command::MoveToNewInstance)
        remove(document, area);
    return true;
}

void InstanceTabs::drag(Document *document, int area)
{
    const std::optional<QString> handed = handOver(document, area);
    if (!handed.has_value())
        return;
    const QString list = *handed;
    auto *data = new QMimeData;
    // Only a Chrono Text that knows the copies takes a tab with unsaved changes: an older one would open the saved file.
    if (list.isEmpty())
        data->setData(mimeType(), document->path().toUtf8());
    else
        data->setData(movedMimeType(), list.toUtf8());
    const QPointer<QDrag> drag = new QDrag(m_parts.window);
    drag->setMimeData(data);
    letOtherComeForward();
    CDropSender sender;  // the window that takes the tab, or refuses it, tells this one
    sender.attach(drag);
    m_isDroppedHome = false;
    // Qt deletes the drag once the other program has had its data: on X11 that is after exec has returned.
    const DragEnd end = m_dragger(drag);
    if (end.isCancelled || m_isDroppedHome) {
        forget(list);
        return;
    }
    const CDropSender::Result result = sender.result();
    // Let go on its own title bar or frame, which take no drop: as on the window itself. Wayland doesn't say where on the screen it was.
    const bool isOnFrame = result == CDropSender::Result::Nobody && canPlaceWindows()
        && m_parts.window->frameGeometry().contains(end.place);
    // Refused, whatever the reason: the tab stays, and its copy goes.
    if (result == CDropSender::Result::Refused || isOnFrame) {
        forget(list);
        return;
    }
    // Once the tab bar is done with the mouse; the tab can be gone by then. The window or the instance that takes the copy
    // removes it.
    const QPointer<Document> dragged = document;
    const QString argument = list.isEmpty() ? document->path() : movedOption() + list;
    const bool isTaken = result == CDropSender::Result::Taken;
    // What another program reports doesn't count: there only the key tells whether it is a copy.
    const bool stays = isTaken ? end.action == Qt::CopyAction || (end.action != Qt::MoveAction && end.isCtrlHeld) : end.isCtrlHeld;
    QTimer::singleShot(0, this, [this, dragged, area, end, argument, list, isTaken, stays] {
        if (!isTaken && !startNew(argument, end.place))
            forget(list);
        else if (!stays && dragged != nullptr)
            remove(dragged, area);
    });
}

bool InstanceTabs::startNew(const QString &argument, const std::optional<QPoint> &place)
{
    QStringList arguments{QStringLiteral("-multiInst")};
    // Where the desktop lets a program choose where its window opens.
    if (place.has_value() && canPlaceWindows())
        arguments << QStringLiteral("-position=%1,%2").arg(place->x()).arg(place->y());
    arguments << argument;
    if (m_starter(arguments))
        return true;
    tellNotStarted();
    return false;
}

void InstanceTabs::tellNotStarted()
{
    Question question;
    question.kind = Question::Kind::Error;
    question.title = QStringLiteral("Chrono Text");
    question.text = tr("A new instance of Chrono Text can't be started.");
    m_parts.files->askQuestion(question);
}

void InstanceTabs::remove(Document *document, int area)
{
    const bool isLast = m_parts.tabs->count() == 1 && !m_parts.tabs->isCloned(document);
    // Its text is in the other instance now: there is nothing to ask.
    if (!m_parts.tabs->isCloned(document) && needsCopy(document))
        m_parts.files->closeMoved(document);
    else if (!m_parts.files->closeTabs({{document, area}}))
        return;
    if (!isLast)
        return;
    // After the closing of the last tab has had its own effect: it can end the program already.
    QTimer::singleShot(0, this, [this] {
        if (m_parts.window->isVisible())
            m_parts.leave();
    });
}

namespace {

// The window that a drag is over. Qt tells the window itself first, and nothing inside it when nothing there takes drops.
const QWidget *windowUnder(const QObject *watched)
{
    if (const auto *widget = qobject_cast<const QWidget *>(watched))
        return widget->window();
    const QWidgetList all = QApplication::topLevelWidgets();
    const auto found = std::find_if(all.begin(), all.end(), [watched](const QWidget *each) { return static_cast<const QObject *>(each->windowHandle()) == watched; });
    return found == all.end() ? nullptr : *found;
}

bool wasOpenedFrom(const QWidget *window, const QWidget *main)
{
    const QWidget *each = window == nullptr ? nullptr : window->parentWidget();
    while (each != nullptr && each != main)
        each = each->parentWidget();
    return each != nullptr;
}

} // namespace

bool InstanceTabs::eventFilter(QObject *watched, QEvent *event)
{
    const bool isLeaving = event->type() == QEvent::DragLeave;
    if (event->type() != QEvent::DragEnter && event->type() != QEvent::DragMove && event->type() != QEvent::Drop && !isLeaving)
        return false;
    // Settings, Find and the other windows of the program take no tab: refused, so that no new instance starts.
    if (const QWidget *under = windowUnder(watched); wasOpenedFrom(under, m_parts.window)) {
        if (isLeaving) {
            chrono::drop_answer::left();
            return false;
        }
        auto *over = static_cast<QDropEvent *>(event);
        if (over->mimeData() == nullptr || (!over->mimeData()->hasFormat(mimeType()) && !over->mimeData()->hasFormat(movedMimeType())))
            return false;
        if (event->type() == QEvent::DragEnter)
            chrono::drop_answer::noticed(over->mimeData());
        chrono::drop_answer::refuse(over);
        return true;
    }
    const auto *widget = qobject_cast<const QWidget *>(watched);
    if (widget == nullptr || widget->window() != m_parts.window)
        return false;
    if (isLeaving) {
        chrono::drop_answer::left();
        return false;
    }
    auto *drop = static_cast<QDropEvent *>(event);
    if (drop->mimeData() == nullptr || (!drop->mimeData()->hasFormat(mimeType()) && !drop->mimeData()->hasFormat(movedMimeType())))
        return false;
    // Its own window takes it back, and nothing changes.
    const auto *source = qobject_cast<const QWidget *>(drop->source());
    if (source != nullptr && source->window() == m_parts.window) {
        drop->acceptProposedAction();
        if (event->type() == QEvent::Drop)
            m_isDroppedHome = true;
        return true;
    }
    if (event->type() == QEvent::DragEnter)
        chrono::drop_answer::noticed(drop->mimeData());
    const QString path = QString::fromUtf8(drop->mimeData()->data(mimeType()));
    const QString list = QString::fromUtf8(drop->mimeData()->data(movedMimeType()));
    if ((path.isEmpty() && list.isEmpty()) || CWindowBlocker::current() != nullptr) {
        chrono::drop_answer::refuse(drop);
        return true;
    }
    // A copy this window can't read is refused from the start.
    std::optional<SessionStore::HandedOver> handed;
    if (!list.isEmpty() && (event->type() == QEvent::DragEnter || event->type() == QEvent::Drop)) {
        handed = SessionStore::readHandedOver(list, m_parts.copiesFolder ? m_parts.copiesFolder() : QString());
        if (!handed.has_value()) {
            chrono::drop_answer::refuse(drop);
            return true;
        }
    }
    if (handed.has_value() && event->type() == QEvent::Drop) {
        // Refused: the tab stays in its own window, with its text; that window removes the copy.
        if (!mayCome(handed->tab)) {
            chrono::drop_answer::refuse(drop);
            const QString file = handed->tab.value(QStringLiteral("path")).toString();
            QTimer::singleShot(0, this, [this, file] { tellOpenWithChanges(file); });
            return true;
        }
    }
    // Ctrl: a copy; else the tab moves here. Not by what Qt proposes: between two programs on Wayland that is always a copy. There the
    // desktop itself makes it one while Ctrl is held, and tells the window that the tab comes from.
    const bool isCopy = drop->modifiers().testFlag(Qt::ControlModifier);
    drop->setDropAction(isCopy || !drop->possibleActions().testFlag(Qt::MoveAction) ? Qt::CopyAction : Qt::MoveAction);
    drop->accept();
    if (event->type() != QEvent::Drop)
        return true;
    const int area = m_parts.tabs->areaAt(widget->mapToGlobal(drop->position().toPoint()));
    const auto keep = [this, path, list, area, handed] {
        m_parts.window->activateWindow();
        if (area >= 0)
            m_parts.tabs->useArea(area);
        if (handed.has_value()) {
            take(handed->tab, handed->text);
            forget(list);
        } else {
            m_parts.files->openPaths({path});
        }
    };
    // Only once the other window knows it: so the tab is never lost and never in two windows.
    const QPointer<InstanceTabs> here = this;
    chrono::drop_answer::take(drop, [here, keep] {
        if (here != nullptr)
            QTimer::singleShot(0, here, keep);
    });
    return true;
}

bool InstanceTabs::mayCome(const QJsonObject &tab) const
{
    const QString path = tab.value(QStringLiteral("path")).toString();
    const Document *open = path.isEmpty() ? nullptr : m_parts.files->openDocument(path);
    return open == nullptr || !open->isUnsaved();
}

void InstanceTabs::tellOpenWithChanges(const QString &path)
{
    Question question;
    question.kind = Question::Kind::Warning;
    question.title = QStringLiteral("Chrono Text");
    question.text = tr("%1 is open here with changes of its own.").arg(QFileInfo(path).fileName());
    m_parts.files->askQuestion(question);
}

void InstanceTabs::take(const QJsonObject &tab, const QByteArray &text)
{
    m_parts.files->showArrived(SessionStore::takeOver(m_parts.tabs, {tab, text}, m_parts.files->settings()));
}

void InstanceTabs::takeMoved(const QString &list)
{
    const QString folder = m_parts.copiesFolder ? m_parts.copiesFolder() : QString();
    const std::optional<SessionStore::HandedOver> handed = SessionStore::readHandedOver(list, folder);
    if (!handed.has_value())
        return;  // the copy stays in the folder of the copies
    if (!mayCome(handed->tab)) {
        tellOpenWithChanges(handed->tab.value(QStringLiteral("path")).toString());
        return;  // the copy stays: the tab left its own window already
    }
    take(handed->tab, handed->text);
    SessionStore::forgetHandedOver(list, folder);
}

} // namespace chrono_text
