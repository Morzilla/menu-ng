/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The session: who is using it, lock, and the ways out. Plasma's own actions with their own confirmation; only those
// that are allowed.

#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration>

class SessionManagement;

class Session : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(QString userName READ userName NOTIFY userChanged)
    /** A file:// address, or empty. */
    Q_PROPERTY(QUrl userPicture READ userPicture NOTIFY userChanged)
    Q_PROPERTY(bool canLock READ canLock NOTIFY changed)
    /** What is behind the power button: [{id, text, subtitle, icon}]. Empty when nothing is allowed. */
    Q_PROPERTY(QVariantList actions READ actions NOTIFY changed)
    /** Updates are downloaded and wait for a restart. */
    Q_PROPERTY(bool updatesWaiting READ updatesWaiting NOTIFY changed)
    /** How many; 0 when it is not known. */
    Q_PROPERTY(int updates READ updates NOTIFY changed)

public:
    explicit Session(QObject *parent);

    QString userName() const;
    QUrl userPicture() const;
    bool canLock() const;
    QVariantList actions() const;
    bool updatesWaiting() const;
    int updates() const;

    void setActive(bool active);

    Q_INVOKABLE void lock();
    /** The id of an action: "update", "suspend", "restart", "shutdown", "logout". */
    Q_INVOKABLE void run(const QString &action);

    /** The number of packages in PackageKit's list of what is prepared; 0 when it does not say. */
    static int countPrepared(const QByteArray &file);

Q_SIGNALS:
    void changed();
    void userChanged();
    void failed(const QString &message);

private:
    void look();
    void updateAndRestart();
    void suspend();

    SessionManagement *m_session = nullptr; // made at the first opening
    QString m_userName;
    QUrl m_userPicture;
    int m_updates = 0;
    bool m_waiting = false;
    bool m_upgrade = false;
    bool m_active = false;
};
