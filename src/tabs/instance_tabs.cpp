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

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QCursor>
#include <QDrag>
#include <QDropEvent>
#include <QKeyEvent>
#include <QMimeData>
#include <QPointer>
#include <QProcess>
#include <QTimer>
#include <QWidget>

// --- Version ------------------------------------------------------------
// instance_tabs.cpp 0.3.127

// --- Version history ----------------------------------------------------
// v0.3.127: Initial release

namespace chrono_text {

namespace {

bool startProcess(const QStringList &arguments)
{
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
    end.action = drag->exec(Qt::MoveAction | Qt::CopyAction, Qt::MoveAction);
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
    m_parts.tabs->setMayLeave(&InstanceTabs::canLeave);
    connect(m_parts.tabs, &DocumentTabs::draggedOut, this, &InstanceTabs::drag);
    connect(m_parts.tabs, &DocumentTabs::currentChanged, this, &InstanceTabs::showUsable);
    connect(m_parts.tabs, &DocumentTabs::documentChanged, this, &InstanceTabs::showUsable);
    showUsable();
}

QString InstanceTabs::mimeType()
{
    return QStringLiteral("application/x-chrono-text-tab");
}

bool InstanceTabs::canLeave(const Document *document)
{
    return document != nullptr && !document->isNew() && !document->isUnsaved();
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
    if (startNew(document->path(), std::nullopt) && command == Command::MoveToNewInstance)
        remove(document, m_parts.tabs->areaInUse());
    return true;
}

void InstanceTabs::drag(Document *document, int area)
{
    auto *data = new QMimeData;
    data->setData(mimeType(), document->path().toUtf8());
    const QPointer<QDrag> drag = new QDrag(m_parts.window);
    drag->setMimeData(data);
    m_isDroppedHome = false;
    const DragEnd end = m_dragger(drag);
    if (drag != nullptr)
        drag->deleteLater();
    if (end.isCancelled || m_isDroppedHome)
        return;
    // Let go on its own title bar or frame, which take no drop: as on the window itself. Only X11 knows where on the screen it was.
    if (end.action == Qt::IgnoreAction && QGuiApplication::platformName() == QLatin1String("xcb") && m_parts.window->frameGeometry().contains(end.place))
        return;
    // Once the tab bar is done with the mouse; the tab can be gone by then.
    const QPointer<Document> dragged = document;
    const QString path = document->path();
    QTimer::singleShot(0, this, [this, dragged, area, end, path] {
        if (end.action == Qt::MoveAction && dragged != nullptr)
            remove(dragged, area);
        else if (end.action == Qt::IgnoreAction && startNew(path, end.place) && !end.isCtrlHeld && dragged != nullptr)
            remove(dragged, area);
    });
}

bool InstanceTabs::startNew(const QString &path, const std::optional<QPoint> &place)
{
    QStringList arguments{QStringLiteral("-multiInst")};
    // Only X11 lets a program choose where its window opens; elsewhere the desktop does.
    if (place.has_value() && QGuiApplication::platformName() == QLatin1String("xcb"))
        arguments << QStringLiteral("-position=%1,%2").arg(place->x()).arg(place->y());
    arguments << path;
    if (m_starter(arguments))
        return true;
    Question question;
    question.kind = Question::Kind::Error;
    question.title = QStringLiteral("Chrono Text");
    question.text = tr("A new instance of Chrono Text can't be started.");
    m_parts.files->askQuestion(question);
    return false;
}

void InstanceTabs::remove(Document *document, int area)
{
    const bool isLast = m_parts.tabs->count() == 1 && !m_parts.tabs->isCloned(document);
    if (!m_parts.files->closeTabs({{document, area}}) || !isLast)
        return;
    // After the closing of the last tab has had its own effect: it can end the program already.
    QTimer::singleShot(0, this, [this] {
        if (m_parts.window->isVisible())
            m_parts.leave();
    });
}

bool InstanceTabs::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::DragEnter && event->type() != QEvent::DragMove && event->type() != QEvent::Drop)
        return false;
    const auto *widget = qobject_cast<const QWidget *>(watched);
    if (widget == nullptr || widget->window() != m_parts.window)
        return false;
    auto *drop = static_cast<QDropEvent *>(event);
    if (drop->mimeData() == nullptr || !drop->mimeData()->hasFormat(mimeType()))
        return false;
    // Its own window takes it back, and nothing changes.
    const auto *source = qobject_cast<const QWidget *>(drop->source());
    if (source != nullptr && source->window() == m_parts.window) {
        drop->acceptProposedAction();
        if (event->type() == QEvent::Drop)
            m_isDroppedHome = true;
        return true;
    }
    const QString path = QString::fromUtf8(drop->mimeData()->data(mimeType()));
    if (path.isEmpty() || QApplication::activeModalWidget() != nullptr) {
        drop->ignore();
        return true;
    }
    // Ctrl: a copy; else the tab moves here.
    const bool isCopy = drop->proposedAction() == Qt::CopyAction || drop->modifiers().testFlag(Qt::ControlModifier);
    drop->setDropAction(isCopy || !drop->possibleActions().testFlag(Qt::MoveAction) ? Qt::CopyAction : Qt::MoveAction);
    drop->accept();
    if (event->type() != QEvent::Drop)
        return true;
    const int area = m_parts.tabs->areaAt(widget->mapToGlobal(drop->position().toPoint()));
    QTimer::singleShot(0, this, [this, path, area] {
        m_parts.window->activateWindow();
        if (area >= 0)
            m_parts.tabs->useArea(area);
        m_parts.files->openPaths({path});
    });
    return true;
}

} // namespace chrono_text
