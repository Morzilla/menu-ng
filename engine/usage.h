/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// What was used lately, from the activity manager's records: the programs opened often and the last files. Read when
// the menu opens, in a worker thread; nothing listens while it is closed.

#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QtQmlIntegration>

#include <memory>

#include "filefacts.h"

class ProgramStore;

namespace Usage
{
struct Used {
    QString resource;
    QString agent; // the program, "org.kde.kate"
    QString mimeType;
    QDateTime last;
    double score = 0;
};

struct UsedFile {
    Used used;
    Ng::FileFacts facts;
};

// (worker threads only; `activity` empty: any)
QList<Used> programs(const QString &activity, bool often, int limit);
QList<UsedFile> files(const QString &activity, const QStringList &agents, int limit);
/** System Settings, "Recent files: do not remember", or an activity that keeps no records. */
bool historyKept(const QString &activity);
}

/** The programs used often in these days that are not pinned already. */
class FrequentModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    /** How many at most (3). */
    Q_PROPERTY(int limit READ limit WRITE setLimit NOTIFY limitChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        SubtitleRole,
        IconRole,
        TintRole,
        PathRole,
    };
    explicit FrequentModel(std::shared_ptr<ProgramStore> store, QObject *parent);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const;
    int limit() const;
    void setLimit(int limit);

    void setUsed(const QList<Usage::Used> &used);
    void setPinned(const QStringList &ids);
    /** How often each program is used, 0..1: what the search puts first when two fit as well. */
    double weight(const QString &id) const;

Q_SIGNALS:
    void countChanged();
    void limitChanged();

private:
    void rebuild();

    std::shared_ptr<ProgramStore> m_store;
    QList<Usage::Used> m_used;
    QHash<QString, double> m_weights;
    QStringList m_pinned;
    QStringList m_shown;
    int m_limit = 3;
};

/** The last files, of all the programs or of one. */
class RecentFilesModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Of the engine")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int limit READ limit WRITE setLimit NOTIFY limitChanged)
    /** The id of a program: only its files. Empty: everybody's. */
    Q_PROPERTY(QString program READ program WRITE setProgram NOTIFY programChanged)
    /** False from the question to its answer: an empty list says nothing yet. */
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    /** Whether the desktop keeps a history at all. */
    Q_PROPERTY(bool historyKept READ historyKept NOTIFY readyChanged)
    /** How many were found, at most 40: more than `limit` means there is something behind "See all". */
    Q_PROPERTY(int total READ total NOTIFY countChanged)

public:
    enum Roles {
        KeyRole = Qt::UserRole + 1,
        NameRole,
        UrlRole,
        PathRole,
        MimeTypeRole,
        WhenRole,
        ProgramRole,
        ProgramIdRole,
        FolderRole,
        BadgeRole,
        BadgeColourRole,
        PictureRole,
    };
    explicit RecentFilesModel(std::shared_ptr<ProgramStore> store, QObject *parent);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    int total() const;
    int limit() const;
    void setLimit(int limit);
    QString program() const;
    void setProgram(const QString &id);
    bool ready() const;
    bool historyKept() const;

    void setAllowed(bool allowed);
    void setActivity(const QString &activity);
    /** Whether the menu is open: asked again when it opens, never while it is closed. */
    void setActive(bool active);
    void refresh();

    /** With the program it was last used with. */
    Q_INVOKABLE void open(int row);
    Q_INVOKABLE void showInFolder(int row);
    /** Whether one of the files found was last used with this program. */
    Q_INVOKABLE bool has(const QString &programId) const;

Q_SIGNALS:
    void countChanged();
    void limitChanged();
    void programChanged();
    void readyChanged();

private:
    struct Row {
        QUrl url;
        QString path;
        QString name;
        QString mimeType;
        QDateTime last;
        QString agent;
        bool slow = false;
        bool operator==(const Row &) const = default;
    };
    void setRows(const QList<Row> &rows);

    std::shared_ptr<ProgramStore> m_store;
    QList<Row> m_all;
    QTimer m_ask;
    QString m_program;
    QString m_activity;
    int m_limit = 4;
    int m_question = 0;
    bool m_allowed = true;
    bool m_active = false;
    bool m_ready = false;
    bool m_kept = true;
};
