/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// What Breeze NG's own settings say of its selections, and a colour scheme does not: the second colour, and whether they
// are full. Without Breeze NG they are at their defaults: no colour of its own, not full.

#pragma once

#include <QColor>
#include <QObject>
#include <QTimer>
#include <qqmlintegration.h>

namespace Ng
{
class ThemeAccent : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    /** the hue of the second colour, or -1: the one next to the accent */
    Q_PROPERTY(qreal secondHue READ secondHue NOTIFY changed)
    Q_PROPERTY(bool full READ full NOTIFY changed)

public:
    explicit ThemeAccent(QObject *parent = nullptr);

    qreal secondHue() const;
    bool full() const;

Q_SIGNALS:
    void changed();

private:
    void read();

    QTimer m_later;
    qreal m_secondHue = -1;
    bool m_full = false;
};
}
