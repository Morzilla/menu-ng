/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "places.h"
#include "filefacts.h"
#include "open.h"
#include "words.h"
#include "worker.h"

#include <KConfig>
#include <KConfigGroup>
#include <KFilePlacesModel>
#include <KIO/FileSystemFreeSpaceJob>

using namespace Qt::StringLiterals;

// The colour Dolphin NG gives to a tag: the same one here
static QColor tagColour(const QString &tag)
{
    static const QColor colours[] = {QColor(0xe0, 0x5a, 0x5a), QColor(0xe8, 0x8a, 0x2e), QColor(0xd4, 0xa5, 0x17), QColor(0x4c, 0xa8, 0x5a),
                                     QColor(0x2a, 0xa1, 0x98), QColor(0x3d, 0x8b, 0xe0), QColor(0x7b, 0x6c, 0xe0), QColor(0xc8, 0x5a, 0xb4)};
    quint32 hash = 2166136261u;
    for (const QChar c : tag.trimmed().toLower()) {
        hash = (hash ^ c.unicode()) * 16777619u;
    }
    return colours[hash % std::size(colours)];
}

PlacesModel::PlacesModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_later.setSingleShot(true);
    m_later.setInterval(0);
    connect(&m_later, &QTimer::timeout, this, &PlacesModel::rebuild);
    connect(this, &PlacesModel::shownChanged, &m_later, qOverload<>(&QTimer::start));
    for (QSortFilterProxyModel *part : {&m_folderPart, &m_diskPart}) {
        part->setFilterRole(SectionRole);
        part->setFilterRegularExpression(part == &m_diskPart ? u"^disks$"_s : u"^(?!disks$)"_s);
        part->setSourceModel(this);
    }
}

PlacesModel::~PlacesModel() = default;

int PlacesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

int PlacesModel::count() const
{
    return m_rows.size();
}

int PlacesModel::sections() const
{
    int n = 0;
    for (int i = 0; i < m_rows.size(); ++i) {
        n += i == 0 || m_rows.at(i - 1).section != m_rows.at(i).section;
    }
    return n;
}

QAbstractItemModel *PlacesModel::folders()
{
    return &m_folderPart;
}

QAbstractItemModel *PlacesModel::disks()
{
    return &m_diskPart;
}

void PlacesModel::setActive(bool active)
{
    if (active == m_active) {
        return;
    }
    m_active = active;
    if (!active) {
        return;
    }
    if (!m_places) {
        m_places = new KFilePlacesModel(this);
        const auto again = [this] {
            m_later.start();
        };
        connect(m_places, &QAbstractItemModel::rowsInserted, this, again);
        connect(m_places, &QAbstractItemModel::rowsRemoved, this, again);
        connect(m_places, &QAbstractItemModel::rowsMoved, this, again);
        connect(m_places, &QAbstractItemModel::modelReset, this, again);
        connect(m_places, &QAbstractItemModel::dataChanged, this, again);
        connect(m_places, &KFilePlacesModel::groupHiddenChanged, this, again);
        connect(m_places, &KFilePlacesModel::errorMessage, this, &PlacesModel::failed);
        connect(m_places, &KFilePlacesModel::setupDone, this, [this](const QModelIndex &index, bool success) {
            // (only the disk that was clicked last: the others were mounted by somebody else)
            if (!m_opening.isValid() || index != m_opening) {
                return;
            }
            m_opening = QPersistentModelIndex();
            if (success) {
                Open::folder(m_places->url(index));
            }
            m_later.start();
        });
    }
    rebuild();
    readPins();
    askRoom();
}

void PlacesModel::readPins()
{
    // (Dolphin NG keeps them in Dolphin's settings, files and folders together: only the folders that are there)
    Ng::later(
        this,
        [] {
            const KConfig config(u"dolphinrc"_s, KConfig::SimpleConfig);
            const QStringList paths = config.group(u"DolphinNG"_s).readEntry("PinnedPaths", QStringList());
            const QStringList slow = Ng::slowMounts();
            QStringList folders;
            for (const QString &path : paths) {
                if (const Ng::FileFacts facts = Ng::factsOf(path, slow); facts.folder) {
                    folders.append(path);
                }
            }
            return folders;
        },
        [this](const QStringList &folders) {
            if (folders != m_pins) {
                m_pins = folders;
                rebuild();
            }
        });
}

