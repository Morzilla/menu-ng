/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "pinned.h"
#include "open.h"
#include "programs.h"

#include <KApplicationTrader>
#include <KConfigGroup>
#include <KSharedConfig>

using namespace Qt::StringLiterals;

// "preferred://browser" in the favourites a system comes with: the program that does it today
static KService::Ptr preferred(const QString &what)
{
    if (what == "browser"_L1) {
        return KApplicationTrader::preferredService(u"x-scheme-handler/http"_s);
    }
    if (what == "mailer"_L1) {
        return KApplicationTrader::preferredService(u"x-scheme-handler/mailto"_s);
    }
    if (what == "filemanager"_L1) {
        return KApplicationTrader::preferredService(u"inode/directory"_s);
    }
    if (what == "terminal"_L1) {
        const KConfigGroup general = KSharedConfig::openConfig()->group(u"General"_s);
        return KService::serviceByStorageId(general.readEntry("TerminalService", u"org.kde.konsole.desktop"_s));
    }
    return {};
}

PinnedModel::PinnedModel(std::shared_ptr<ProgramStore> store, QObject *parent)
    : QIdentityProxyModel(parent)
    , m_store(std::move(store))
{
    const auto recount = [this] {
        if (const int now = rowCount(); now != m_count) {
            m_count = now;
            Q_EMIT countChanged();
        }
        Q_EMIT idsChanged();
    };
    connect(this, &QAbstractItemModel::rowsInserted, this, recount);
    connect(this, &QAbstractItemModel::rowsRemoved, this, recount);
    connect(this, &QAbstractItemModel::modelReset, this, recount);
    connect(m_store.get(), &ProgramStore::changed, this, [this] {
        if (rowCount() > 0) {
            Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0));
        }
        Q_EMIT idsChanged();
    });
}

QObject *PinnedModel::favorites() const
{
    return sourceModel();
}

void PinnedModel::setFavorites(QObject *model)
{
    auto *source = qobject_cast<QAbstractItemModel *>(model);
    if (source == sourceModel()) {
        return;
    }
    m_roles.clear();
    if (source) {
        const QHash<int, QByteArray> names = source->roleNames();
        for (auto it = names.cbegin(); it != names.cend(); ++it) {
            m_roles.insert(it.value(), it.key());
        }
    }
    setSourceModel(source);
    Q_EMIT favoritesChanged();
}

int PinnedModel::count() const
{
    return m_count;
}

QVariant PinnedModel::kicker(int row, const char *role) const
{
    const auto number = m_roles.constFind(role);
    if (!sourceModel() || number == m_roles.cend() || row < 0 || row >= rowCount()) {
        return {};
    }
    return sourceModel()->data(sourceModel()->index(row, 0), *number);
}

QString PinnedModel::programAt(int row) const
{
    const QString id = kicker(row, "favoriteId").toString();
    if (id.startsWith("preferred:"_L1)) {
        const KService::Ptr service = preferred(QUrl(id).host());
        return service ? service->storageId() : QString();
    }
    if (id.startsWith("applications:"_L1)) {
        return id.mid(13).section(u'?', 0, 0);
    }
    return id.endsWith(".desktop"_L1) && !id.contains(u'/') ? id : QString();
}

QVariant PinnedModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return {};
    }
    const int row = index.row();
    if (role == FavoriteIdRole) {
        return kicker(row, "favoriteId");
    }
    const QString id = programAt(row);
    // (hidden from the list of the programs, but pinned: it is shown with what its desktop file says)
    const bool action = kicker(row, "favoriteId").toString().contains("?action="_L1);
    const Ng::Program *p = id.isEmpty() || action ? nullptr : m_store->find(id);
    switch (role) {
    case ProgramIdRole:
        return id;
    case Qt::DisplayRole:
    case NameRole:
        return p ? p->name : kicker(row, "display").toString();
    case SubtitleRole:
        return p ? p->subtitle : kicker(row, "description").toString();
    case IconRole:
        return p ? QVariant(p->icon) : kicker(row, "decoration");
    case TintRole:
        return p ? p->tint : Ng::ProgramTable::self().group(u"sistema"_s).tint;
    case KindRole:
        return id.isEmpty() ? u"file"_s : u"program"_s;
    case UrlRole:
        return kicker(row, "url");
    case PathRole:
        return p ? p->path : QString();
    case NewRole:
        return p && p->isNew;
    }
    return {};
}

QHash<int, QByteArray> PinnedModel::roleNames() const
{
    return {{FavoriteIdRole, "favoriteId"},
            {ProgramIdRole, "programId"},
            {NameRole, "name"},
            {SubtitleRole, "subtitle"},
            {IconRole, "drawing"},
            {TintRole, "tint"},
            {KindRole, "kind"},
            {UrlRole, "url"},
            {PathRole, "path"},
            {NewRole, "isNew"}};
}

QStringList PinnedModel::programIds() const
{
    QStringList ids;
    for (int row = 0; row < rowCount(); ++row) {
        if (const QString id = programAt(row); !id.isEmpty()) {
            ids.append(id);
        }
    }
    return ids;
}

bool PinnedModel::contains(const QString &programId) const
{
    return !programId.isEmpty() && programIds().contains(programId);
}

void PinnedModel::add(const QString &programId, int at)
{
    if (sourceModel() && !programId.isEmpty() && !contains(programId)) {
        QMetaObject::invokeMethod(sourceModel(), "addFavorite", Q_ARG(QString, u"applications:"_s + programId), Q_ARG(int, at));
    }
}

void PinnedModel::unpin(const QString &favoriteId)
{
    if (sourceModel() && !favoriteId.isEmpty()) {
        QMetaObject::invokeMethod(sourceModel(), "removeFavorite", Q_ARG(QString, favoriteId));
    }
}

void PinnedModel::remove(const QString &programId)
{
    for (int row = 0; row < rowCount(); ++row) {
        if (programAt(row) == programId) {
            unpin(kicker(row, "favoriteId").toString());
            return;
        }
    }
}

void PinnedModel::removeAt(int row)
{
    unpin(kicker(row, "favoriteId").toString());
}

void PinnedModel::move(int from, int to)
{
    if (sourceModel() && from != to && from >= 0 && to >= 0 && from < rowCount() && to < rowCount()) {
        QMetaObject::invokeMethod(sourceModel(), "moveRow", Q_ARG(int, from), Q_ARG(int, to));
    }
}

void PinnedModel::open(int row)
{
    const QString favorite = kicker(row, "favoriteId").toString();
    const QString id = programAt(row);
    if (id.isEmpty()) {
        const QUrl url = kicker(row, "url").toUrl();
        if (url.isValid()) {
            Open::file(url);
        }
        return;
    }
    if (const qsizetype at = favorite.indexOf("?action="_L1); at >= 0) {
        if (const KService::Ptr service = KService::serviceByStorageId(id)) {
            const auto actions = service->actions();
            for (const KServiceAction &action : actions) {
                if (action.name() == favorite.mid(at + 8)) {
                    Open::action(action);
                    return;
                }
            }
        }
    }
    m_store->launch(id);
}

#include "moc_pinned.cpp"
