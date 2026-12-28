/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "lines.h"

#include <QAbstractItemModelTester>
#include <QFile>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class LinesTest : public QObject
{
    Q_OBJECT

private:
    Ng::ProgramTable m_table;

    static Ng::Facts facts(const char *id, const char *name, const char *category)
    {
        Ng::Facts f;
        f.id = QString::fromLatin1(id);
        f.name = QString::fromLatin1(name);
        f.categories = {QString::fromLatin1(category)};
        return f;
    }
    QList<Ng::Program> programs() const
    {
        return m_table.arrange({facts("w1.desktop", "W1", "WebBrowser"), facts("w2.desktop", "W2", "WebBrowser"), facts("w3.desktop", "W3", "WebBrowser"),
                                facts("dolphin-ng.desktop", "Dolphin NG", ""), facts("org.kde.dolphin.desktop", "Dolphin", ""), facts("d.desktop", "D", "Debugger")});
    }
    QList<Ng::Line> lines(const QStringList &open = {}, bool technical = false, int columns = 2) const
    {
        return Ng::programLines(programs(), m_table.groups(), columns, open, technical);
    }
    static QStringList kinds(const QList<Ng::Line> &lines)
    {
        QStringList out;
        for (const Ng::Line &line : lines) {
            out << line.kind;
        }
        return out;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QFile file(QStringLiteral(TABLE));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(m_table.load(file.readAll(), true));
    }

    void closed()
    {
        const auto all = lines();
        QCOMPARE(kinds(all), QStringList({u"header"_s, u"row"_s, u"row"_s, u"header"_s, u"row"_s, u"technical"_s}));
        QCOMPARE(all.at(0).title, u"Internet"_s);
        QCOMPARE(all.at(0).count, 3);
        QCOMPARE(all.at(3).count, 1); // the KDE original is not counted
        QCOMPARE(all.at(5).count, 1);
        QVERIFY(!all.at(5).expanded);
        QVERIFY(!Ng::keys(all).contains(u"org.kde.dolphin.desktop"_s));

        // the numbers of the groups add up to what is there, folded ones aside
        int sum = 0;
        for (const Ng::Line &line : all) {
            sum += line.count;
        }
        QCOMPARE(sum, programs().size() - 1);
    }

    void open()
    {
        const auto all = lines({u"dolphin-ng.desktop"_s}, true);
        QCOMPARE(kinds(all), QStringList({u"header"_s, u"row"_s, u"row"_s, u"header"_s, u"row"_s, u"child"_s, u"technical"_s, u"row"_s}));
        QCOMPARE(all.at(4).cells.at(0).toMap().value(u"open"_s).toBool(), true);
        QCOMPARE(all.at(5).cells.at(0).toMap().value(u"id"_s).toString(), u"org.kde.dolphin.desktop"_s);
    }

    void arrows()
    {
        const auto all = lines({u"dolphin-ng.desktop"_s}, true);
        const auto go = [&all](const char *from, int dx, int dy) {
            return Ng::step(all, QString::fromLatin1(from), dx, dy);
        };
        QCOMPARE(go("w1.desktop", 1, 0), u"w2.desktop"_s);
        QCOMPARE(go("w2.desktop", 1, 0), u"w2.desktop"_s);
        QCOMPARE(go("w1.desktop", 0, 1), u"w3.desktop"_s);
        QCOMPARE(go("w2.desktop", 0, 1), u"w3.desktop"_s); // the nearest, the row is short
        QCOMPARE(go("w3.desktop", 0, 1), u"dolphin-ng.desktop"_s); // over the header
        QCOMPARE(go("dolphin-ng.desktop", 0, 1), u"org.kde.dolphin.desktop"_s);
        QCOMPARE(go("org.kde.dolphin.desktop", 0, 1), u"technical"_s);
        QCOMPARE(go("technical", 0, 1), u"d.desktop"_s);
        QCOMPARE(go("d.desktop", 0, 1), u"d.desktop"_s);
        QCOMPARE(go("w1.desktop", 0, -1), QString()); // back to the field
        QCOMPARE(go("gone.desktop", 0, 1), u"w1.desktop"_s);
        QCOMPARE(Ng::step({}, u"x"_s, 0, 1), QString());
    }

    void columns()
    {
        QCOMPARE(kinds(lines({}, false, 1)).count(u"row"_s), 4);
        QCOMPARE(kinds(lines({}, false, 0)).count(u"row"_s), 4);
        QCOMPARE(kinds(lines({}, false, 3)).count(u"row"_s), 2);
    }

    void onlyTheDifferenceIsTold()
    {
        LinesModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);

        model.setLines(lines());
        QCOMPARE(model.count(), 6);
        QCOMPARE(inserted.count(), 1);
        model.setLines(lines({u"dolphin-ng.desktop"_s}));
        QCOMPARE(model.count(), 7);
        QCOMPARE(inserted.count(), 2);
        QCOMPARE(inserted.last().at(1).toInt(), 5);
        QCOMPARE(changed.count(), 1); // the row says "open"
        model.setLines(lines());
        QCOMPARE(removed.count(), 1);
        QCOMPARE(model.count(), 6);
        model.setLines(lines());
        QCOMPARE(changed.count(), 2);
        model.setLines({});
        QCOMPARE(model.count(), 0);
        QCOMPARE(reset.count(), 0);
    }

    // One program goes from the first group to the last: the lines in between are not told again
    void aMoveTouchesTwoGroups()
    {
        const QList<Ng::Facts> some{facts("a1.desktop", "A1", "WebBrowser"), facts("a2.desktop", "A2", "WebBrowser"), facts("a3.desktop", "A3", "WebBrowser"),
                                    facts("g1.desktop", "G1", "Graphics"), facts("g2.desktop", "G2", "Graphics"), facts("v1.desktop", "V1", "Audio"), facts("s1.desktop", "S1", "System")};
        const auto linesWith = [&](const QHash<QString, QString> &moved) {
            return Ng::programLines(m_table.arrange(some, moved), m_table.groups(), 2, {}, false);
        };
        LinesModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setLines(linesWith({}));
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);

        model.setLines(linesWith({{u"a3"_s, u"sistema"_s}}));
        QCOMPARE(model.lines(), Ng::withEnds(linesWith({{u"a3"_s, u"sistema"_s}})));
        QCOMPARE(inserted.count(), 0);
        QCOMPARE(removed.count(), 1);
        QCOMPARE(changed.count(), 2); // the two titles with their numbers, and the row it is in now
        for (const auto &told : std::as_const(changed)) {
            const QString group = model.groupAt(told.at(0).toModelIndex().row());
            QVERIFY(group == "internet"_L1 || group == "sistema"_L1);
        }

        // a group that comes, one that goes, and everything at once
        model.setLines(linesWith({{u"v1"_s, u"giochi"_s}}));
        QCOMPARE(model.lines(), Ng::withEnds(linesWith({{u"v1"_s, u"giochi"_s}})));
        model.setLines(linesWith({{u"a1"_s, u"tecnici"_s}, {u"a2"_s, u"tecnici"_s}, {u"a3"_s, u"tecnici"_s}, {u"s1"_s, u"posta"_s}}));
        model.setLines(linesWith({}));
        QCOMPARE(model.lines(), Ng::withEnds(linesWith({})));

        // groups in another order, as the search does
        QList<Ng::Line> turned = model.lines();
        std::ranges::reverse(turned);
        model.setLines(turned);
        QCOMPARE(model.lines(), Ng::withEnds(turned));
    }

    void whereToGoWhenItLeaves()
    {
        LinesModel model;
        model.setLines(lines({u"dolphin-ng.desktop"_s}, true));
        QCOMPARE(model.beside(u"w1.desktop"_s), u"w2.desktop"_s);
        QCOMPARE(model.beside(u"w2.desktop"_s), u"w3.desktop"_s);
        QCOMPARE(model.beside(u"w3.desktop"_s), u"w2.desktop"_s);

        // alone in its group: the group after it, not its own folded original; at the end, the one before
        QCOMPARE(model.beside(u"dolphin-ng.desktop"_s), u"technical"_s);
        const QString last = model.lastKey();
        QCOMPARE(model.beside(last), u"org.kde.dolphin.desktop"_s);
        QCOMPARE(model.beside(u"none"_s), u"w1.desktop"_s);
    }

    void where()
    {
        LinesModel model;
        model.setLines(lines());
        QCOMPARE(model.rowOfGroup(u"file"_s), 3);
        QCOMPARE(model.rowOfGroup(u"giochi"_s), -1);
        QCOMPARE(model.groupAt(2), u"internet"_s);
        QCOMPARE(model.groupAt(99), QString());
        QCOMPARE(model.firstKeyOf(u"file"_s), u"dolphin-ng.desktop"_s);
        QCOMPARE(model.cell(u"w2.desktop"_s).value(u"name"_s).toString(), u"W2"_s);
        QVERIFY(model.cell(u"none"_s).isEmpty());
        QCOMPARE(model.firstKey(), u"w1.desktop"_s);
        QCOMPARE(model.lastKey(), u"technical"_s);
    }

    // The glass under the rows of a title ends at the last of them, wherever that is by now
    void last()
    {
        LinesModel model;
        const auto lasts = [&model] {
            QList<int> rows;
            for (int row = 0; row < model.count(); ++row) {
                if (model.data(model.index(row), LinesModel::LastRole).toBool()) {
                    rows.append(row);
                }
            }
            return rows;
        };
        const auto row = [](const char *kind, const char *group, const char *key) {
            return Ng::Line{QString::fromLatin1(kind), QString::fromLatin1(group), {}, 1, false, {QVariantMap{{u"key"_s, QString::fromLatin1(key)}}}};
        };
        QList<Ng::Line> lines{row("header", "a", ""), row("row", "a", "1"), row("header", "b", ""), row("row", "b", "2"), row("child", "b", "3")};
        model.setLines(lines);
        QCOMPARE(lasts(), (QList<int>{1, 4}));
        lines.insert(2, row("row", "a", "4"));
        model.setLines(lines);
        QCOMPARE(lasts(), (QList<int>{2, 5}));
        lines.removeLast();
        model.setLines(lines);
        QCOMPARE(lasts(), (QList<int>{2, 4}));
    }
};

QTEST_GUILESS_MAIN(LinesTest)

#include "linestest.moc"
