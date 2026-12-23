/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "worker.h"

namespace Ng
{
QThreadPool *workers()
{
    // (never deleted: at the end of the session a thread may still be waiting for a network folder, and it is not worth
    // holding up the logout; what has not started yet is dropped)
    static QThreadPool *const pool = [] {
        auto *made = new QThreadPool;
        made->setMaxThreadCount(2);
        made->setObjectName(QStringLiteral("menu-ng"));
        QObject::connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, made, [made] {
            made->clear();
            made->waitForDone(500);
        });
        return made;
    }();
    return pool;
}
}
