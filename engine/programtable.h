/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// What each program is for: its group, a subtitle in plain words, whether it is a technical tool, and which KDE
// original stands behind its NG version. From data/programs.json for the known ones, from their categories for the
// others. Pure: it is given the facts of the desktop files and touches nothing.

#pragma once

#include <QColor>
#include <QDate>
#include <QHash>
#include <QList>
#include <QStringList>

namespace Ng
{
/** What a desktop file says. */
struct Facts {
    QString id; // "org.kde.kate.desktop"
    QString name;
    QString genericName;
    QString comment;
    QString icon;
    QString path; // of the desktop file
    QStringList categories;
    QStringList keywords;
    bool terminal = false;
};

struct Program {
    QString id;
    QString name; // as shown, may be shorter than the program's own
    QString fullName;
    QString subtitle; // may be empty
    QString group; // a Group's id
    QString usual; // the group it is in when nobody has moved it
    QString icon;
    QString path;
    QString parent; // the id of the NG version this one is folded under
    QStringList children; // the ids of those folded under this one
    QStringList keywords; // everything else it can be found by
    QColor tint; // of the tile, for a one-colour icon
    bool technical = false;
    bool isNew = false;

    bool operator==(const Program &) const = default;
};

struct Group {
    QString id;
    QString title;
    QString icon;
    QColor tint;
};

inline constexpr char TechnicalGroup[] = "tecnici";

class ProgramTable
{
public:
    /** The table compiled in, read once. */
    static const ProgramTable &self();

    bool load(const QByteArray &json, bool inItalian);

    QList<Group> groups() const;
    Group group(const QString &id) const;

    /** Every program once, in the order of the groups and by name within one; the folded ones follow their NG version.
     *  `moved`: the groups the user has chosen, by key(); one that does not exist any more is not looked at. */
    QList<Program> arrange(const QList<Facts> &facts, const QHash<QString, QString> &moved = {}) const;

    Program describe(const Facts &facts) const;
    int size() const;

    /** The key of the table for a desktop file: lower case, without ".desktop". */
    static QString key(const QString &id);

private:
    struct Entry {
        QString group;
        QString subtitle;
        QString name;
        QStringList otherWords; // the subtitle in the other language, and what else people call it: searched too
        QColor tint;
        bool technical = false;
    };
    static QString groupFor(const Facts &facts);
    static QString subtitleFor(const Facts &facts);
    static bool looksTechnical(const Facts &facts);

    QList<Group> m_groups;
    QHash<QString, Entry> m_entries;
    QHash<QString, QString> m_folds;
    QHash<QString, QColor> m_tints;
    bool m_italian = false;
};

/** Which programs are new: seen for the first time in the last days, and not opened since. */
class NewPrograms
{
public:
    static constexpr int Days = 7;
    struct Entry {
        QDate since; // invalid: here before we started looking
        bool opened = false;
    };

    /** The programs that are there now. Returns whether anything is to be written down. */
    bool update(const QStringList &ids, const QDate &today);
    bool setOpened(const QString &id);
    bool isNew(const QString &id, const QDate &today) const;
    QDate since(const QString &id) const;

    /** "id|2026-12-23|0", one for each. */
    QStringList save() const;
    void load(const QStringList &lines);

private:
    QHash<QString, Entry> m_entries;
};
}
