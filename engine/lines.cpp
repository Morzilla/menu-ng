/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "lines.h"

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Ng
{
static QString keyAt(const Line &line, int column)
{
    return line.cells.value(column).toMap().value(u"key"_s).toString();
}

static std::pair<int, int> find(const QList<Line> &lines, const QString &key)
{
    for (int row = 0; row < lines.size() && !key.isEmpty(); ++row) {
        for (int column = 0; column < lines.at(row).cells.size(); ++column) {
            if (keyAt(lines.at(row), column) == key) {
                return {row, column};
            }
        }
    }
    return {-1, -1};
}

QString step(const QList<Line> &lines, const QString &key, int dx, int dy)
{
    const auto [row, column] = find(lines, key);
    if (row < 0) {
        const QStringList all = keys(lines);
        return all.isEmpty() ? QString() : all.constFirst();
    }
    if (dx != 0) {
        for (int c = column + dx; c >= 0 && c < lines.at(row).cells.size(); c += dx) {
            if (const QString k = keyAt(lines.at(row), c); !k.isEmpty()) {
                return k;
            }
        }
        return key;
    }
    for (int r = row + dy; dy != 0 && r >= 0 && r < lines.size(); r += dy) {
        // the same column, or the nearest one that has something
        QString nearest;
        int distance = 1000;
        for (int c = 0; c < lines.at(r).cells.size(); ++c) {
            const QString k = keyAt(lines.at(r), c);
            if (!k.isEmpty() && std::abs(c - column) < distance) {
                distance = std::abs(c - column);
                nearest = k;
            }
        }
        // (a folded one belongs to the cell above it: from the other column one passes by)
        if (!nearest.isEmpty() && !(lines.at(r).kind == "child"_L1 && distance > 0)) {
            return nearest;
        }
    }
    return dy < 0 ? QString() : key;
}

QStringList keys(const QList<Line> &lines)
{
    QStringList all;
    for (const Line &line : lines) {
        for (int c = 0; c < line.cells.size(); ++c) {
            if (const QString k = keyAt(line, c); !k.isEmpty()) {
                all.append(k);
            }
        }
    }
    return all;
}

QVariantMap toMap(const Program &p)
{
    return {{u"key"_s, p.id},
            {u"id"_s, p.id},
            {u"name"_s, p.name},
            {u"subtitle"_s, p.subtitle},
            {u"icon"_s, p.icon},
            {u"tint"_s, p.tint},
            {u"group"_s, p.group},
            {u"technical"_s, p.technical},
            {u"isNew"_s, p.isNew},
            {u"parentId"_s, p.parent},
            {u"children"_s, p.children},
            {u"path"_s, p.path}};
}

QList<Line> programLines(const QList<Program> &programs, const QList<Group> &groups, int columns, const QStringList &open, bool technicalOpen)
{
    columns = std::max(columns, 1);
    QHash<QString, const Program *> byId;
    for (const Program &p : programs) {
        byId.insert(p.id, &p);
    }
    QList<Line> lines;
    for (const Group &group : groups) {
        QList<const Program *> own;
        for (const Program &p : programs) {
            if (p.group == group.id && p.parent.isEmpty()) {
                own.append(&p);
            }
        }
        if (own.isEmpty()) {
            continue;
        }
        const bool technical = group.id == QLatin1String(TechnicalGroup);
        if (technical) {
            const QVariantMap card{{u"key"_s, u"technical"_s}, {u"name"_s, group.title}, {u"icon"_s, group.icon}, {u"tint"_s, group.tint}};
            lines.append({u"technical"_s, group.id, group.title, int(own.size()), technicalOpen, {card}});
            if (!technicalOpen) {
                continue;
            }
        } else {
            lines.append({u"header"_s, group.id, group.title, int(own.size()), true, {}});
        }
        for (int from = 0; from < own.size(); from += columns) {
            Line row{u"row"_s, group.id, {}, 0, false, {}};
            QList<QStringList> folded;
            qsizetype deepest = 0;
            for (int i = from; i < std::min<int>(from + columns, own.size()); ++i) {
                QVariantMap cell = toMap(*own.at(i));
                const bool isOpen = !own.at(i)->children.isEmpty() && open.contains(own.at(i)->id);
                cell.insert(u"open"_s, isOpen);
                row.cells.append(cell);
                folded.append(isOpen ? own.at(i)->children : QStringList());
                deepest = std::max(deepest, folded.constLast().size());
            }
            lines.append(row);
            for (qsizetype level = 0; level < deepest; ++level) {
                Line child{u"child"_s, group.id, {}, 0, false, {}};
                for (const QStringList &ids : std::as_const(folded)) {
                    const Program *p = byId.value(ids.value(level));
                    child.cells.append(p ? toMap(*p) : QVariantMap());
                }
                lines.append(child);
            }
        }
    }
    return lines;
}

QList<Line> withEnds(QList<Line> lines)
{
    const auto onGlass = [&lines](qsizetype row) {
        return row < lines.size() && (lines.at(row).kind == "row"_L1 || lines.at(row).kind == "child"_L1);
    };
    for (qsizetype row = 0; row < lines.size(); ++row) {
        lines[row].last = onGlass(row) && !onGlass(row + 1);
    }
    return lines;
}
}

int LinesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_lines.size();
}

int LinesModel::count() const
{
    return m_lines.size();
}

QVariant LinesModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Ng::Line &line = m_lines.at(index.row());
    switch (role) {
    case LineRole:
        return line.kind;
    case GroupRole:
        return line.group;
    case Qt::DisplayRole:
    case TitleRole:
        return line.title;
    case CountRole:
        return line.count;
    case ExpandedRole:
        return line.expanded;
    case CellsRole:
        return line.cells;
    case LastRole:
        return line.last;
    }
    return {};
}

QHash<int, QByteArray> LinesModel::roleNames() const
{
    return {{LineRole, "line"}, {GroupRole, "group"}, {TitleRole, "title"}, {CountRole, "total"}, {ExpandedRole, "expanded"}, {CellsRole, "cells"}, {LastRole, "last"}};
}

const QList<Ng::Line> &LinesModel::lines() const
{
    return m_lines;
}

void LinesModel::setLines(const QList<Ng::Line> &wanted)
{
    const QList<Ng::Line> lines = Ng::withEnds(wanted);
    if (lines == m_lines) {
        return;
    }
    const qsizetype before = m_lines.size();
    const auto endOf = [](const QList<Ng::Line> &all, qsizetype from) {
        qsizetype to = from;
        while (to < all.size() && all.at(to).group == all.at(from).group) {
            ++to;
        }
        return to;
    };
    // Group by group: a line more in one does not move those of all the groups after it. `at` is the place in both lists,
    // which are the same up to there
    qsizetype at = 0;
    while (at < lines.size() || at < m_lines.size()) {
        const bool more = at < lines.size();
        if (more && at < m_lines.size() && lines.at(at).group == m_lines.at(at).group) {
            const qsizetype to = endOf(lines, at);
            replace(at, endOf(m_lines, at) - at, lines.sliced(at, to - at));
            at = to;
            continue;
        }
        // Groups that are only in the old list go, those that are only in the new one come
        const auto isIn = [](const QList<Ng::Line> &all, qsizetype from, const QString &group) {
            return std::any_of(all.cbegin() + from, all.cend(), [&group](const Ng::Line &line) {
                return line.group == group;
            });
        };
        qsizetype to = at;
        while (to < m_lines.size() && !isIn(lines, at, m_lines.at(to).group)) {
            ++to;
        }
        if (to > at) {
            replace(at, to - at, {});
            continue;
        }
        to = at + 1;
        while (to < lines.size() && (at >= m_lines.size() || lines.at(to).group != m_lines.at(at).group)) {
            ++to;
        }
        replace(at, 0, lines.sliced(at, to - at));
        at = to;
    }
    ++m_version;
    Q_EMIT linesChanged();
    if (before != m_lines.size()) {
        Q_EMIT countChanged();
    }
}

