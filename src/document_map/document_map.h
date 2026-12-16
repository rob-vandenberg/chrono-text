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

#pragma once

#include "document_map/map_picture.h"

#include <QPointer>
#include <QTimer>
#include <QWidget>

#include <ScintillaEditBase.h>

// --- Version ------------------------------------------------------------
// document_map.h 0.2.94

// --- Version history ----------------------------------------------------
// v0.2.94: Mark
// v0.2.84: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class MapPreview;
class TextStyler;

// The whole text very small, with a box around what is in view. Click, drag and the wheel move the text.
class DocumentMap : public QWidget
{
    Q_OBJECT

public:
    DocumentMap(DocumentTabs *tabs, TextStyler *styler);

    const QImage &picture() const { return m_picture; }
    const MapPlace &place() const { return m_place; }
    // Where the box is drawn.
    QRectF box() const;
    MapPreview *preview() const { return m_preview; }
    // Why it is empty; else nothing.
    const QString &problem() const { return m_problem; }

signals:
    // Esc was pressed: the keyboard goes back to the text.
    void left();

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void follow();
    // Draws again after so many milliseconds at most.
    void soon(int milliseconds);
    void draw();
    int rowHeight() const;
    int columnWidth() const;  // in pixels of the picture
    void scrollTo(std::int64_t row) const;
    void point(const QPointF &place);

    DocumentTabs *m_tabs;
    TextStyler *m_styler;
    MapPreview *m_preview;
    QPointer<ScintillaEditBase> m_area;
    QMetaObject::Connection m_marks;  // to the document in m_area
    MapPicture m_drawer;
    MapPlace m_place;
    QImage m_picture;
    QString m_problem;
    QTimer m_soon;
    bool m_isDrawing = false;
    bool m_isDragged = false;
    double m_dragStart = 0;        // where the mouse went down, and
    std::int64_t m_dragFirst = 0;  // the first row in view then
};

} // namespace chrono_text
