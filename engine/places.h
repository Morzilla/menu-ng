/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The column on the left: Dolphin's places, the folders pinned in Dolphin NG, the tags, the disks with their room.

#pragma once

#include <QAbstractListModel>
#include <QColor>
#include <QPersistentModelIndex>
#include <QSortFilterProxyModel>
#include <QTimer>
#include <QUrl>
#include <QtQmlIntegration>

class KFilePlacesModel;

class PlacesModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int sections READ sections NOTIFY countChanged)
    /** The two parts of the column, with the same roles: the disks stay in sight while the rest scrolls. */
    Q_PROPERTY(QAbstractItemModel *folders READ folders CONSTANT)
    Q_PROPERTY(QAbstractItemModel *disks READ disks CONSTANT)
    Q_PROPERTY(bool showPlaces MEMBER m_showPlaces NOTIFY shownChanged)
    Q_PROPERTY(bool showDisks MEMBER m_showDisks NOTIFY shownChanged)

public:
    enum Roles {
        KeyRole = Qt::UserRole + 1,
        SectionRole,
        SectionTitleRole,
        FirstRole,
        NameRole,
        IconRole,
        UrlRole,
        ColourRole,
        MountedRole,
        BusyRole,
        FreeTextRole,
        UsedRole,
    };
    explicit PlacesModel(QObject *parent);
    ~PlacesModel() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const;
    int sections() const;
    QAbstractItemModel *folders();
    QAbstractItemModel *disks();

    /** Made at the first opening; the room on the disks is asked at every one. */
    void setActive(bool active);

    /** In Dolphin NG; a disk that is not mounted is mounted first. */
    Q_INVOKABLE void open(const QString &key);

Q_SIGNALS:
    void countChanged();
    void shownChanged();
    /** A disk could not be mounted; `message` is KDE's own. */
    void failed(const QString &message);

private:
    struct Row {
        QString section; // "places", "folders", "tags", "disks"
        QString key;
        QString name;
        QString icon;
        QUrl url;
        QColor colour;
        QPersistentModelIndex source;
        bool mounted = true;
        bool busy = false;
        qint64 size = -1; // unknown
        qint64 available = -1;
        bool operator==(const Row &) const = default;
    };
    void rebuild();
    void readPins();
    void askRoom();
    void setRoom(const QString &key, qint64 size, qint64 available);

    KFilePlacesModel *m_places = nullptr;
    QSortFilterProxyModel m_folderPart;
    QSortFilterProxyModel m_diskPart;
    QList<Row> m_rows;
    QStringList m_pins; // folders that are there
    QHash<QString, std::pair<qint64, qint64>> m_room;
    QPersistentModelIndex m_opening;
    QTimer m_later;
    bool m_active = false;
    bool m_showPlaces = true;
    bool m_showDisks = true;
};
