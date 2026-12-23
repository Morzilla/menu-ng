/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Whatever may wait (a disk, a database) is done here, away from the panel's thread. The answer comes back to the main
// thread, and only if who asked is still there.

#pragma once

#include <QCoreApplication>
#include <QPointer>
#include <QThreadPool>

namespace Ng
{
/** Two threads of our own: a disk that hangs must not take the ones Qt and Plasma share. */
QThreadPool *workers();

template<typename Work, typename Done>
void later(QObject *who, Work work, Done done)
{
    workers()->start([guard = QPointer<QObject>(who), work = std::move(work), done = std::move(done)]() mutable {
        auto answer = work();
        if (QCoreApplication *app = QCoreApplication::instance()) {
            QMetaObject::invokeMethod(
                app,
                [guard, answer = std::move(answer), done = std::move(done)]() mutable {
                    if (guard) {
                        done(std::move(answer));
                    }
                },
                Qt::QueuedConnection);
        }
    });
}
}
