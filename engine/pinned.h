/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The pinned programs: Kicker's favourites, the same Kickoff shows, with our names and subtitles.

#pragma once

#include <QIdentityProxyModel>
#include <QtQmlIntegration>

#include <memory>

class ProgramStore;

class PinnedModel : public QIdentityProxyModel
{
    Q_OBJECT
    QML_ANONYMOUS
    /** A Kicker.KAStatsFavoritesModel, set by the page. */
    Q_PROPERTY(QObject *favorites READ favorites WRITE setFavorites NOTIFY favoritesChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        FavoriteIdRole = Qt::UserRole + 1000,
        ProgramIdRole,
        NameRole,
        SubtitleRole,
        IconRole,
        TintRole,
        KindRole,
        UrlRole,
        PathRole,
        NewRole,
    };
    explicit PinnedModel(std::shared_ptr<ProgramStore> store, QObject *parent);

    QObject *favorites() const;
    void setFavorites(QObject *model);
    int count() const;

    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /** The ids of the programs pinned, "preferred://browser" too as the browser it stands for. */
    QStringList programIds() const;

    Q_INVOKABLE bool contains(const QString &programId) const;
    Q_INVOKABLE void add(const QString &programId, int at = -1);
    Q_INVOKABLE void remove(const QString &programId);
    Q_INVOKABLE void removeAt(int row);
    Q_INVOKABLE void move(int from, int to);
    /** Opens what is pinned there: a program, or a file or folder pinned from another menu. */
    Q_INVOKABLE void open(int row);

Q_SIGNALS:
    void favoritesChanged();
    void countChanged();
    void idsChanged();

private:
    QVariant kicker(int row, const char *role) const;
    QString programAt(int row) const;
    void unpin(const QString &favoriteId);

    std::shared_ptr<ProgramStore> m_store;
    QHash<QByteArray, int> m_roles;
    int m_count = 0;
};
