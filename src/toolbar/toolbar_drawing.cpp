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

#include "toolbar/toolbar_drawing.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"
#include "settings/application_color.h"

#include <QFile>
#include <QIconEngine>
#include <QPainter>
#include <QPixmapCache>
#include <QSvgRenderer>

#include <utility>

// --- Version ------------------------------------------------------------
// toolbar_drawing.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.161: No color of the interface in the code: from src/ui-themes and the base colours
// v0.2.87: Initial release

namespace chrono_text {

namespace {

// The colors in the files that stand for the body, for the part, and for a gap: there the drawing is open, whatever lies behind it.
const QByteArray bodyColor = "#010101";
const QByteArray partColor = "#020202";
const QByteArray gapColor = "#030303";

// Draws a file piece by piece: each path stands on a line of its own, and those of the gap color take away what is under them.
class Drawing : public QIconEngine
{
public:
    Drawing(QString key, QList<QByteArray> pieces)
        : m_key(std::move(key))
        , m_pieces(std::move(pieces))
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
    {
        const qreal ratio = painter->device()->devicePixelRatioF();
        painter->drawPixmap(rect, scaledPixmap(rect.size() * ratio, mode, state, ratio));
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override { return scaledPixmap(size, mode, state, 1); }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State, qreal scale) override
    {
        const bool isGray = mode == QIcon::Disabled;
        // In high contrast a gray icon can still be recognized.
        const double strength = !isGray ? 1 : coloursOf(nullptr).isHighContrast() ? 0.6 : 0.35;
        const QString key = QStringLiteral("%1/%2x%3/%4/%5").arg(m_key).arg(size.width()).arg(size.height()).arg(strength).arg(scale);
        QPixmap picture;
        if (!QPixmapCache::find(key, &picture)) {
            picture = QPixmap::fromImage(drawn(size, strength));
            picture.setDevicePixelRatio(scale);
            QPixmapCache::insert(key, picture);
        }
        return picture;
    }

    QIconEngine *clone() const override { return new Drawing(*this); }

private:
    QImage drawn(const QSize &size, double strength) const
    {
        QImage image(size, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        for (const QByteArray &piece : m_pieces) {
            painter.setCompositionMode(piece.contains(gapColor) ? QPainter::CompositionMode_DestinationOut : QPainter::CompositionMode_SourceOver);
            QSvgRenderer(R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24">)" + piece + "</svg>").render(&painter, QRectF(QPointF(), size));
        }
        painter.end();
        if (strength == 1)
            return image;
        for (int y = 0; y < image.height(); ++y) {
            auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                const int gray = qRound(qGray(line[x]) * strength);
                line[x] = qRgba(gray, gray, gray, qMax(gray, qRound(qAlpha(line[x]) * strength)));
            }
        }
        return image;
    }

    QString m_key;
    QList<QByteArray> m_pieces;
};

} // namespace

QIcon toolbarDrawing(const QString &name, IconStyle style, const DrawingColors &colors)
{
    const QString path = QStringLiteral(":/art/toolbar/%1/%2.svg").arg(style == IconStyle::Fluent   ? QStringLiteral("fluent")
                                                                       : style == IconStyle::Filled ? QStringLiteral("filled")
                                                                                                    : QStringLiteral("standard"),
                                                                       name);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QList<QByteArray> pieces;
    for (QByteArray line : file.readAll().split('\n')) {
        if (line.contains("<path"))
            pieces += line.replace(bodyColor, colors.body.name().toLatin1()).replace(partColor, colors.part.name().toLatin1());
    }
    const QString key = style == IconStyle::Standard ? path : path + colors.body.name() + colors.part.name();
    return QIcon(new Drawing(key, pieces));
}

QColor iconColor(IconColor color)
{
    switch (color) {
    case IconColor::Red:
        return applicationColor("toolbar_red");
    case IconColor::Green:
        return applicationColor("toolbar_green");
    case IconColor::Blue:
        return applicationColor("toolbar_blue");
    case IconColor::Purple:
        return applicationColor("toolbar_purple");
    case IconColor::Cyan:
        return applicationColor("toolbar_cyan");
    case IconColor::Olive:
        return applicationColor("toolbar_olive");
    case IconColor::Yellow:
        return applicationColor("toolbar_yellow");
    default:
        return {};
    }
}

} // namespace chrono_text
