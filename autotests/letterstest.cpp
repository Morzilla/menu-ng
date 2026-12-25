/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "letters.h"

#include <QFile>
#include <QTest>

using namespace Qt::StringLiterals;

class LettersTest : public QObject
{
    Q_OBJECT

private:
    Ng::ProgramTable m_table;
    const QLocale m_italian{QLocale::Italian, QLocale::Italy};

    static Ng::Program program(const QString &name, const QString &group = u"internet"_s)
    {
        Ng::Program p;
        p.id = name + u".desktop"_s;
        p.name = name;
        p.group = group;
        p.usual = group;
        return p;
    }
    static QList<Ng::Program> named(const QStringList &names)
    {
        QList<Ng::Program> all;
        for (const QString &name : names) {
            all.append(program(name));
        }
        return all;
    }
    static QStringList names(const Ng::ByName &all)
    {
        QStringList out;
        for (const Ng::Program &p : all.programs) {
            out << p.name;
        }
        return out;
    }
    static QStringList used(const Ng::ByName &all)
    {
        QStringList out;
        for (const Ng::Letter &letter : all.letters) {
            if (letter.count > 0) {
                out << letter.title;
            }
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

    void letter_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("letter");
        const auto row = [](const char *what, const QString &name, const QString &letter) {
            QTest::newRow(what) << name << letter;
        };
        row("plain", u"Firefox"_s, u"F"_s);
        row("small", u"digiKam"_s, u"D"_s);
        row("accent", u"Éditeur"_s, u"E"_s);
        row("small accent", u"été"_s, u"E"_s);
        row("two code points", u"E\u0301diteur"_s, u"E"_s);
        row("ring", u"Ångström"_s, u"A"_s);
        row("two marks", u"Ứng dụng"_s, u"U"_s);
        row("stroke", u"Łódź"_s, u"L"_s);
        row("small stroke", u"økonomi"_s, u"O"_s);
        row("two in one", u"æon"_s, u"A"_s);
        row("sharp s", u"ßß"_s, u"S"_s);
        row("dotless i", u"ısı"_s, u"I"_s);
        row("wide", u"Ｖｉｍ"_s, u"V"_s);
        row("digit", u"0 A.D."_s, u"#"_s);
        row("digit of another script", u"٣ abc"_s, u"#"_s);
        row("sign", u"(R) Studio"_s, u"#"_s);
        row("dot", u".NET"_s, u"#"_s);
        row("emoji", u"🎵 Music"_s, u"#"_s);
        row("empty", QString(), u"#"_s);
        row("space first", u"  Gimp"_s, u"G"_s);
        row("mark of direction", u"\u200eGimp"_s, u"G"_s);
        row("cyrillic", u"яндекс"_s, u"Я"_s);
        row("cyrillic of its own", u"Йога"_s, u"Й"_s);
        row("yo", u"ёлка"_s, u"Е"_s);
        row("greek", u"Άλφα"_s, u"Α"_s);
        row("hebrew", u"שלום"_s, u"ש"_s);
        row("chinese", u"微信"_s, u"微"_s);
        row("japanese", u"ガム"_s, u"カ"_s);
        row("georgian", u"თბილისი"_s, u"თ"_s);
        row("beyond 16 bits", u"𐐨𐐩"_s, u"𐐀"_s);
    }
    void letter()
    {
        QFETCH(QString, name);
        QFETCH(QString, letter);
        QCOMPARE(Ng::letterOf(name), letter);
    }

    void order()
    {
        const auto all = Ng::byName(named({u"zoom"_s, u"Éclair"_s, u"eagle"_s, u"Ebook"_s, u"File 10"_s, u"File 9"_s, u"7-Zip"_s, u"Zed"_s, u"Яндекс"_s, u"(x)"_s, u"ąbc"_s, u"Abd"_s}), m_italian);
        QCOMPARE(names(all), QStringList({u"(x)"_s, u"7-Zip"_s, u"ąbc"_s, u"Abd"_s, u"eagle"_s, u"Ebook"_s, u"Éclair"_s, u"File 9"_s, u"File 10"_s, u"Zed"_s, u"zoom"_s, u"Яндекс"_s}));
        QCOMPARE(used(all), QStringList({u"#"_s, u"A"_s, u"E"_s, u"F"_s, u"Z"_s, u"Я"_s}));
        // the grid has them all: "#", the alphabet, and the ones needed besides
        QCOMPARE(all.letters.size(), 28);
        QCOMPARE(all.letters.at(0), (Ng::Letter{u"az:#"_s, u"#"_s, 2}));
        QCOMPARE(all.letters.at(1).title, u"A"_s);
        QCOMPARE(all.letters.at(26).title, u"Z"_s);
        QCOMPARE(all.letters.at(2).count, 0);
        QCOMPARE(Ng::toList(all.letters).at(5).toMap(), (QVariantMap{{u"group"_s, u"az:E"_s}, {u"title"_s, u"E"_s}, {u"total"_s, 3}}));
        QCOMPARE(Ng::byName({}, m_italian).letters.size(), 27);
        QVERIFY(Ng::letterLines(Ng::byName({}, m_italian), 2, {}).isEmpty());
    }

    // The language decides: in Estonian the Z comes after the S
    void orderOfTheLanguage()
    {
        const QList<Ng::Program> programs = named({u"Tux"_s, u"Zed"_s, u"Skype"_s});
        QCOMPARE(used(Ng::byName(programs, m_italian)), QStringList({u"S"_s, u"T"_s, u"Z"_s}));
        QCOMPARE(used(Ng::byName(programs, QLocale(QLocale::Estonian))), QStringList({u"S"_s, u"Z"_s, u"T"_s}));
    }

    void everyProgramOnce()
    {
        const auto facts = [](const char *id, const char *name, const char *category) {
            Ng::Facts f;
            f.id = QString::fromLatin1(id);
            f.name = QString::fromLatin1(name);
            f.categories = {QString::fromLatin1(category)};
            return f;
        };
        const QList<Ng::Program> programs = m_table.arrange({facts("w1.desktop", "Web", "WebBrowser"), facts("d2.desktop", "Draw", "Graphics"), facts("dolphin-ng.desktop", "Dolphin NG", ""),
                                                             facts("org.kde.dolphin.desktop", "Dolphin", ""), facts("d.desktop", "Debug", "Debugger")});
        const auto all = Ng::byName(programs, m_italian);
        QCOMPARE(all.programs.size(), programs.size());

        // the technical one is among the others, the KDE original is folded and not counted
        const auto lines = Ng::letterLines(all, 2, {});
        QStringList kinds;
        int sum = 0;
        for (const Ng::Line &line : lines) {
            kinds << line.kind;
            sum += line.count;
        }
        QCOMPARE(kinds, QStringList({u"header"_s, u"row"_s, u"row"_s, u"header"_s, u"row"_s}));
        QCOMPARE(sum, 4);
        QCOMPARE(lines.at(0).title, u"D"_s);
        QCOMPARE(lines.at(0).group, u"az:D"_s);
        QCOMPARE(Ng::keys(lines), QStringList({u"d.desktop"_s, u"dolphin-ng.desktop"_s, u"d2.desktop"_s, u"w1.desktop"_s}));

        const auto open = Ng::letterLines(all, 2, {u"dolphin-ng.desktop"_s});
        QCOMPARE(open.size(), 6);
        QCOMPARE(open.at(2).kind, u"child"_s);
        QCOMPARE(open.at(2).group, u"az:D"_s);

        // the arrows go from a letter to the next
        QCOMPARE(Ng::step(lines, u"d2.desktop"_s, 0, 1), u"w1.desktop"_s);
        QCOMPARE(Ng::step(lines, u"d.desktop"_s, 0, -1), QString());
    }

    // From the groups to the letters and back in the model of the page
    void bothWays()
    {
        const QList<Ng::Program> programs = named({u"Beta"_s, u"Alfa"_s, u"Zeta"_s});
        const auto groups = Ng::programLines(programs, m_table.groups(), 2, {}, false);
        const auto letters = Ng::letterLines(Ng::byName(programs, m_italian), 2, {});
        LinesModel model;
        model.setLines(groups);
        model.setLines(letters);
        QCOMPARE(model.count(), letters.size());
        QCOMPARE(model.firstKeyOf(u"az:B"_s), u"Beta.desktop"_s);
        QCOMPARE(model.titleOfGroup(u"az:Z"_s), u"Z"_s);
        QCOMPARE(model.rowOfGroup(u"az:C"_s), -1);
        QCOMPARE(model.rowOfGroup(u"internet"_s), -1);
        model.setLines(groups);
        QCOMPARE(model.count(), groups.size());
        QCOMPARE(model.rowOfGroup(u"internet"_s), 0);
    }
};

QTEST_GUILESS_MAIN(LettersTest)

#include "letterstest.moc"
