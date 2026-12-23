/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "programtable.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QTest>

using namespace Qt::StringLiterals;

static Ng::Facts facts(const QString &id, const QString &name, const QStringList &categories = {})
{
    Ng::Facts f;
    f.id = id;
    f.name = name;
    f.categories = categories;
    return f;
}

class ProgramTableTest : public QObject
{
    Q_OBJECT

private:
    QByteArray m_json;
    Ng::ProgramTable m_it;
    Ng::ProgramTable m_en;

    static const Ng::Program *find(const QList<Ng::Program> &list, const QString &id)
    {
        const auto it = std::ranges::find(list, id, &Ng::Program::id);
        return it == list.cend() ? nullptr : &*it;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QFile file(QStringLiteral(TABLE));
        QVERIFY(file.open(QIODevice::ReadOnly));
        m_json = file.readAll();
        QVERIFY(m_it.load(m_json, true));
        QVERIFY(m_en.load(m_json, false));
    }

    // The table is written by hand: every line must be whole, and no program twice
    void theTableIsSound()
    {
        const QJsonObject root = QJsonDocument::fromJson(m_json).object();
        const QJsonObject tints = root.value("tints"_L1).toObject();
        for (const QJsonValue &tint : tints) {
            QVERIFY(QColor(tint.toString()).isValid());
        }
        QSet<QString> groups;
        const QJsonArray groupList = root.value("groups"_L1).toArray();
        for (const QJsonValue &group : groupList) {
            groups.insert(group.toObject().value("id"_L1).toString());
            for (const auto key : {"it"_L1, "en"_L1, "icon"_L1}) {
                QVERIFY(!group.toObject().value(key).toString().isEmpty());
            }
            QVERIFY(tints.contains(group.toObject().value("tint"_L1).toString()));
        }
        QCOMPARE(groups.size(), 9);
        QVERIFY(groups.contains(QLatin1String(Ng::TechnicalGroup)));

        QSet<QString> ids;
        const QJsonArray programs = root.value("programs"_L1).toArray();
        QVERIFY(programs.size() > 300);
        for (const QJsonValue &value : programs) {
            const QJsonObject o = value.toObject();
            const QByteArray which = QJsonDocument(o).toJson(QJsonDocument::Compact);
            QVERIFY2(groups.contains(o.value("group"_L1).toString()), which.constData());
            QVERIFY2(tints.contains(o.value("tint"_L1).toString()), which.constData());
            for (const auto key : {"it"_L1, "en"_L1}) {
                const QString text = o.value(key).toString();
                QVERIFY2(!text.isEmpty() && text.size() <= 48 && !text.endsWith(u'.'), which.constData());
            }
            QVERIFY2(!o.value("ids"_L1).toArray().isEmpty(), which.constData());
            const QJsonArray own = o.value("ids"_L1).toArray();
            for (const QJsonValue &id : own) {
                QCOMPARE(id.toString(), Ng::ProgramTable::key(id.toString() + ".desktop"_L1));
                QVERIFY2(!ids.contains(id.toString()), which.constData());
                ids.insert(id.toString());
            }
        }
        const QJsonObject folds = root.value("folds"_L1).toObject();
        for (auto it = folds.begin(); it != folds.end(); ++it) {
            QVERIFY2(ids.contains(it.key()) && ids.contains(it.value().toString()), qPrintable(it.key()));
        }
    }

    void knownPrograms()
    {
        const Ng::Program p = m_it.describe(facts(u"org.kde.kate.desktop"_s, u"Kate"_s, {u"Development"_s}));
        QVERIFY(!p.subtitle.isEmpty());
        QCOMPARE(p.name, u"Kate"_s);
        QVERIFY(p.tint.isValid());
        QVERIFY(p.subtitle != m_en.describe(facts(u"org.kde.kate.desktop"_s, u"Kate"_s)).subtitle);
        // found by the words of the other language too
        QVERIFY(p.keywords.contains(m_en.describe(facts(u"org.kde.kate.desktop"_s, u"Kate"_s)).subtitle));
    }

    void unknownPrograms_data()
    {
        QTest::addColumn<QStringList>("categories");
        QTest::addColumn<QString>("group");
        const auto row = [](const char *tag, const QStringList &categories, const char *group) {
            QTest::newRow(tag) << categories << QString::fromLatin1(group);
        };
        row("browser", {u"Network"_s, u"WebBrowser"_s}, "internet");
        row("mail, which says Office too", {u"Office"_s, u"Network"_s, u"Email"_s}, "internet");
        row("image viewer", {u"Graphics"_s, u"Viewer"_s}, "foto");
        row("music", {u"AudioVideo"_s, u"Audio"_s}, "video");
        row("code", {u"Development"_s, u"IDE"_s}, "sviluppo");
        row("game", {u"Game"_s, u"Development"_s}, "giochi");
        row("office", {u"Office"_s}, "documenti");
        row("settings", {u"Settings"_s, u"System"_s}, "sistema");
        row("tool", {u"Utility"_s}, "strumenti");
        row("terminal", {u"System"_s, u"TerminalEmulator"_s}, "strumenti");
        row("nothing", {}, "strumenti");
        row("debugger", {u"Development"_s, u"Debugger"_s}, Ng::TechnicalGroup);
    }
    void unknownPrograms()
    {
        QFETCH(QStringList, categories);
        QTEST(m_it.describe(facts(u"org.example.unheard.desktop"_s, u"Unheard"_s, categories)).group, "group");
    }

