/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "order.h"

#include <QTest>

using namespace Qt::StringLiterals;

class OrderTest : public QObject
{
    Q_OBJECT

private:
    // "a/x b/x c/y": a and b in the group x, c in y; "(d)" is folded under the one before it
    static QList<Ng::Program> programs(const QString &text)
    {
        QList<Ng::Program> out;
        QString last;
        const QStringList parts = text.split(u' ');
        for (const QString &part : parts) {
            Ng::Program p;
            p.id = part.section(u'/', 0, 0);
            p.group = part.section(u'/', 1);
            if (p.id.startsWith(u'(')) {
                p.id = p.id.mid(1, p.id.size() - 2);
                p.parent = last;
            } else {
                last = p.id;
            }
            out.append(p);
        }
        return out;
    }
    static QString ids(const QList<Ng::Program> &programs)
    {
        QStringList out;
        for (const Ng::Program &p : programs) {
            out << p.id;
        }
        return out.join(u' ');
    }

private Q_SLOTS:
    void fades()
    {
        const QDateTime now(QDate(2026, 12, 23), QTime(12, 0));
        QCOMPARE(Ng::faded(10, now, now), 10.0);
        QCOMPARE(Ng::faded(10, now.addDays(3), now), 10.0); // a clock that was wrong
        QVERIFY(Ng::faded(10, now.addDays(-32), now) < 4);
        QVERIFY(Ng::faded(500, now.addYears(-1), now) < Ng::faded(1, now.addDays(-1), now));
    }

    void mostUsedFirst()
    {
        const auto all = programs(u"a/x b/x c/x d/y e/y"_s);
        const QStringList order = Ng::settle(all, {}, {{u"b"_s, 3}, {u"c"_s, 9}, {u"e"_s, 50}, {u"d"_s, 0.01}, {u"gone"_s, 99}});
        QCOMPARE(order, QStringList({u"c"_s, u"b"_s, u"e"_s}));
        QCOMPARE(ids(Ng::arrangedBy(order, all)), u"c b a e d"_s);
        // no history: by name, whatever the order was
        QCOMPARE(Ng::settle(all, order, {}), QStringList());
        QCOMPARE(ids(Ng::arrangedBy({}, all)), u"a b c d e"_s);
    }

    void nearlyTheSameStays()
    {
        const auto all = programs(u"a/x b/x c/x"_s);
        QStringList order = Ng::settle(all, {}, {{u"a"_s, 10}, {u"b"_s, 9}});
        QCOMPARE(order, QStringList({u"a"_s, u"b"_s}));
        order = Ng::settle(all, order, {{u"a"_s, 10}, {u"b"_s, 11}});
        QCOMPARE(order, QStringList({u"a"_s, u"b"_s}));
        order = Ng::settle(all, order, {{u"a"_s, 10}, {u"b"_s, 14}});
        QCOMPARE(order, QStringList({u"b"_s, u"a"_s}));
        order = Ng::settle(all, order, {{u"a"_s, 15}, {u"b"_s, 14}});
        QCOMPARE(order, QStringList({u"b"_s, u"a"_s}));
        // a new one goes to its place, after those that are nearly the same
        order = Ng::settle(all, order, {{u"a"_s, 5}, {u"b"_s, 14}, {u"c"_s, 5.5}});
        QCOMPARE(order, QStringList({u"b"_s, u"a"_s, u"c"_s}));
        // small steps do not add up to a wrong list: one that is clearly ahead of another is always before it
        order = Ng::settle(all, {u"a"_s, u"b"_s, u"c"_s}, {{u"a"_s, 10}, {u"b"_s, 12}, {u"c"_s, 14}});
        QCOMPARE(order, QStringList({u"c"_s, u"a"_s, u"b"_s}));
        // asked again, nothing changes
        QCOMPARE(Ng::settle(all, order, {{u"a"_s, 10}, {u"b"_s, 12}, {u"c"_s, 14}}), order);
    }

    void foldedOnesStayUnderTheirs()
    {
        const auto all = programs(u"a/x b/x (k)/x c/x"_s);
        const QStringList order = Ng::settle(all, {}, {{u"c"_s, 9}, {u"b"_s, 20}, {u"k"_s, 90}});
        QCOMPARE(order, QStringList({u"b"_s, u"c"_s}));
        QCOMPARE(ids(Ng::arrangedBy(order, all)), u"b k c a"_s);
    }
};

QTEST_GUILESS_MAIN(OrderTest)

#include "ordertest.moc"
