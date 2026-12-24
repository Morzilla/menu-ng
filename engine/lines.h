/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// A page as lines, for one ListView: a header, a row of cells side by side, a row of folded cells. The two pages with
// many things (all the programs, the search) are made of it, so the arrows move the same way in both.

#pragma once

#include <QAbstractListModel>
#include <QStringList>
#include <QVariantMap>
#include <QtQmlIntegration>

#include "programtable.h"

namespace Ng
{
struct Line {
    QString kind; // "header", "row", "child", "technical"
    QString group;
    QString title;
    int count = 0;
    bool expanded = false;
    QVariantList cells; // maps with a "key"; an empty map is a gap
    bool last = false; // of the rows under one header: the glass they lie on ends here (set by the model)

    bool operator==(const Line &) const = default;
};

/** The cell reached from `key` with one press of an arrow: the same key at an edge, empty above the first line. */
QString step(const QList<Line> &lines, const QString &key, int dx, int dy);
QStringList keys(const QList<Line> &lines);

QVariantMap toMap(const Program &program);

/** All the programs: groups in order, `columns` cells side by side, the folded ones of `open` under their NG version, the
 *  technical ones behind a line of their own, listed when `technicalOpen`. Empty groups are left out. */
QList<Line> programLines(const QList<Program> &programs, const QList<Group> &groups, int columns, const QStringList &open, bool technicalOpen);

/** With `last` set where the rows under a header end. */
QList<Line> withEnds(QList<Line> lines);
}

class LinesModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Of the engine")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    /** Another one each time the lines change: for what asks rowOfGroup() and the like. */
    Q_PROPERTY(int version READ version NOTIFY linesChanged)

public:
    enum Roles {
        LineRole = Qt::UserRole + 1,
        GroupRole,
        TitleRole,
        CountRole,
        ExpandedRole,
        CellsRole,
        LastRole,
    };
    Q_ENUM(Roles)

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const;
    int version() const;

    /** Only the lines that differ are told, so that the view keeps its place. */
    void setLines(const QList<Ng::Line> &lines);
    const QList<Ng::Line> &lines() const;

    /** The key reached with an arrow: the same at an edge, empty going up from the first line. */
    Q_INVOKABLE QString step(const QString &key, int dx, int dy) const;
    Q_INVOKABLE QString firstKey() const;
    Q_INVOKABLE QString lastKey() const;
    /** The program after this one in its group, or the one before: where to go when it leaves. Else the next of all. */
    Q_INVOKABLE QString beside(const QString &key) const;
    Q_INVOKABLE bool contains(const QString &key) const;
    Q_INVOKABLE int rowOf(const QString &key) const;
    Q_INVOKABLE int rowOfGroup(const QString &group) const;
    Q_INVOKABLE QString groupAt(int row) const;
    Q_INVOKABLE QString titleOfGroup(const QString &group) const;
    /** The first cell of a group. */
    Q_INVOKABLE QString firstKeyOf(const QString &group) const;
    Q_INVOKABLE QVariantMap cell(const QString &key) const;

Q_SIGNALS:
    void countChanged();
    void linesChanged();

private:
    void replace(qsizetype at, qsizetype size, const QList<Ng::Line> &lines);

    QList<Ng::Line> m_lines;
    int m_version = 0;
};
