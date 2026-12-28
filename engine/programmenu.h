/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The menu of one program: its last files, what it can do from here, and what can be done with it.

#pragma once

#include <KService>

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQmlIntegration>

#include <memory>

#include "usage.h"

namespace Plasma
{
class Applet;
}
class PinnedModel;
class ProgramStore;

class ProgramMenu : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    /** The program the menu is of; empty: closed. */
    Q_PROPERTY(QString program READ program WRITE setProgram NOTIFY programChanged)
    Q_PROPERTY(QString name READ name NOTIFY programChanged)
    Q_PROPERTY(RecentFilesModel *files READ files CONSTANT)
    /** What the program itself offers: [{id, text, icon}]. */
    Q_PROPERTY(QVariantList actions READ actions NOTIFY changed)
    /** Pin, panel, move ("move", which opens the list of the groups), edit, uninstall: [{id, text, icon}]. */
    Q_PROPERTY(QVariantList management READ management NOTIFY changed)
    /** Where it can be moved: [{id ("move:…"), text, icon, tint, here}]. */
    Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
    /** Somebody has moved it out of its usual group. */
    Q_PROPERTY(bool moved READ moved NOTIFY changed)

public:
    ProgramMenu(std::shared_ptr<ProgramStore> store, PinnedModel *pinned, QObject *parent);

    void setApplet(Plasma::Applet *applet);
    /** The programs are not in groups now: no "Move to…", nothing would be seen of it. */
    void setByName(bool byName);

    QString program() const;
    void setProgram(const QString &id);
    QString name() const;
    RecentFilesModel *files();
    QVariantList actions() const;
    QVariantList management() const;
    QVariantList groups() const;
    bool moved() const;

    /** The id of one of `actions`, `management` or `groups`, or "moveBack". True when the menu is to be closed. */
    Q_INVOKABLE bool run(const QString &id);

Q_SIGNALS:
    void programChanged();
    void changed();
    void failed(const QString &message);

private:
    void uninstall();

    std::shared_ptr<ProgramStore> m_store;
    PinnedModel *m_pinned;
    QPointer<Plasma::Applet> m_applet;
    RecentFilesModel m_files;
    KService::Ptr m_service;
    QString m_program;
    bool m_byName = false;
};
