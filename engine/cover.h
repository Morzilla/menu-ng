/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The large picture of the last file. A photo fills it; a page is laid on it as a tilted sheet over a soft ground; with
// no picture only the ground is drawn, and the page puts the icon of the file there. At the foot it is dark enough for a
// name in white over any picture.

#pragma once

#include "picture.h"

#include <QColor>

class FileCover : public FilePicture
{
    Q_OBJECT
    QML_ELEMENT
    /** The ground, from the top left to the bottom right, and the light in the other corner. */
    Q_PROPERTY(QColor first MEMBER m_first NOTIFY coloursChanged)
    Q_PROPERTY(QColor middle MEMBER m_middle NOTIFY coloursChanged)
    Q_PROPERTY(QColor last MEMBER m_last NOTIFY coloursChanged)
    Q_PROPERTY(QColor light MEMBER m_light NOTIFY coloursChanged)
    /** Under the name. */
    Q_PROPERTY(QColor shade MEMBER m_shade NOTIFY coloursChanged)
    Q_PROPERTY(qreal shadeHeight MEMBER m_shadeHeight NOTIFY coloursChanged)
    /** How many points of the page are one of the mock-up. */
    Q_PROPERTY(qreal zoom MEMBER m_zoom NOTIFY coloursChanged)

public:
    explicit FileCover(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    enum class Way { Fills, Sheet, Small };
    /** How a picture is shown: photos, films and records fill the place, but not when they are too small for it. */
    static Way wayOf(const QString &mimeType, QSizeF picture, QSizeF place);

Q_SIGNALS:
    void coloursChanged();

private:
    void drawSheet(QPainter *painter, const QImage &image, QSizeF box) const;

    QColor m_first;
    QColor m_middle;
    QColor m_last;
    QColor m_light;
    QColor m_shade;
    qreal m_shadeHeight = 150;
    qreal m_zoom = 1;
};