void LinesModel::replace(qsizetype at, qsizetype size, const QList<Ng::Line> &lines)
{
    const qsizetype shorter = std::min(lines.size(), size);
    qsizetype head = 0;
    while (head < shorter && lines.at(head) == m_lines.at(at + head)) {
        ++head;
    }
    qsizetype tail = 0;
    while (tail < shorter - head && lines.at(lines.size() - 1 - tail) == m_lines.at(at + size - 1 - tail)) {
        ++tail;
    }
    const qsizetype gone = size - head - tail;
    const qsizetype come = lines.size() - head - tail;
    const qsizetype first = at + head;
    const qsizetype changed = std::min(gone, come);
    for (qsizetype i = 0; i < changed;) {
        // (only the runs that differ: a line told again is drawn again)
        qsizetype to = i;
        for (; to < changed && lines.at(head + to) != m_lines.at(first + to); ++to) {
            m_lines[first + to] = lines.at(head + to);
        }
        if (to > i) {
            Q_EMIT dataChanged(index(first + i), index(first + to - 1));
        }
        i = to + 1;
    }
    if (come > gone) {
        beginInsertRows({}, first + changed, first + come - 1);
        for (qsizetype i = changed; i < come; ++i) {
            m_lines.insert(first + i, lines.at(head + i));
        }
        endInsertRows();
    } else if (gone > come) {
        beginRemoveRows({}, first + changed, first + gone - 1);
        m_lines.remove(first + changed, gone - changed);
        endRemoveRows();
    }
}

int LinesModel::version() const
{
    return m_version;
}

QString LinesModel::step(const QString &key, int dx, int dy) const
{
    return Ng::step(m_lines, key, dx, dy);
}

QString LinesModel::firstKey() const
{
    return Ng::keys(m_lines).value(0);
}

QString LinesModel::lastKey() const
{
    const QStringList all = Ng::keys(m_lines);
    return all.isEmpty() ? QString() : all.constLast();
}

QString LinesModel::beside(const QString &key) const
{
    const QString group = groupAt(rowOf(key));
    QList<Ng::Line> rows;
    for (const Ng::Line &line : m_lines) {
        if (line.group == group && line.kind == "row"_L1) {
            rows.append(line);
        }
    }
    const QStringList all = Ng::keys(rows);
    const qsizetype at = all.indexOf(key);
    if (at < 0) {
        return Ng::step(m_lines, key, 0, 1);
    }
    if (all.size() < 2) {
        // The whole group goes with it: the first thing after the group, or the last one before it
        QString before;
        bool passed = false;
        for (const Ng::Line &line : m_lines) {
            const QStringList own = line.group == group ? QStringList() : Ng::keys({line});
            passed = passed || line.group == group;
            if (passed && !own.isEmpty()) {
                return own.constFirst();
            }
            before = own.isEmpty() ? before : own.constLast();
        }
        return before;
    }
    return all.at(at + 1 < all.size() ? at + 1 : at - 1);
}

bool LinesModel::contains(const QString &key) const
{
    return rowOf(key) >= 0;
}

int LinesModel::rowOf(const QString &key) const
{
    return Ng::find(m_lines, key).first;
}

int LinesModel::rowOfGroup(const QString &group) const
{
    const auto found = std::ranges::find(m_lines, group, &Ng::Line::group);
    return found == m_lines.cend() ? -1 : int(found - m_lines.cbegin());
}

QString LinesModel::titleOfGroup(const QString &group) const
{
    const int row = rowOfGroup(group);
    return row < 0 ? QString() : m_lines.at(row).title;
}

QString LinesModel::groupAt(int row) const
{
    return row >= 0 && row < m_lines.size() ? m_lines.at(row).group : QString();
}

QString LinesModel::firstKeyOf(const QString &group) const
{
    for (const Ng::Line &line : m_lines) {
        if (line.group == group && !line.cells.isEmpty()) {
            return Ng::keys({line}).value(0);
        }
    }
    return {};
}

QVariantMap LinesModel::cell(const QString &key) const
{
    const auto [row, column] = Ng::find(m_lines, key);
    return row < 0 ? QVariantMap() : m_lines.at(row).cells.at(column).toMap();
}

#include "moc_lines.cpp"
