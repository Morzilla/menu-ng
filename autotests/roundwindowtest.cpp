/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "roundwindow.h"

#include <QImage>
#include <QTest>

class RoundWindowTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void docked()
    {
        const Qt::Edges all = Qt::LeftEdge | Qt::TopEdge | Qt::RightEdge | Qt::BottomEdge;
        QCOMPARE(RoundWindow::outlineOf(QSizeF(800, 600), all, 30), QRectF(0, 0, 800, 600));
        // (on the panel at the foot: no corners there)
        const QRectF outline = RoundWindow::outlineOf(QSizeF(800, 600), all & ~Qt::Edges(Qt::BottomEdge), 30);
        QCOMPARE(outline, QRectF(0, 0, 800, 630));
        const QRegion region = RoundWindow::regionOf(outline, 30, QSize(800, 600));
        QVERIFY(region.contains(QPoint(0, 599)));
        QVERIFY(!region.contains(QPoint(0, 0)));
    }

    void inside()
    {
        const QRegion region = RoundWindow::regionOf(QRectF(0, 0, 200, 120), 30, QSize(200, 120));
        QCOMPARE(region.boundingRect(), QRect(0, 0, 200, 120));
        for (int y = 0; y < 30; ++y) {
            for (int x = 0; x < 30; ++x) {
                // the outer corner of each point lies in the circle, in all the four corners
                const bool in = region.contains(QPoint(x, y));
                QVERIFY(!in || std::hypot(30 - x, 30 - y) <= 30.001);
                QCOMPARE(region.contains(QPoint(199 - x, y)), in);
                QCOMPARE(region.contains(QPoint(x, 119 - y)), in);
                QVERIFY(in || std::hypot(30 - x, 30 - y) > 28.5);
            }
        }
    }

    void shadow()
    {
        const QImage image = RoundWindow::shadowOf(QSize(140, 140), QPointF(48, 34), 30, 48, 14, QColor(0, 0, 0, 128));
        // nothing under the glass, nothing left at the border, and strongest at the edge
        QCOMPARE(image.pixelColor(100, 100).alpha(), 0);
        QCOMPARE(image.pixelColor(139, 36).alpha(), 0);
        QVERIFY(image.pixelColor(0, 139).alpha() <= 1);
        QVERIFY(image.pixelColor(139, 0).alpha() <= 1);
        QVERIFY(image.pixelColor(46, 139).alpha() > 40);
        QVERIFY(image.pixelColor(50, 36).alpha() > 0);
        for (int x = 1; x < 48; ++x) {
            QVERIFY(image.pixelColor(x, 139).alpha() >= image.pixelColor(x - 1, 139).alpha());
        }
    }
};

QTEST_MAIN(RoundWindowTest)
#include "roundwindowtest.moc"
