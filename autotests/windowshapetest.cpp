/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "windowshape.h"

#include <QBitmap>
#include <QPainter>
#include <QRegion>
#include <QTest>

class WindowShapeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void square()
    {
        QCOMPARE(WindowShape::radiusOf(QRegion()), 0);
        QCOMPARE(WindowShape::radiusOf(QRegion(10, 10, 200, 100)), 0);
    }

    void round_data()
    {
        QTest::addColumn<int>("radius");
        for (const int r : {6, 12, 16, 20, 28}) {
            QTest::addRow("%d", r) << r;
        }
    }

    void round()
    {
        QFETCH(int, radius);
        QBitmap mask(300, 300);
        mask.clear();
        QPainter p(&mask);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::color1);
        p.drawRoundedRect(mask.rect(), radius, radius);
        p.end();
        const int measured = WindowShape::radiusOf(QRegion(mask));
        QVERIFY2(std::abs(measured - radius) <= 2, qPrintable(QString::number(measured)));
    }
};

QTEST_MAIN(WindowShapeTest)
#include "windowshapetest.moc"