    void subtitleOfTheUnknown()
    {
        Ng::Facts f = facts(u"org.example.unheard.desktop"_s, u"Unheard"_s);
        QCOMPARE(m_it.describe(f).subtitle, QString()); // nothing rather than something invented
        f.comment = u"Does one thing."_s;
        QCOMPARE(m_it.describe(f).subtitle, u"Does one thing"_s);
        f.genericName = u"One Thing Doer"_s;
        QCOMPARE(m_it.describe(f).subtitle, u"One Thing Doer"_s);
        f.genericName = u"unheard"_s; // only the name again
        QCOMPARE(m_it.describe(f).subtitle, u"Does one thing"_s);
        f.comment = QString(200, u'x');
        QCOMPARE(m_it.describe(f).subtitle, QString());
        QCOMPARE(m_it.describe(f).tint, m_it.describe(f).tint);
        QVERIFY(m_it.describe(f).tint.isValid());
    }

    void terminalProgramsAreTechnical()
    {
        Ng::Facts f = facts(u"unheard.desktop"_s, u"Unheard"_s, {u"Utility"_s});
        f.terminal = true;
        QVERIFY(m_it.describe(f).technical);
        f.categories = {u"Game"_s};
        QVERIFY(!m_it.describe(f).technical);
    }

    void eachProgramOnce()
    {
        const auto list = m_it.arrange({facts(u"org.kde.kate.desktop"_s, u"Kate"_s), facts(u"ORG.KDE.kate.desktop"_s, u"Kate"_s), facts(u"org.kde.gwenview.desktop"_s, u"Gwenview"_s),
                                        facts({}, u"nobody"_s), facts(u"org.kde.kate.desktop"_s, u"Kate again"_s)});
        QCOMPARE(list.size(), 2);
        QCOMPARE(find(list, u"org.kde.kate.desktop"_s)->name, u"Kate"_s);
    }

    void foldedOnlyWhenBothAreThere()
    {
        const Ng::Facts ours = facts(u"dolphin-ng.desktop"_s, u"Dolphin NG"_s);
        const Ng::Facts original = facts(u"org.kde.dolphin.desktop"_s, u"Dolphin"_s);

        const auto both = m_it.arrange({original, ours});
        QCOMPARE(both.size(), 2);
        QCOMPARE(both.at(0).id, ours.id);
        QCOMPARE(both.at(0).children, QStringList({original.id}));
        QCOMPARE(both.at(1).id, original.id);
        QCOMPARE(both.at(1).parent, ours.id);
        QCOMPARE(both.at(1).group, both.at(0).group);
        QCOMPARE(both.at(1).subtitle, u"Originale di KDE"_s);

        const auto alone = m_it.arrange({original});
        QVERIFY(alone.at(0).parent.isEmpty());
        QVERIFY(alone.at(0).subtitle != u"Originale di KDE"_s);
        QVERIFY(m_it.arrange({ours}).at(0).children.isEmpty());
    }

    void inTheOrderOfTheGroups()
    {
        const auto list = m_it.arrange({facts(u"z.desktop"_s, u"zeta"_s, {u"System"_s}), facts(u"b.desktop"_s, u"Beta"_s, {u"WebBrowser"_s}), facts(u"a.desktop"_s, u"alfa"_s, {u"WebBrowser"_s}),
                                        facts(u"d.desktop"_s, u"Debug"_s, {u"Debugger"_s})});
        QStringList names;
        for (const Ng::Program &p : list) {
            names << p.name;
        }
        QCOMPARE(names, QStringList({u"alfa"_s, u"Beta"_s, u"zeta"_s, u"Debug"_s}));
    }

    void newPrograms()
    {
        const QDate today(2026, 12, 23);
        Ng::NewPrograms seen;
        QVERIFY(seen.update({u"a"_s, u"b"_s, u"c"_s}, today));
        QVERIFY(!seen.isNew(u"a"_s, today)); // the first time nothing is news
        QVERIFY(!seen.update({u"a"_s, u"b"_s, u"c"_s}, today));

        QVERIFY(seen.update({u"a"_s, u"b"_s, u"c"_s, u"d"_s}, today));
        QVERIFY(seen.isNew(u"d"_s, today));
        QCOMPARE(seen.since(u"d"_s), today);
        QVERIFY(seen.isNew(u"d"_s, today.addDays(6)));
        QVERIFY(!seen.isNew(u"d"_s, today.addDays(7)));

        // written down and read again
        Ng::NewPrograms again;
        again.load(seen.save() << u"garbage"_s << u"|x|1"_s);
        QCOMPARE(again.save(), seen.save());
        QVERIFY(again.isNew(u"d"_s, today));

        QVERIFY(again.setOpened(u"d"_s));
        QVERIFY(!again.isNew(u"d"_s, today));
        QVERIFY(!again.setOpened(u"d"_s));
        QVERIFY(!again.setOpened(u"unknown"_s));

        // gone and installed again: not news. Half of the list at once (a new system): not news either
        QVERIFY(!again.update({u"a"_s, u"b"_s}, today));
        QVERIFY(!again.update({u"a"_s, u"b"_s, u"c"_s, u"d"_s}, today));
        again.update({u"a"_s, u"b"_s, u"e"_s, u"f"_s, u"g"_s}, today);
        QVERIFY(!again.isNew(u"e"_s, today));
    }
};

QTEST_GUILESS_MAIN(ProgramTableTest)

#include "programtabletest.moc"
