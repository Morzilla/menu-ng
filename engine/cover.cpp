/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "cover.h"

#include <QPainter>
#include <QPainterPath>
#include <QQuickWindow>

#include <cmath>

using namespace Qt::StringLiterals;

FileCover::FileCover(QQuickItem *parent)
    : FilePicture(parent)
{
    connect(this, &FileCover::coloursChanged, this, [this] {
        update();
    });
}

FileCover::Way FileCover::wayOf(const QString &mimeType, QSizeF picture, QSizeF place)
{
    const bool photo = mimeType.startsWith("image/"_L1) || mimeType.startsWith("video/"_L1) || mimeType.startsWith("audio/"_L1);
    if (!photo) {
        return Way::Sheet;
    }
    // (stretched to more than twice and a half its size there would be nothing to see)
    const qreal grows = std::max(place.width() / picture.width(), place.height() / picture.height());
    return grows > 2.5 ? Way::Small : Way::Fills;
}

static QBrush fitted(const QImage &image, const QRectF &part, const QRectF &to)
{
    QTransform fit;
    fit.translate(to.x(), to.y());
    fit.scale(to.width() / part.width(), to.height() / part.height());
    fit.translate(-part.x(), -part.y());
    QBrush brush(image);
    brush.setTransform(fit);
    return brush;
}

static void softShadow(QPainter *painter, const QRectF &rect, qreal radius, qreal blur, QColor colour)
{
    const qreal strength = colour.alphaF();
    constexpr int steps = 10;
    colour.setAlphaF(float(strength * 1.6 / steps));
    painter->setBrush(colour);
    for (int i = 0; i < steps; ++i) {
        const qreal out = blur * (qreal(i) / (steps - 1) - 0.4);
        painter->drawRoundedRect(rect.adjusted(-out, -out, out, out), radius + blur * 0.4 + out, radius + blur * 0.4 + out);
    }
}

void FileCover::drawSheet(QPainter *painter, const QImage &image, QSizeF box) const
{
    // The mock-up's, in its own points: a page of 196 by 270 with another one behind it
    const qreal ratio = qreal(image.height()) / image.width();
    const bool upright = ratio > 1;
    const qreal w = upright ? 196 : 250;
    const qreal h = w * std::clamp(ratio, 0.4, 1.6);
    // (a wide place has the page on the right and the name on the left)
    const qreal x = box.width() > 430 ? box.width() - w - 112 : upright ? 38 : (box.width() - w) / 2;
    const qreal y = upright ? 46 : 52;
    const qreal round = 7;
    const QPointF pin(x + 94, y + 104);
    const auto turned = [&](qreal angle, const QPointF &about) {
        painter->save();
        painter->translate(about);
        painter->rotate(angle);
        painter->translate(-about);
    };
    painter->setPen(Qt::NoPen);
    turned(7, pin + QPointF(32, 0));
    painter->setBrush(QColor(255, 255, 255, 97));
    painter->drawRoundedRect(QRectF(x + 26, y + 4, w, h), round, round);
    painter->restore();
    turned(-4, pin);
    softShadow(painter, QRectF(x, y + 10, w, h), round, 18, QColor(28, 31, 92, 102));
    const QRectF sheet(x, y, w, h);
    // (a page may be cut off below, not on its sides)
    const qreal part = std::min<qreal>(image.height(), image.width() * h / w);
    painter->setBrush(QColor(248, 250, 255));
    painter->drawRoundedRect(sheet, round, round);
    painter->setBrush(fitted(image, QRectF(0, 0, image.width(), part), sheet));
    painter->drawRoundedRect(sheet, round, round);
    painter->restore();
}

void FileCover::paint(QPainter *painter)
{
    const QRectF place = boundingRect();
    if (place.width() < 1 || place.height() < 1) {
        return;
    }
    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1;
    // (on a sheet of its own, laid down at the end as a brush: a clip has jagged corners)
    QImage canvas((place.size() * dpr).toSize().expandedTo(QSize(1, 1)), QImage::Format_RGB32);
    QPainter p(&canvas);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.scale(m_zoom * dpr, m_zoom * dpr);
    const QSizeF size = place.size() / m_zoom;
    const QRectF all(QPointF(0, 0), size);

    const QImage &picture = image();
    const Way way = picture.isNull() ? Way::Sheet : wayOf(mimeType(), picture.size(), place.size() * dpr);
    if (picture.isNull() || way != Way::Fills || picture.hasAlphaChannel()) {
        QLinearGradient ground(all.topLeft(), all.bottomRight());
        ground.setColorAt(0, m_first);
        ground.setColorAt(0.5, m_middle);
        ground.setColorAt(1, m_last);
        p.fillRect(all, ground);
        QRadialGradient light(QPointF(size.width() - 36, 24), 150);
        QColor bright = m_light;
        bright.setAlphaF(0.95F);
        light.setColorAt(0, bright);
        bright.setAlphaF(0);
        light.setColorAt(1, bright);
        p.fillRect(all, light);
    }
    if (picture.isNull()) {
        // (the icon is the page's)
    } else if (way == Way::Fills) {
        QSizeF part = size.scaled(picture.size(), Qt::KeepAspectRatio);
        QRectF from(QPointF((picture.width() - part.width()) / 2, (picture.height() - part.height()) / 2), part);
        // (of an upright photo the upper part: that is where the faces are)
        if (picture.height() > picture.width()) {
            from.moveTop(from.top() * 0.6);
        }
        p.fillRect(all, fitted(picture, from, all));
    } else if (way == Way::Sheet) {
        drawSheet(&p, picture, size);
    } else {
        QSizeF small = QSizeF(picture.size()) / dpr / m_zoom * 1.5;
        if (small.width() > size.width() * 0.6 || small.height() > size.height() * 0.45) {
            small.scale(size.width() * 0.6, size.height() * 0.45, Qt::KeepAspectRatio);
        }
        const QRectF to(QPointF((size.width() - small.width()) / 2, size.height() * 0.38 - small.height() / 2), small);
        p.setPen(Qt::NoPen);
        softShadow(&p, to.translated(0, 5), 5, 14, QColor(28, 31, 92, 90));
        p.drawImage(to, picture);
    }

    const qreal tall = std::min(m_shadeHeight, size.height());
    QLinearGradient dark(0, size.height() - tall, 0, size.height());
    const auto at = [&](qreal where, float alpha, int darker) {
        QColor c = m_shade.darker(darker);
        c.setAlphaF(alpha);
        dark.setColorAt(where, c);
    };
    at(0, 0, 100);
    at(0.44, 0.74F, 110);
    at(1, 0.94F, 140);
    p.fillRect(QRectF(0, size.height() - tall, size.width(), tall), dark);
    p.end();

    canvas.setDevicePixelRatio(1);
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    painter->setPen(Qt::NoPen);
    painter->setBrush(fitted(canvas, canvas.rect(), place));
    painter->drawRoundedRect(place, radius(), radius());
    // its rim, brighter at the top
    QLinearGradient rim(0, 0, 0, place.height());
    rim.setColorAt(0, QColor(255, 255, 255, 110));
    rim.setColorAt(0.12, QColor(255, 255, 255, 51));
    rim.setColorAt(1, QColor(255, 255, 255, 51));
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(QBrush(rim), 1));
    painter->drawRoundedRect(place.adjusted(0.5, 0.5, -0.5, -0.5), radius() - 0.5, radius() - 0.5);
}

#include "moc_cover.cpp"
