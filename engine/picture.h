/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The picture of a file, cut to fill its place, with round corners. KDE's own previews, made in their own process.

#pragma once

#include <QImage>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QTimer>
#include <QUrl>

namespace KIO
{
class PreviewJob;
}

class FilePicture : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QString mimeType READ mimeType WRITE setMimeType NOTIFY sourceChanged)
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY radiusChanged)
    /** There is a picture. While false the page shows the icon of the file. */
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    /** The answer is there, a picture or none. While false an icon would only flash by. */
    Q_PROPERTY(bool settled READ settled NOTIFY settledChanged)
    /** What fits the file when there is no picture: an icon's name. */
    Q_PROPERTY(QString iconName READ iconName NOTIFY sourceChanged)

public:
    explicit FilePicture(QQuickItem *parent = nullptr);
    ~FilePicture() override;

    void paint(QPainter *painter) override;

    QUrl source() const;
    void setSource(const QUrl &source);
    QString mimeType() const;
    void setMimeType(const QString &type);
    qreal radius() const;
    void setRadius(qreal radius);
    bool ready() const;
    bool settled() const;
    QString iconName() const;

Q_SIGNALS:
    void sourceChanged();
    void radiusChanged();
    void readyChanged();
    void settledChanged();

protected:
    void geometryChange(const QRectF &now, const QRectF &before) override;
    void itemChange(ItemChange change, const ItemChangeData &data) override;

    const QImage &image() const;

private:
    void ask();
    void setImage(const QImage &image);
    void setSettled(bool settled);

    QUrl m_source;
    QString m_mimeType;
    QImage m_image;
    QTimer m_ask;
    QTimer m_patience;
    QPointer<KIO::PreviewJob> m_job;
    qreal m_radius = 0;
    bool m_settled = false;
};
