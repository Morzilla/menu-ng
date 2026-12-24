/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// How round the corners of Plasma's popups are. The light in the glass goes up to the edge of the window and must have
// the same corners; no property says it, so it is measured on the shape the Plasma style gives.
#pragma once

#include <QObject>
#include <QtQmlIntegration>

namespace KSvg
{
class FrameSvg;
}
class QRegion;

class WindowShape : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString imagePath READ imagePath WRITE setImagePath NOTIFY imagePathChanged)
    Q_PROPERTY(int radius READ radius NOTIFY radiusChanged)

public:
    explicit WindowShape(QObject *parent = nullptr);

    QString imagePath() const;
    void setImagePath(const QString &path);
    int radius() const;

    static int radiusOf(const QRegion &shape);

Q_SIGNALS:
    void imagePathChanged();
    void radiusChanged();

private:
    void measure();

    KSvg::FrameSvg *m_frame;
    int m_radius = 0;
};
