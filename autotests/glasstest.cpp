/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "glass.h"

#include <QTest>

class GlassTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void corners()
    {
        const QImage image = GlassLight::drawn({200, 100}, QColor(20, 30, 60, 180), {}, 30);
        QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
        QCOMPARE(image.pixelColor(199, 99).alpha(), 0);
        QCOMPARE(image.pixelColor(100, 0).alpha(), 180);
        QCOMPARE(image.pixelColor(0, 50).alpha(), 180);
    }

    // The light falls a little at every point, not by steps: what is lost from one strip to the next is always there
    void smooth()
    {
        const QImage image = GlassLight::drawn({800, 400}, QColor(20, 22, 48), {{QColor(96, 144, 255, 40), {0, 200}, {800, 4000}}}, 0);
        const auto mean = [&image](int from) {
            double sum = 0;
            for (int x = from; x < from + 20; ++x) {
                for (int y = 0; y < image.height(); ++y) {
                    sum += qBlue(image.pixel(x, y));
                }
            }
            return sum / (20 * image.height());
        };
        for (int x = 0; x + 60 <= image.width(); x += 40) {
            QVERIFY2(mean(x) > mean(x + 40) + 0.3, qPrintable(QString::number(x)));
        }
    }

    // Never a colour stronger than its cover, whatever the grain adds: the screen would show it as a bright point
    void grain()
    {
        const QImage image = GlassLight::drawn({200, 200}, QColor(255, 255, 255, 90), {{QColor(255, 255, 255, 60), {100, 100}, {80, 80}}}, 20);
        for (int y = 0; y < image.height(); ++y) {
            const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                QVERIFY(qRed(line[x]) <= qAlpha(line[x]) && qBlue(line[x]) <= qAlpha(line[x]));
            }
        }
    }
};

QTEST_MAIN(GlassTest)

#include "glasstest.moc"