void PlacesModel::rebuild()
{
    if (!m_places) {
        return;
    }
    QList<Row> places, folders, tags, disks;
    for (int i = 0; i < m_places->rowCount(); ++i) {
        const QModelIndex index = m_places->index(i, 0);
        if (m_places->isHidden(index) || m_places->isGroupHidden(index)) {
            continue;
        }
        Row row;
        row.name = m_places->text(index);
        row.url = m_places->url(index);
        row.icon = index.data(KFilePlacesModel::IconNameRole).toString();
        switch (m_places->groupType(index)) {
        case KFilePlacesModel::PlacesType:
            // (the folders of the home: the bin and the lists of recent things have their own ways in)
            if (m_showPlaces && row.url.isLocalFile()) {
                row.section = u"places"_s;
                row.key = u"place:"_s + row.url.toString();
                places.append(row);
            }
            break;
        case KFilePlacesModel::TagsType:
            // (only a tag itself: "All tags" and the like are not one)
            if (m_showPlaces && row.url.scheme() == "tags"_L1 && row.url.path().size() > 1) {
                row.section = u"tags"_s;
                row.key = u"tag:"_s + row.url.path();
                row.colour = tagColour(row.url.path().section(u'/', -1, -1, QString::SectionSkipEmpty));
                tags.append(row);
            }
            break;
        case KFilePlacesModel::DevicesType:
        case KFilePlacesModel::RemovableDevicesType: {
            if (!m_showDisks) {
                break;
            }
            row.section = u"disks"_s;
            row.source = index;
            const auto state = m_places->deviceAccessibility(index);
            row.mounted = state == KFilePlacesModel::Accessible || state == KFilePlacesModel::TeardownInProgress;
            row.busy = state == KFilePlacesModel::SetupInProgress || state == KFilePlacesModel::TeardownInProgress;
            const QString path = row.mounted ? row.url.toLocalFile() : QString();
            if (path == "/"_L1) {
                row.name = Ng::t("Computer", "Computer");
            }
            row.key = u"disk:"_s + (path.isEmpty() ? QString::number(i) + row.name : path);
            if (const auto room = m_room.constFind(row.key); room != m_room.cend()) {
                row.size = room->first;
                row.available = room->second;
            }
            disks.append(row);
            break;
        }
        default:
            break;
        }
    }
    if (m_showPlaces) {
        for (const QString &path : std::as_const(m_pins)) {
            Row row;
            row.section = u"folders"_s;
            row.key = u"pin:"_s + path;
            row.name = path.section(u'/', -1, -1, QString::SectionSkipEmpty);
            row.icon = u"folder"_s;
            row.url = QUrl::fromLocalFile(path);
            folders.append(row);
        }
    }
    const QList<Row> rows = places + folders + tags + disks;
    if (rows == m_rows) {
        return;
    }
    const auto sameKeys = std::ranges::equal(rows, m_rows, {}, &Row::key, &Row::key);
    const bool newDisk = !std::ranges::all_of(disks, [this](const Row &disk) {
        return !disk.mounted || m_room.contains(disk.key);
    });
    if (sameKeys) {
        m_rows = rows;
        Q_EMIT dataChanged(index(0), index(rows.size() - 1));
    } else {
        beginResetModel();
        m_rows = rows;
        endResetModel();
        Q_EMIT countChanged();
    }
    if (newDisk && m_active) {
        askRoom();
    }
}

void PlacesModel::askRoom()
{
    for (const Row &row : std::as_const(m_rows)) {
        if (row.section != "disks"_L1 || !row.mounted || !row.url.isLocalFile()) {
            continue;
        }
        if (!m_room.contains(row.key)) {
            m_room.insert(row.key, {-1, -1}); // (asked: not to be asked again by what the answer changes)
        }
        KIO::FileSystemFreeSpaceJob *job = KIO::fileSystemFreeSpace(row.url);
        job->setUiDelegate(nullptr);
        connect(job, &KJob::result, this, [this, job, key = row.key] {
            if (!job->error() && job->size() > 0) {
                setRoom(key, qint64(job->size()), qint64(job->availableSize()));
            }
        });
    }
}

void PlacesModel::setRoom(const QString &key, qint64 size, qint64 available)
{
    m_room.insert(key, {size, available});
    for (int i = 0; i < m_rows.size(); ++i) {
        if (m_rows.at(i).key == key) {
            m_rows[i].size = size;
            m_rows[i].available = available;
            Q_EMIT dataChanged(index(i), index(i), {FreeTextRole, UsedRole});
        }
    }
}

QVariant PlacesModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case KeyRole:
        return row.key;
    case SectionRole:
        return row.section;
    case SectionTitleRole:
        return row.section == "places"_L1 ? Ng::t("Places", "Luoghi")
            : row.section == "folders"_L1 ? Ng::t("Pinned folders", "Cartelle fissate")
            : row.section == "tags"_L1    ? Ng::t("Tags", "Etichette")
                                          : Ng::t("Disks", "Dischi");
    case FirstRole:
        return index.row() == 0 || m_rows.at(index.row() - 1).section != row.section;
    case Qt::DisplayRole:
    case NameRole:
        return row.name;
    case IconRole:
        return row.icon;
    case UrlRole:
        return row.url;
    case ColourRole:
        return row.colour.isValid() ? QVariant(row.colour) : QVariant();
    case MountedRole:
        return row.mounted;
    case BusyRole:
        return row.busy;
    case FreeTextRole:
        return row.mounted && row.available >= 0 ? Ng::t("%1 free", "%1 liberi").arg(Ng::bytes(row.available)) : QString();
    case UsedRole:
        return row.mounted && row.size > 0 ? double(row.size - row.available) / double(row.size) : -1.0;
    }
    return {};
}

QHash<int, QByteArray> PlacesModel::roleNames() const
{
    return {{KeyRole, "key"},
            {SectionRole, "section"},
            {SectionTitleRole, "sectionTitle"},
            {FirstRole, "firstOfSection"},
            {NameRole, "name"},
            {IconRole, "icon"},
            {UrlRole, "url"},
            {ColourRole, "colour"},
            {MountedRole, "mounted"},
            {BusyRole, "busy"},
            {FreeTextRole, "freeText"},
            {UsedRole, "used"}};
}

void PlacesModel::open(const QString &key)
{
    const auto found = std::ranges::find(m_rows, key, &Row::key);
    if (found == m_rows.cend()) {
        return;
    }
    const Row r = *found;
    if (!r.mounted && r.source.isValid()) {
        m_opening = r.source;
        m_places->requestSetup(r.source);
        return;
    }
    Open::folder(r.url);
}

#include "moc_places.cpp"
