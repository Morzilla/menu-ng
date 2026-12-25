/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The programs installed, once each. One list for all the menus of the panel (ProgramStore), and the models over it.

#pragma once

#include <KService>
#include <KSharedConfig>

#include <QObject>
#include <QSet>
#include <QTimer>
#include <QtQmlIntegration>

#include <memory>

#include "lines.h"
#include "programtable.h"

class ProgramStore : public QObject
{
    Q_OBJECT

public:
    /** Kept as long as somebody holds it. */
    static std::shared_ptr<ProgramStore> self();
    ~ProgramStore() override;

    /** Read at the first call. */
    const QList<Ng::Program> &programs();
    /** When the menu opens: what was hidden in KDE's menus in the meantime, and "new", that does not last for ever. */
    void refresh();
    /** The settings of the panels, where KDE's menus keep what is hidden in them. */
    void setPanels(const KSharedConfig::Ptr &config);
    const Ng::Program *find(const QString &id);
    /** By what an activity calls it: "org.kde.kate", "org.kde.kate.desktop", "applications:org.kde.kate.desktop". */
    const Ng::Program *findAgent(const QString &agent);
    bool isLoaded() const;

    bool launch(const QString &id);
    /** Opened, from here or from somewhere else: no longer "new". */
    void setOpened(const QString &id);
    QDate newSince(const QString &id) const;

    /** Puts a program in a group for good, whatever the table says; empty: back to its usual one. */
    void move(const QString &id, const QString &group);
    /** The programs used in these days, by group and the most used first. */
    const QStringList &order() const;
    /** How much each program is used now, faded; nothing when no history is kept. */
    void setUse(const QHash<QString, double> &scores);

Q_SIGNALS:
    void changed();
    void orderChanged();

private:
    ProgramStore();
    void load();
    void arrange();
    void settle();

    QList<Ng::Facts> m_facts;
    QList<Ng::Program> m_programs;
    QHash<QString, QString> m_moved; // key -> group
    QStringList m_order;
    QHash<QString, double> m_scores;
    bool m_asked = false; // the scores are known
    QHash<QString, int> m_byKey;
    Ng::NewPrograms m_new;
    QDate m_day; // of the last reading
    QSet<QString> m_hidden;
    KSharedConfig::Ptr m_panels;
    QTimer m_again;
    QTimer m_save;
    bool m_loaded = false;
};

/** The groups with their numbers, for the column on the right. The numbers add up to ProgramsPage.total. */
class GroupsModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int count READ rowCountNow NOTIFY countChanged)

public:
    enum Roles {
        GroupRole = Qt::UserRole + 1,
        TitleRole,
        IconRole,
        TintRole,
        CountRole,
        TechnicalRole,
    };
    using QAbstractListModel::QAbstractListModel;

    struct Row {
        Ng::Group group;
        int count = 0;
    };
    void setRows(const QList<Row> &rows);
    int rowCountNow() const;
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QString groupAt(int row) const;
    Q_INVOKABLE int rowOf(const QString &group) const;

Q_SIGNALS:
    void countChanged();

private:
    QList<Row> m_rows;
};

/** The page "All the programs". */
class ProgramsPage : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(LinesModel *lines READ lines CONSTANT)
    Q_PROPERTY(GroupsModel *groups READ groups CONSTANT)
    Q_PROPERTY(int total READ total NOTIFY changed)
    Q_PROPERTY(int columns READ columns WRITE setColumns NOTIFY columnsChanged)
    /** The most used programs first in their group; else by name. */
    Q_PROPERTY(bool mostUsedFirst READ mostUsedFirst WRITE setMostUsedFirst NOTIFY mostUsedFirstChanged)
    /** One list from A to Z, the technical ones too, under the letters of `letters`; else in groups. */
    Q_PROPERTY(bool byName READ byName WRITE setByName NOTIFY byNameChanged)
    /** Every letter there can be, with "group", "title" and "total"; nothing while the programs are in groups. */
    Q_PROPERTY(QVariantList letters READ letters NOTIFY lettersChanged)
    Q_PROPERTY(bool technicalOpen READ technicalOpen WRITE setTechnicalOpen NOTIFY technicalOpenChanged)

public:
    explicit ProgramsPage(std::shared_ptr<ProgramStore> store, QObject *parent);

    LinesModel *lines();
    GroupsModel *groups();
    /** The programs listed; the KDE originals folded under an NG version are not counted. */
    int total() const;
    int columns() const;
    void setColumns(int columns);
    bool mostUsedFirst() const;
    void setMostUsedFirst(bool first);
    bool byName() const;
    void setByName(bool byName);
    QVariantList letters() const;
    bool technicalOpen() const;
    void setTechnicalOpen(bool open);

    /** Everything known of a program, as in a cell; empty when it is not installed. */
    Q_INVOKABLE QVariantMap program(const QString &id) const;
    Q_INVOKABLE bool launch(const QString &id);
    /** Opens or closes the KDE original folded under `id`. */
    Q_INVOKABLE void toggleChildren(const QString &id);
    /** Everything closed again, as when the menu opens. */
    Q_INVOKABLE void collapse();
    /** The page is being looked at: from here to the next opening the order stays as it is. */
    Q_INVOKABLE void hold();
    bool isHeld() const;

    /** Reads the programs if that has not been done yet. */
    void ensure();

Q_SIGNALS:
    void changed();
    void columnsChanged();
    void mostUsedFirstChanged();
    void byNameChanged();
    void lettersChanged();
    void technicalOpenChanged();

private:
    void rebuild();

    std::shared_ptr<ProgramStore> m_store;
    LinesModel m_lines;
    GroupsModel m_groups;
    QStringList m_open;
    int m_total = 0;
    int m_columns = 2;
    bool m_mostUsedFirst = true;
    bool m_byName = false;
    QVariantList m_letters;
    bool m_held = false;
    bool m_technicalOpen = false;
    bool m_wanted = false;
};
