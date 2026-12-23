/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// What the disk says of a file. For the worker threads only, except badge() and folderName().

#pragma once

#include <QColor>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace Ng
{
struct FileFacts {
    QString path;
    bool slow = false; // on a network or similar disk: not looked at, nothing below is known
    bool exists = false;
    bool folder = false;
    QDateTime modified;
    int children = -1; // of a folder; -1: not counted
};

/** The mount points where asking may hang: network disks, FUSE, automounts not mounted yet. */
QStringList slowMounts();
QStringList slowMountsOf(const QByteArray &mountinfo);
bool isUnder(const QString &path, const QStringList &mounts);

FileFacts factsOf(const QString &path, const QStringList &slow, bool countChildren = false);

/** The mark on a card, as Dolphin NG's: "ODT", and the colour of its family. For dark text on it. */
struct Badge {
    QString text;
    QColor colour;
};
Badge badge(const QString &fileName);

/** The folder a file is in, as one calls it: "Home", "Documents" (translated by the system), or its name. */
QString folderName(const QString &path);
}
