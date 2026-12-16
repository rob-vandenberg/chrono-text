// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyQuestion, which asks for a new key in the Settings window of every Chrono program.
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

#include "shared/sections_window/pages/c_key_question.h"

#include "c_message_box.h"

#include <QApplication>
#include <QCoreApplication>
#include <QKeyEvent>
#include <QPushButton>

// --- Version ------------------------------------------------------------
// c_key_question.cpp 0.2.97

// --- Version history ----------------------------------------------------
// v0.2.97: A program names the messages as its window
// v0.0.31: Initial release

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("CKeyQuestion", text);
}

bool isModifier(int key)
{
    switch (key) {
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_ScrollLock:
        return true;
    default:
        return false;
    }
}

// Takes every key while the box is open, before the box's button can.
class KeyCatcher : public QObject
{
public:
    explicit KeyCatcher(CMessageBox &box)
        : m_box(box)
    {
        QApplication::instance()->installEventFilter(this);
    }

    QKeySequence key() const { return m_key; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        const auto *widget = qobject_cast<QWidget *>(watched);
        if (widget == nullptr || widget->window() != &m_box)
            return false;
        if (event->type() == QEvent::ShortcutOverride) {
            event->accept();  // no shortcut of the program runs
            return true;
        }
        if (event->type() != QEvent::KeyPress)
            return false;
        const auto *press = static_cast<QKeyEvent *>(event);
        int key = press->key();
        if (press->isAutoRepeat() || key == 0 || key == Qt::Key_unknown || isModifier(key))
            return true;
        if (key == Qt::Key_Escape) {
            m_box.reject();
            return true;
        }
        if (key == Qt::Key_Backtab)
            key = Qt::Key_Tab;  // Shift+Tab
        const Qt::KeyboardModifiers modifiers =
            press->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier | Qt::KeypadModifier);
        m_key = QKeySequence(QKeyCombination(modifiers, static_cast<Qt::Key>(key)));
        m_box.accept();
        return true;
    }

private:
    CMessageBox &m_box;
    QKeySequence m_key;
};

} // namespace

QKeySequence CKeyQuestion::newKey(QWidget *parent, const QString &action)
{
    CMessageBox box(CMessageBox::NoIcon, tr("Press the new key"), tr("Press a key for \"%1\"").arg(action), CMessageBox::Cancel, parent);
    const KeyCatcher catcher(box);
    box.exec();
    return catcher.key();
}

bool CKeyQuestion::reassign(QWidget *parent, const QKeySequence &key, const QString &owner, const QString &action, const QString &title)
{
    CMessageBox box(CMessageBox::Question, title.isEmpty() ? tr("Keyboard shortcuts") : title, tr("This key has already been assigned"),
                    CMessageBox::Ok | CMessageBox::Cancel, parent);
    box.setInformativeText(tr("%1 is assigned to \"%2\". Reassign it to \"%3\"?").arg(text(key), owner, action));
    box.setDefaultButton(CMessageBox::Cancel);
    return box.exec() == CMessageBox::Ok;
}

void CKeyQuestion::tellReserved(QWidget *parent, const QKeySequence &key, const QString &title)
{
    CMessageBox(CMessageBox::Warning, title.isEmpty() ? tr("Keyboard shortcuts") : title,
                tr("The %1 key is reserved and cannot be assigned.").arg(text(key)),
                CMessageBox::Ok, parent)
        .exec();
}

QString CKeyQuestion::text(const QKeySequence &key)
{
    return key.toString(QKeySequence::NativeText);
}
