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
            QVERIFY(QFile::exists(QStringLiteral(TABLE).section(u'/', 0, -2) + "/icons/ngmenu-"_L1 + group.toObject().value("icon"_L1).toString().section(u':', 1) + ".svg"_L1));
        }
        QCOMPARE(groups.size(), 12);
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
        row("browser with mail", {u"Network"_s, u"Email"_s, u"WebBrowser"_s}, "internet");
        row("mail, which says Office too", {u"Office"_s, u"Network"_s, u"Email"_s}, "posta");
        row("messages", {u"Network"_s, u"InstantMessaging"_s}, "posta");
        row("chat", {u"Network"_s, u"Chat"_s}, "posta");
        row("meetings", {u"AudioVideo"_s, u"Network"_s, u"VideoConference"_s}, "posta");
        row("downloads", {u"Network"_s, u"FileTransfer"_s, u"P2P"_s}, "internet");
        row("vpn", {u"Network"_s, u"Utility"_s}, "internet");
        row("another computer", {u"Network"_s, u"RemoteAccess"_s, u"System"_s}, "telefono");
        row("file manager", {u"System"_s, u"FileTools"_s, u"FileManager"_s}, "file");
        row("disks", {u"System"_s, u"Filesystem"_s, u"Settings"_s}, "file");
        row("archives", {u"Utility"_s, u"Archiving"_s, u"Compression"_s}, "file");
        row("discs", {u"AudioVideo"_s, u"DiscBurning"_s}, "file");
        row("calculator", {u"Utility"_s, u"Calculator"_s, u"Science"_s}, "accessori");
        row("learning", {u"Education"_s, u"Science"_s}, "accessori");
        row("text", {u"Utility"_s, u"TextEditor"_s}, "documenti");
        row("translations", {u"Development"_s, u"Office"_s, u"Translation"_s}, "sviluppo");
        row("image viewer", {u"Graphics"_s, u"Viewer"_s}, "foto");
        row("music", {u"AudioVideo"_s, u"Audio"_s}, "video");
        row("code", {u"Development"_s, u"IDE"_s}, "sviluppo");
        row("game", {u"Game"_s, u"Development"_s}, "giochi");
        row("office", {u"Office"_s}, "documenti");
        row("settings", {u"Settings"_s, u"System"_s}, "sistema");
        row("tool", {u"Utility"_s}, "accessori");
        row("terminal", {u"System"_s, u"TerminalEmulator"_s}, "sistema");
        row("nothing", {}, "accessori");
        row("system tool", {u"System"_s, u"Utility"_s}, "sistema");
        row("manual", {u"Utility"_s, u"Documentation"_s}, "accessori");
        row("PDF editor", {u"Office"_s, u"Graphics"_s}, "documenti");
        row("PDF viewer", {u"Office"_s, u"Viewer"_s, u"Graphics"_s, u"2DGraphics"_s, u"VectorGraphics"_s}, "documenti");
        row("drawing, which says Office too", {u"Graphics"_s, u"VectorGraphics"_s, u"Office"_s}, "foto");
        row("photos, which say Office too", {u"Graphics"_s, u"Photography"_s, u"Office"_s, u"Viewer"_s}, "foto");
        row("debugger", {u"Development"_s, u"Debugger"_s}, Ng::TechnicalGroup);
        row("editor that debugs", {u"Development"_s, u"IDE"_s, u"Debugger"_s, u"Education"_s}, "sviluppo");
        row("emulator that debugs", {u"Game"_s, u"Emulator"_s, u"Debugger"_s}, "giochi");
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

    // What the user has been shown and has agreed to
    void whereThingsAre()
    {
        const QList<std::pair<QString, QStringList>> agreed{
            {u"internet"_s, {u"brave-browser"_s, u"org.mozilla.firefox"_s, u"org.kde.akregator"_s, u"org.qbittorrent.qBittorrent"_s}},
            {u"posta"_s, {u"org.kde.kmail2"_s, u"org.kde.kontact"_s, u"org.kde.kaddressbook"_s, u"org.telegram.desktop"_s, u"com.slack.Slack"_s, u"com.github.IsmaelMartinez.teams_for_linux"_s, u"org.kde.neochat"_s}},
            {u"documenti"_s, {u"libreoffice-writer"_s, u"libreoffice-calc"_s, u"ai.storyteller.gridcraft"_s, u"org.kde.okular"_s, u"org.kde.korganizer"_s, u"org.kde.kwrite"_s, u"org.kde.skanpage"_s}},
            {u"foto"_s, {u"org.kde.gwenview"_s, u"org.kde.kolourpaint"_s, u"org.kde.kamoso"_s, u"org.kde.spectacle"_s}},
            {u"video"_s, {u"org.kde.elisa"_s, u"vlc"_s, u"org.kde.dragonplayer"_s}},
            {u"giochi"_s, {u"org.kde.kmahjongg"_s, u"org.kde.kmines"_s, u"org.kde.kpat"_s}},
            {u"file"_s, {u"dolphin-ng"_s, u"org.kde.ark"_s, u"org.kde.kfind"_s, u"org.kde.filelight"_s, u"org.kde.partitionmanager"_s, u"org.fedoraproject.MediaWriter"_s}},
            {u"telefono"_s, {u"org.kde.kdeconnect.app"_s, u"org.kde.kdeconnect.sms"_s, u"org.kde.krdc"_s, u"org.kde.krfb"_s}},
            {u"accessori"_s, {u"org.kde.kcalc"_s, u"org.kde.plasma.emojier"_s, u"org.kde.kcharselect"_s, u"org.kde.qrca"_s, u"org.kde.kwalletmanager"_s, u"org.kde.kmouth"_s}},
            {u"sviluppo"_s, {u"com.microsoft.VSCode"_s, u"qt6-designer"_s, u"qt6-linguist"_s}},
            {u"sistema"_s, {u"org.ng.settings"_s, u"org.ng.systemmonitor"_s, u"org.kde.discover"_s, u"org.kde.konsole"_s, u"firewall-config"_s, u"org.kde.kinfocenter"_s, u"org.kde.khelpcenter"_s}},
            {u"tecnici"_s, {u"org.kde.kjournaldbrowser"_s, u"org.kde.headerthemeeditor"_s, u"org.kde.akonadiimportwizard"_s}},
        };
        QStringList order;
        for (const auto &[group, ids] : agreed) {
            order << group;
            for (const QString &id : ids) {
                const Ng::Program p = m_it.describe(facts(id + ".desktop"_L1, id));
                QVERIFY2(p.group == group, qPrintable(id + u' ' + p.group));
                QCOMPARE(p.technical, group == "tecnici"_L1);
            }
        }
        QStringList own;
        for (const Ng::Group &group : m_it.groups()) {
            own << group.id;
        }
        QCOMPARE(own, order);
    }

    void movedByTheUser()
    {
        const QList<Ng::Facts> some{facts(u"org.kde.Kate.desktop"_s, u"Kate"_s), facts(u"dolphin-ng.desktop"_s, u"Dolphin NG"_s), facts(u"org.kde.dolphin.desktop"_s, u"Dolphin"_s),
                                    facts(u"org.kde.kjournaldbrowser.desktop"_s, u"Journal"_s)};
        const auto list = m_it.arrange(some,
                                       {{u"org.kde.kate"_s, u"tecnici"_s},
                                        {u"dolphin-ng"_s, u"internet"_s},
                                        {u"org.kde.dolphin"_s, u"giochi"_s},
                                        {u"org.kde.kjournaldbrowser"_s, u"sistema"_s},
                                        {u"not.installed"_s, u"foto"_s}});
        QCOMPARE(list.size(), 4);
        const Ng::Program *kate = find(list, u"org.kde.Kate.desktop"_s);
        QCOMPARE(kate->group, u"tecnici"_s);
        QCOMPARE(kate->usual, u"sviluppo"_s);
        QVERIFY(kate->technical);
        QVERIFY(!find(list, u"org.kde.kjournaldbrowser.desktop"_s)->technical);
        // the original goes with its NG version, wherever it had been put when it was alone
        QCOMPARE(list.at(0).id, u"dolphin-ng.desktop"_s);
        QCOMPARE(list.at(1).id, u"org.kde.dolphin.desktop"_s);
        QCOMPARE(list.at(1).group, u"internet"_s);

        // a group of another version of the table
        QCOMPARE(m_it.arrange(some, {{u"org.kde.kate"_s, u"strumenti"_s}, {u"dolphin-ng"_s, {}}}), m_it.arrange(some));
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
