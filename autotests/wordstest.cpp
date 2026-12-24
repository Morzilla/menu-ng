/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "words.h"

#include <QLocale>
#include <QTest>

using namespace Qt::StringLiterals;

class WordsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QLocale::setDefault(QLocale::c());
    }

    void plainKeepsTheLength()
    {
        for (const QString &text : {u"Perché È così"_s, u"Žluťoučký"_s, u"日本語 İ ß"_s}) {
            QCOMPARE(Ng::plain(text).size(), text.size());
        }
        QCOMPARE(Ng::plain(u"Perché È così"_s), u"perche e cosi"_s);
    }

    void rank_data()
    {
        QTest::addColumn<QString>("typed");
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("subtitle");
        QTest::addColumn<QStringList>("keywords");
        QTest::addColumn<int>("rank");
        const auto row = [](const char *tag, const char *typed, const char *name, const char *subtitle, const QStringList &keywords, int rank) {
            QTest::newRow(tag) << QString::fromUtf8(typed) << QString::fromUtf8(name) << QString::fromUtf8(subtitle) << keywords << rank;
        };
        row("exact", "kate", "Kate", "", {}, Ng::ExactName);
        row("spaces", "  libre   office ", "Libre Office", "", {}, Ng::ExactName);
        row("start", "fire", "Firefox", "", {}, Ng::NameStart);
        row("word", "writer", "LibreOffice Writer", "", {}, Ng::NameWord);
        row("inside", "office", "LibreOffice Writer", "", {}, Ng::NameInside);
        row("accent", "perche", "Perché", "", {}, Ng::ExactName);
        row("subtitle", "testi", "Kate", "Scrivere testi", {}, Ng::Subtitle);
        row("subtitle, not inside a word", "esti", "Kate", "Scrivere testi", {}, Ng::NoMatch);
        row("subtitle, too short", "te", "Writer", "Scrivere testi", {}, Ng::NameInside);
        row("too short for a subtitle", "sc", "Kate", "Scrivere testi", {}, Ng::NoMatch);
        row("keyword", "browser", "Firefox", "Navigare", {u"Web Browser"_s}, Ng::Keyword);
        row("a word that starts so", "brow", "Firefox", "", {u"Web Browser"_s}, Ng::KeywordStart);
        row("subtitle, start", "scriv", "Kate", "Scrivere testi", {}, Ng::SubtitleStart);
        row("by chance in a name, meant in the subtitle", "posta", "Impostazioni", "La posta", {}, Ng::Subtitle);
        row("by chance only", "posta", "Impostazioni NG", "", {}, Ng::NameInside);
        row("singular for plural", "stampante", "Stampanti", "", {}, Ng::SameName);
        row("plural for singular", "screens", "Screen", "", {}, Ng::SameName);
        row("a word of the name", "stampante", "Le stampanti", "", {}, Ng::NameNear);
        row("not the same word", "stampante", "Stampa tutto", "", {}, Ng::NoMatch);
        row("short words are taken as they are", "casa", "Caso", "", {}, Ng::NoMatch);
        row("two words, name and subtitle", "kate testi", "Kate", "Scrivere testi", {}, Ng::Subtitle);
        row("one of two is missing", "kate foto", "Kate", "Scrivere testi", {}, Ng::NoMatch);
        row("nothing typed", "   ", "Kate", "", {}, Ng::NoMatch);
        row("no name", "kate", "", "", {}, Ng::NoMatch);
    }
    void rank()
    {
        QFETCH(QString, typed);
        QFETCH(QString, name);
        QFETCH(QString, subtitle);
        QFETCH(QStringList, keywords);
        QTEST(Ng::rank(Ng::Typed(typed), Ng::Findable({name}, subtitle, keywords)), "rank");
    }

    void whatIsMeant()
    {
        using enum Ng::Kind;
        using Ng::score;
        // "posta": the mail program, not the settings with those letters in the middle
        QVERIFY(score(Program, Ng::Subtitle) < score(Program, Ng::NameInside));
        // "spegni": the command, not the page about sessions
        QVERIFY(score(Command, Ng::ExactName) < score(Page, Ng::Keyword));
        QVERIFY(score(Command, Ng::ExactName) < score(Program, Ng::Subtitle));
        // "word": the program, not the page with that hidden word
        QVERIFY(score(Program, Ng::Keyword) < score(Page, Ng::Keyword));
        // "stampante": the page of the printers, not one that only knows the word
        QVERIFY(score(Page, Ng::NameNear) < score(Page, Ng::Keyword));
        // "musica": the player, not the folder; but the folder before a page that only knows the word
        QVERIFY(score(Program, Ng::Subtitle) < score(Folder, Ng::ExactName));
        QVERIFY(score(Folder, Ng::ExactName) < score(Page, Ng::Subtitle));
        // "screenshot": the program that takes them, not one of them
        QVERIFY(score(Program, Ng::Keyword) < score(File, Ng::NameStart));
        // "kate": sure as soon as it is there
        QVERIFY(score(Program, Ng::NameNear) <= Ng::SureScore);
        QVERIFY(score(Page, Ng::NameStart) <= Ng::SureScore);
        QVERIFY(score(Program, Ng::Subtitle) > Ng::SureScore);
        // "schermo": the page "Schermi" before "Schermo tattile"
        QVERIFY(score(Page, Ng::SameName) < score(Page, Ng::NameStart));
        // "rete": the page of the network, not a bookmark called so
        QVERIFY(score(Page, Ng::NameNear) < score(Other, Ng::ExactName));
        QVERIFY(score(File, Ng::ExactName) <= Ng::ExactScore);
        QVERIFY(score(File, Ng::NoMatch) > score(File, Ng::NameInside));
    }

    void theBestOfTwoNames()
    {
        QCOMPARE(Ng::rank(Ng::Typed(u"system monitor"_s), Ng::Findable({u"System Monitor NG"_s, u"System Monitor"_s}, {})), int(Ng::ExactName));
    }

    void marked()
    {
        const auto mark = [](const QString &text, const QString &typed) {
            return Ng::marked(text, typed, u"["_s, u"]"_s);
        };
        QCOMPARE(mark(u"LibreOffice Writer"_s, u"writer"_s), u"LibreOffice [Writer]"_s);
        QCOMPARE(mark(u"Perché no"_s, u"perche"_s), u"[Perché] no"_s);
        QCOMPARE(mark(u"preventivo marzo"_s, u"marzo prev"_s), u"[prev]entivo [marzo]"_s);
        QCOMPARE(mark(u"a preventivo prev"_s, u"prev"_s), u"a [prev]entivo prev"_s);
        QCOMPARE(mark(u"Stampanti"_s, u"stampante"_s), u"[Stampant]i"_s);
        // the name of a file is text, not markup
        QCOMPARE(mark(u"<b>x</b> & y"_s, u"y"_s), u"&lt;b&gt;x&lt;/b&gt; &amp; [y]"_s);
        QCOMPARE(mark(u"Kate"_s, {}), u"Kate"_s);
        QCOMPARE(mark({}, u"kate"_s), QString());
    }

    void greeting()
    {
        QCOMPARE(Ng::greeting(8, true), u"Buongiorno"_s);
        QCOMPARE(Ng::greeting(12, true), u"Buongiorno"_s);
        QCOMPARE(Ng::greeting(12, false), u"Good afternoon"_s);
        QCOMPARE(Ng::greeting(13, true), u"Buon pomeriggio"_s);
        QCOMPARE(Ng::greeting(18, true), u"Buonasera"_s);
        QCOMPARE(Ng::greeting(3, false), u"Good evening"_s);
        QCOMPARE(Ng::greeting(5, false), u"Good morning"_s);
    }

    void today()
    {
        // (whatever language the computer counts its days in)
        QCOMPARE(Ng::today(QDate(2026, 12, 24), true), u"giovedì 24 dicembre"_s);
        QCOMPARE(Ng::today(QDate(2026, 12, 24), false), u"Thursday 24 December"_s);
    }

    void ago()
    {
        const QDateTime now(QDate(2026, 12, 23), QTime(15, 0));
        const auto it = [&now](const QDateTime &when) {
            return Ng::ago(when, now, true);
        };
        QCOMPARE(it({}), QString());
        QCOMPARE(it(now.addSecs(-20)), u"adesso"_s);
        QCOMPARE(it(now.addSecs(-60)), u"un minuto fa"_s);
        QCOMPARE(it(now.addSecs(-600)), u"10 minuti fa"_s);
        QCOMPARE(it(now.addSecs(-3700)), u"un'ora fa"_s);
        QCOMPARE(it(now.addSecs(-3 * 3600)), u"3 ore fa"_s);
        QCOMPARE(it(now.addDays(-1)), u"ieri"_s);
        QCOMPARE(it(now.addDays(-2)), u"lunedì"_s);
        QCOMPARE(it(now.addDays(-11)), u"12 dicembre"_s);
        QCOMPARE(it(now.addYears(-2)), u"23 dicembre 2024"_s);
        // from the future (a clock that was wrong): its date, never "adesso"
        QCOMPARE(it(now.addDays(3)), u"26 dicembre"_s);
        // just after midnight, two hours ago is not "yesterday"
        const QDateTime night(QDate(2026, 12, 23), QTime(0, 30));
        QCOMPARE(Ng::ago(night.addSecs(-7200), night, true), u"2 ore fa"_s);
        QCOMPARE(Ng::ago(now.addSecs(-600), now, false), u"10 minutes ago"_s);
    }

    void bytes()
    {
        QCOMPARE(Ng::bytes(0), u"0 B"_s);
        QCOMPARE(Ng::bytes(247'900'000'000), u"247 GB"_s);
        QCOMPARE(Ng::bytes(9'480'000'000), u"9.4 GB"_s);
        QCOMPARE(Ng::bytes(2'000'000'000'000), u"2 TB"_s);
        QCOMPARE(Ng::bytes(-1), u"0 B"_s);
    }

    void sum()
    {
        QCOMPARE(Ng::sum(u"15% di 240"_s), u"15% * 240"_s);
        QCOMPARE(Ng::sum(u" 7,5 % of 80 "_s), u"7,5% * 80"_s);
        QCOMPARE(Ng::sum(u"due di picche"_s), u"due di picche"_s);
    }

    void nothingMovesUnderTheSelection()
    {
        QCOMPARE(Ng::keepOrder({u"a"_s, u"b"_s}, {u"z"_s, u"b"_s, u"a"_s}), QStringList({u"a"_s, u"b"_s, u"z"_s}));
        QCOMPARE(Ng::keepOrder({u"a"_s, u"b"_s}, {u"b"_s, u"b"_s}), QStringList({u"b"_s}));
        QCOMPARE(Ng::keepOrder({}, {u"c"_s, u"a"_s}), QStringList({u"c"_s, u"a"_s}));
    }
};

QTEST_GUILESS_MAIN(WordsTest)

#include "wordstest.moc"
