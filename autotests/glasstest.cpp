/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "glass.h"

#include <QTest>

class GlassTest : public QObject
{
    Q_OBJECT

    static void set(GlassLight &glass, std::initializer_list<std::pair<const char *, QVariant>> values)
    {
        for (const auto &[name, value] : values) {
            QVERIFY2(glass.setProperty(name, value), name);
        }
    }

private Q_SLOTS:
    void corners()
    {
        GlassLight glass;
        set(glass, {{"sheet", QColor(20, 30, 60, 180)}, {"radius", 30}});
        const QImage image = glass.drawn({200, 100}, 1);
        QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
        QCOMPARE(image.pixelColor(199, 99).alpha(), 0);
        QCOMPARE(image.pixelColor(100, 0).alpha(), 180);
        QCOMPARE(image.pixelColor(0, 50).alpha(), 180);
    }

    void scaled()
    {
        GlassLight glass;
        set(glass, {{"sheet", QColor(20, 30, 60, 180)}});
        QCOMPARE(glass.drawn({200, 100}, 1.25).size(), QSize(250, 125));
        QCOMPARE(glass.drawn({200, 100}, 1.25).pixelColor(249, 124).alpha(), 180);
    }

    // As in a window: the first colour at the top left and the bottom right, the second at the top right, nothing in the
    // middle; and the other way round
    void lights()
    {
        GlassLight glass;
        set(glass, {{"sheet", QColor(0, 0, 0, 100)}, {"first", QColor(255, 0, 0)}, {"second", QColor(0, 0, 255)}, {"firstPower", 1}, {"secondPower", 1}});
        for (const bool mirrored : {false, true}) {
            glass.setProperty("mirrored", mirrored);
            const QImage image = glass.drawn({1000, 800}, 1);
            const auto at = [&](int x, int y) {
                return image.pixelColor(mirrored ? 999 - x : x, y);
            };
            // (0.52 and 0.36 at their centres, over a sheet of 100)
            QVERIFY(std::abs(at(1, 1).alphaF() - (0.52 + 0.48 * 100 / 255)) < 0.02 && at(1, 1).red() > 180 && at(1, 1).blue() < 10);
            QVERIFY(at(998, 1).blue() > 120 && at(998, 1).red() < 10);
            QVERIFY(at(998, 798).red() > 120 && at(998, 798).blue() < 10);
            QCOMPARE(at(1, 798).alpha(), 100);
        }
    }

    // The light falls a little at every point, not by steps: what is lost from one strip to the next is always there
    void smooth()
    {
        GlassLight glass;
        set(glass, {{"sheet", QColor(20, 22, 48)}, {"first", QColor(96, 144, 255)}, {"firstPower", 0.3}});
        const QImage image = glass.drawn({1000, 60}, 1);
        const auto mean = [&image](int from) {
            double sum = 0;
            for (int x = from; x < from + 20; ++x) {
                for (int y = 0; y < image.height(); ++y) {
                    sum += qBlue(image.pixel(x, y));
                }
            }
            return sum / (20 * image.height());
        };
        for (int x = 0; x + 60 <= 460; x += 40) {
            QVERIFY2(mean(x) > mean(x + 40) + 0.3, qPrintable(QString::number(x)));
        }
    }

    // The side column has its own cover, thinner or thicker, and its veil over it
    void side()
    {
        GlassLight glass;
        set(glass, {{"sheet", QColor::fromRgbF(0, 0, 0, 0.6F)}, {"side", QRectF(0, 0, 50, 100)}, {"sideCover", 0.4}});
        QVERIFY(std::abs(glass.drawn({200, 100}, 1).pixelColor(25, 50).alphaF() - 0.4) < 0.01);
        QVERIFY(std::abs(glass.drawn({200, 100}, 1).pixelColor(150, 50).alphaF() - 0.6) < 0.01);
        glass.setProperty("sideCover", 0.8);
        QVERIFY(std::abs(glass.drawn({200, 100}, 1).pixelColor(25, 50).alphaF() - 0.8) < 0.01);
        set(glass, {{"sideTop", QColor(255, 255, 255, 51)}, {"sideFoot", QColor(255, 255, 255, 51)}});
        QVERIFY(std::abs(glass.drawn({200, 100}, 1).pixelColor(25, 50).alphaF() - 0.84) < 0.01);
    }

    // Never a colour stronger than its cover, whatever the grain adds: the screen would show it as a bright point
    void grain()
    {
        GlassLight glass;
        set(glass, {{"sheet", QColor(255, 255, 255, 90)}, {"frost", QColor(255, 255, 255, 60)}, {"first", QColor(255, 255, 255)}, {"firstPower", 1}, {"grain", 60}, {"radius", 20}});
        const QImage image = glass.drawn({200, 200}, 1);
        for (int y = 0; y < image.height(); ++y) {
            const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                QVERIFY(std::max({qRed(line[x]), qGreen(line[x]), qBlue(line[x])}) <= qAlpha(line[x]));
            }
        }
    }
};

QTEST_MAIN(GlassTest)

#include "glasstest.moc"
