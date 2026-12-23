/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filefacts.h"
#include "words.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>

#include <sys/stat.h>

using namespace Qt::StringLiterals;

namespace Ng
{
QStringList slowMountsOf(const QByteArray &mountinfo)
{
    static const QSet<QByteArray> slowTypes{"nfs", "nfs4", "cifs", "smb3", "smbfs", "autofs", "9p", "ceph", "afs", "davfs", "ncpfs", "fuse"};
    QStringList slow;
    for (const QByteArray &line : mountinfo.split('\n')) {
        const QList<QByteArray> fields = line.split(' ');
        const qsizetype dash = fields.indexOf("-");
        if (fields.size() < 5 || dash < 0 || dash + 1 >= fields.size()) {
            continue;
        }
        const QByteArray type = fields.at(dash + 1);
        if (!slowTypes.contains(type) && !type.startsWith("fuse.")) {
            continue;
        }
        QByteArray where = fields.at(4);
        where.replace("\\040", " ").replace("\\011", "\t").replace("\\134", "\\");
        slow.append(QFile::decodeName(where));
    }
    return slow;
}

QStringList slowMounts()
{
    QFile file(u"/proc/self/mountinfo"_s);
    return file.open(QIODevice::ReadOnly) ? slowMountsOf(file.readAll()) : QStringList();
}

bool isUnder(const QString &path, const QStringList &mounts)
{
    for (const QString &mount : mounts) {
        if (path == mount || path.startsWith(mount.endsWith(u'/') ? mount : mount + u'/')) {
            return true;
        }
    }
    return false;
}

FileFacts factsOf(const QString &path, const QStringList &slow, bool countChildren)
{
    FileFacts facts;
    facts.path = path;
    if (isUnder(path, slow)) {
        facts.slow = true;
        return facts;
    }
    struct stat found;
    if (::stat(QFile::encodeName(path).constData(), &found) != 0) {
        return facts;
    }
    facts.exists = true;
    facts.folder = S_ISDIR(found.st_mode);
    facts.modified = QDateTime::fromSecsSinceEpoch(found.st_mtime);
    if (facts.folder && countChildren) {
        // (up to a number: a folder with a million files is not worth the wait)
        constexpr int most = 10000;
        int n = 0;
        for (QDirIterator it(path, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System); it.hasNext() && n <= most; ++n) {
            it.next();
        }
        facts.children = n > most ? -1 : n;
    }
    return facts;
}

Badge badge(const QString &fileName)
{
    // (the families of Dolphin NG's cards; the colours are those of the mock-up)
    static const QHash<QString, QColor> colours = [] {
        QHash<QString, QColor> map;
        const auto add = [&map](const char *colour, const QStringList &extensions) {
            for (const QString &e : extensions) {
                map.insert(e, QColor(QLatin1String(colour)));
            }
        };
        add("#a9d3fa", {u"odt"_s, u"doc"_s, u"docx"_s, u"rtf"_s, u"epub"_s, u"msg"_s, u"eml"_s});
        add("#ffa99b", {u"pdf"_s, u"ps"_s});
        add("#ffc49b", {u"odp"_s, u"ppt"_s, u"pptx"_s});
        add("#a9e6b8", {u"ods"_s, u"xls"_s, u"xlsx"_s, u"csv"_s, u"tsv"_s});
        add("#d3bcf7", {u"png"_s, u"jpg"_s, u"jpeg"_s, u"gif"_s, u"webp"_s, u"svg"_s, u"bmp"_s, u"tif"_s, u"tiff"_s, u"heic"_s, u"avif"_s, u"ico"_s});
        add("#f5c0dc", {u"xcf"_s, u"kra"_s, u"mp3"_s, u"flac"_s, u"ogg"_s, u"wav"_s, u"m4a"_s, u"opus"_s, u"mp4"_s, u"mkv"_s, u"webm"_s, u"avi"_s, u"mov"_s});
        add("#f2cf94", {u"zip"_s, u"gz"_s, u"tgz"_s, u"txz"_s, u"tbz"_s, u"tzst"_s, u"xz"_s, u"bz2"_s, u"7z"_s, u"rar"_s, u"tar"_s, u"zst"_s, u"rpm"_s, u"deb"_s, u"iso"_s, u"img"_s, u"apk"_s});
        add("#a3e0d6", {u"json"_s, u"xml"_s, u"yaml"_s, u"yml"_s, u"toml"_s, u"html"_s, u"css"_s, u"js"_s, u"ts"_s, u"py"_s, u"rs"_s, u"c"_s, u"cpp"_s, u"h"_s, u"qml"_s, u"sh"_s, u"sql"_s});
        return map;
    }();
    const QString lower = fileName.toLower();
    static const QList<std::pair<QString, QString>> doubles{{u".tar.gz"_s, u"tgz"_s}, {u".tar.xz"_s, u"txz"_s}, {u".tar.bz2"_s, u"tbz"_s}, {u".tar.zst"_s, u"tzst"_s}};
    QString extension;
    for (const auto &[end, name] : doubles) {
        if (lower.endsWith(end)) {
            extension = name;
        }
    }
    if (extension.isEmpty()) {
        const qsizetype dot = lower.lastIndexOf(u'.');
        extension = dot > 0 ? lower.mid(dot + 1) : QString();
    }
    if (extension.size() > 5 || extension.contains(u' ')) {
        extension.clear();
    }
    return {extension.toUpper(), colours.value(extension, QColor(u"#cfd6e4"_s))};
}

QString folderName(const QString &path)
{
    const QString folder = path.section(u'/', 0, -2);
    if (folder == QDir::homePath()) {
        return u"Home"_s;
    }
    return folder.isEmpty() ? u"/"_s : folder.section(u'/', -1);
}
}
