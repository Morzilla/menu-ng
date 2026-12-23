/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "session.h"
#include "words.h"
#include "worker.h"

#include <KUser>
#include <sessionmanagement.h>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QFileInfo>
#include <QUrl>

using namespace Qt::StringLiterals;

Session::Session(QObject *parent)
    : QObject(parent)
{
}

void Session::setActive(bool active)
{
    if (active == m_active) {
        return;
    }
    m_active = active;
    if (!active) {
        return;
    }
    if (!m_session) {
        m_session = new SessionManagement(this);
        for (auto signal : {&SessionManagement::stateChanged,
                            &SessionManagement::canShutdownChanged,
                            &SessionManagement::canRebootChanged,
                            &SessionManagement::canLogoutChanged,
                            &SessionManagement::canSuspendChanged,
                            &SessionManagement::canLockChanged}) {
            connect(m_session, signal, this, &Session::changed);
        }
        Q_EMIT changed();
    }
    look();
}

void Session::look()
{
    struct Seen {
        QString name;
        QUrl picture;
        int updates = 0;
        bool waiting = false;
        bool upgrade = false;
    };
    Ng::later(
        this,
        [] {
            Seen seen;
            const KUser user;
            seen.name = user.property(KUser::FullName).toString();
            if (seen.name.isEmpty()) {
                seen.name = user.loginName();
            }
            if (const QString face = user.faceIconPath(); !face.isEmpty()) {
                seen.picture = QUrl::fromLocalFile(face);
            }
            // (the files PackageKit leaves for the restart: Discover's "restart to update". Asking PackageKit itself
            // would start it every time the menu opens)
            const QString folder = qEnvironmentVariable("NGMENU_PACKAGEKIT_DIR", u"/var/lib/PackageKit"_s);
            QFile prepared(folder + "/prepared-update"_L1);
            if (prepared.open(QIODevice::ReadOnly)) {
                seen.waiting = true;
                seen.updates = countPrepared(prepared.read(4 * 1024 * 1024));
            } else if (QFileInfo::exists(folder + "/prepared-update"_L1)) {
                seen.waiting = true;
            }
            if (QFileInfo::exists(folder + "/prepared-upgrade"_L1)) {
                seen.waiting = seen.upgrade = true;
                seen.updates = 0;
            }
            return seen;
        },
        [this](const Seen &seen) {
            if (seen.name != m_userName || seen.picture != m_userPicture) {
                m_userName = seen.name;
                m_userPicture = seen.picture;
                Q_EMIT userChanged();
            }
            if (seen.waiting != m_waiting || seen.updates != m_updates || seen.upgrade != m_upgrade) {
                m_waiting = seen.waiting;
                m_updates = seen.updates;
                m_upgrade = seen.upgrade;
                Q_EMIT changed();
            }
        });
}

int Session::countPrepared(const QByteArray &file)
{
    for (const QByteArray &line : file.split('\n')) {
        if (!line.startsWith("prepared_ids=")) {
            continue;
        }
        // ("name;version;arch;repo", with a comma after each; older ones wrote them with ";" escaped)
        int n = 0;
        for (const QByteArray &id : line.mid(13).split(',')) {
            n += id.trimmed().isEmpty() ? 0 : 1;
        }
        return n;
    }
    return 0;
}

QString Session::userName() const
{
    return m_userName;
}

QUrl Session::userPicture() const
{
    return m_userPicture;
}

bool Session::canLock() const
{
    return m_session && m_session->canLock();
}

bool Session::updatesWaiting() const
{
    return m_waiting && m_session && m_session->canReboot();
}

int Session::updates() const
{
    return m_updates;
}

QVariantList Session::actions() const
{
    QVariantList list;
    if (!m_session) {
        return list;
    }
    const auto add = [&list](const char *id, const QString &text, const char *icon, const QString &subtitle = {}) {
        list.append(QVariantMap{{u"id"_s, QString::fromLatin1(id)}, {u"text"_s, text}, {u"subtitle"_s, subtitle}, {u"icon"_s, QString::fromLatin1(icon)}});
    };
    if (updatesWaiting()) {
        const QString how = m_upgrade ? Ng::t("A new version of the system", "Una nuova versione del sistema")
            : m_updates == 1          ? Ng::t("1 update", "1 aggiornamento")
            : m_updates > 1           ? Ng::t("%1 updates", "%1 aggiornamenti").arg(m_updates)
                                      : QString();
        add("update", Ng::t("Update and restart…", "Aggiorna e riavvia…"), "system-software-update", how);
    }
    if (m_session->canSuspend()) {
        add("suspend", Ng::t("Sleep", "Sospendi"), "system-suspend");
    }
    if (m_session->canReboot()) {
        add("restart", Ng::t("Restart…", "Riavvia…"), "system-reboot");
    }
    if (m_session->canShutdown()) {
        add("shutdown", Ng::t("Shut down…", "Spegni…"), "system-shutdown");
    }
    if (m_session->canLogout()) {
        add("logout", Ng::t("Log out…", "Esci…"), "system-log-out");
    }
    return list;
}

void Session::lock()
{
    if (canLock()) {
        m_session->lock();
    }
}

void Session::run(const QString &action)
{
    if (!m_session) {
        return;
    }
    if (action == "update"_L1) {
        updateAndRestart();
    } else if (action == "suspend"_L1) {
        suspend();
    } else if (action == "restart"_L1) {
        m_session->requestReboot();
    } else if (action == "shutdown"_L1) {
        m_session->requestShutdown();
    } else if (action == "logout"_L1) {
        m_session->requestLogout();
    }
}

void Session::suspend()
{
    if (!m_session->canSuspend()) {
        return;
    }
    // (the same call SessionManagement makes, but that one waits for the answer, and the panel with it)
    QDBusMessage call = QDBusMessage::createMethodCall(u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, u"Suspend"_s);
    call << true;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (const QDBusPendingReply<> reply = *w; reply.isError()) {
            Q_EMIT failed(Ng::t("The computer could not go to sleep: %1", "Non è stato possibile sospendere il computer: %1").arg(reply.error().message()));
        }
    });
}

void Session::updateAndRestart()
{
    if (!updatesWaiting()) {
        return;
    }
    // As Discover does: PackageKit is told to install at the next start, then the usual restart with its confirmation
    QDBusMessage call = QDBusMessage::createMethodCall(u"org.freedesktop.PackageKit"_s,
                                                       u"/org/freedesktop/PackageKit"_s,
                                                       u"org.freedesktop.PackageKit.Offline"_s,
                                                       m_upgrade ? u"TriggerUpgrade"_s : u"Trigger"_s);
    call << u"reboot"_s;
    call.setInteractiveAuthorizationAllowed(true);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (const QDBusPendingReply<> reply = *w; reply.isError()) {
            Q_EMIT failed(Ng::t("The updates could not be started: %1", "Non è stato possibile avviare gli aggiornamenti: %1").arg(reply.error().message()));
            return;
        }
        m_session->requestReboot();
    });
}

#include "moc_session.cpp"
