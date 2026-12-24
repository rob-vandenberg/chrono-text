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

#include "view/kept_window_places.h"

#include "chrono/look/window_place.h"

#include <QAbstractButton>
#include <QCoreApplication>
#include <QDialog>
#include <QEvent>
#include <QFileDialog>
#include <QPointer>
#include <QSettings>

// --- Version ------------------------------------------------------------
// kept_window_places.cpp 1.3.180

// --- Version history ----------------------------------------------------
// v1.3.180: Initial release: every window for files, folders, colors and printing keeps its size and place

namespace chrono_text {

namespace {

const QString group = QStringLiteral("window-places/");

QPointer<QSettings> &settingsInUse()
{
    static QPointer<QSettings> settings;
    return settings;
}

// Waits for the window that Qt opens; gone with the dialog it is opened from. That one blocks the program, so no other window for files opens meanwhile.
class FileWindowKeeper : public QObject
{
public:
    FileWindowKeeper(QDialog *dialog, const QString &kind)
        : QObject(dialog)
        , m_kind(kind)
    {
        QCoreApplication::instance()->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        // A window of the desktop itself takes the place of one that isn't shown on the screen.
        if (auto *window = event->type() == QEvent::Show ? qobject_cast<QFileDialog *>(watched) : nullptr;
            window != nullptr && window != m_seen && !window->testAttribute(Qt::WA_DontShowOnScreen)) {
            m_seen = window;
            kept_window_places::keep(window, m_kind);  // it gets this same event next, and puts the window in its place
        }
        return false;
    }

private:
    QString m_kind;
    QPointer<QFileDialog> m_seen;
};

} // namespace

namespace kept_window_places {

void keepIn(QSettings *settings)
{
    settingsInUse() = settings;
}

void keep(QWidget *window, const QString &kind)
{
    if (QSettings *settings = settingsInUse())
        chrono::keepPlaceOfDialog(window, *settings, group + kind);
}

void keepFileWindowOf(QDialog *dialog, const QString &kind)
{
    new FileWindowKeeper(dialog, kind);
}

void keepOpened(QAbstractButton *opensMore, const QString &kind)
{
    const QPointer<QSettings> settings = settingsInUse();
    if (settings == nullptr)
        return;
    const QString key = group + kind + QStringLiteral("-opened");
    if (settings->value(key, false).toBool())
        opensMore->click();
    QObject::connect(opensMore, &QAbstractButton::clicked, opensMore, [settings, key] {
        if (settings != nullptr)
            settings->setValue(key, !settings->value(key, false).toBool());
    });
}

} // namespace kept_window_places

} // namespace chrono_text
