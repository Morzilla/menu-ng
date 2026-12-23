/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filefacts.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class FileFactsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void slowDisksAreNotTouched()
    {
        const QByteArray mounts =
            "36 1 0:32 / / rw,relatime shared:1 - btrfs /dev/nvme0n1p3 rw\n"
            "90 36 0:60 / /mnt/nas\\040di\\040casa rw - cifs //nas/casa rw\n"
            "91 36 0:61 / /run/user/1000/doc rw - fuse.portal portal rw\n"
            "92 36 0:62 / /media/usb rw - ext4 /dev/sda1 rw\n"
            "garbage\n";
        const QStringList slow = Ng::slowMountsOf(mounts);
        QCOMPARE(slow, QStringList({u"/mnt/nas di casa"_s, u"/run/user/1000/doc"_s}));
        QVERIFY(Ng::isUnder(u"/mnt/nas di casa/foto/a.jpg"_s, slow));
        QVERIFY(!Ng::isUnder(u"/mnt/nas di casa 2/a.jpg"_s, slow));
        QVERIFY(!Ng::isUnder(u"/media/usb/a"_s, slow));

        const Ng::FileFacts facts = Ng::factsOf(u"/mnt/nas di casa/a"_s, slow);
        QVERIFY(facts.slow);
        QVERIFY(!facts.exists);
    }

    void factsOfAFile()
    {
        QTemporaryDir dir;
        for (const char *name : {"/a.txt", "/b.txt", "/.hidden"}) {
            QFile file(dir.path() + QLatin1String(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        const Ng::FileFacts folder = Ng::factsOf(dir.path(), {}, true);
        QVERIFY(folder.exists && folder.folder);
        QCOMPARE(folder.children, 2);
        const Ng::FileFacts file = Ng::factsOf(dir.path() + "/a.txt"_L1, {});
        QVERIFY(file.exists && !file.folder);
        QCOMPARE(file.children, -1);
        QVERIFY(!Ng::factsOf(dir.path() + "/gone"_L1, {}).exists);
    }

    void badge()
    {
        QCOMPARE(Ng::badge(u"relazione.ODT"_s).text, u"ODT"_s);
        QCOMPARE(Ng::badge(u"backup.tar.gz"_s).text, u"TGZ"_s);
        QCOMPARE(Ng::badge(u"Makefile"_s).text, QString());
        QCOMPARE(Ng::badge(u".bashrc"_s).text, QString());
        QCOMPARE(Ng::badge(u"v2.definitivo"_s).text, QString());
        QCOMPARE(Ng::badge(u"a.docx"_s).colour, Ng::badge(u"b.odt"_s).colour);
        QVERIFY(Ng::badge(u"a.pdf"_s).colour != Ng::badge(u"b.odt"_s).colour);
        QVERIFY(Ng::badge(u"x.unknown"_s).colour.isValid());
    }

    void folderName()
    {
        QCOMPARE(Ng::folderName(u"/a/Documenti/x.odt"_s), u"Documenti"_s);
        QCOMPARE(Ng::folderName(u"/x.odt"_s), u"/"_s);
    }
};

QTEST_GUILESS_MAIN(FileFactsTest)

#include "filefactstest.moc"
