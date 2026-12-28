/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Everything the menu shows, in one object. Made with the widget and nearly empty until the menu opens.

#pragma once

#include <QObject>
#include <QTimer>
#include <QtQmlIntegration>

#include <memory>

#include "pinned.h"
#include "programmenu.h"
#include "programs.h"
#include "search.h"
#include "session.h"
#include "usage.h"

namespace KActivities
{
class Consumer;
}

/** The texts of the interface: Words.t("Pinned", "Fissati"). Italian when the desktop is in Italian, else English. */
class Words : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool italian READ italian CONSTANT)
    /** "Dolphin NG", or the name of the file manager used here. */
    Q_PROPERTY(QString fileManager READ fileManager CONSTANT)

public:
    using QObject::QObject;

    static bool italian();
    static QString fileManager();
    Q_INVOKABLE static QString t(const QString &en, const QString &it);
    /** "Good evening". */
    Q_INVOKABLE static QString greeting(const QDateTime &when);
    /** "Thursday 24 December · 18:42", the time as the desktop writes it. */
    Q_INVOKABLE static QString today(const QDateTime &when);
};

class MenuEngine : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    /** The attached Plasmoid: for adding a program to its panel. */
    Q_PROPERTY(QObject *applet READ applet WRITE setApplet NOTIFY appletChanged)
    /** The menu is open. Nothing is read, asked or counted while it is closed. */
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    /** The switch of the widget: recent files, here, in the menu of a program and in the search. */
    Q_PROPERTY(bool recentFilesAllowed READ recentFilesAllowed WRITE setRecentFilesAllowed NOTIFY recentFilesAllowedChanged)

    Q_PROPERTY(ProgramsPage *programs READ programs CONSTANT)
    Q_PROPERTY(PinnedModel *pinned READ pinned CONSTANT)
    Q_PROPERTY(FrequentModel *frequent READ frequent CONSTANT)
    Q_PROPERTY(RecentFilesModel *recent READ recent CONSTANT)
    Q_PROPERTY(SearchModel *search READ search CONSTANT)
    Q_PROPERTY(ProgramMenu *programMenu READ programMenu CONSTANT)
    Q_PROPERTY(Session *session READ session CONSTANT)

public:
    explicit MenuEngine(QObject *parent = nullptr);
    ~MenuEngine() override;

    QObject *applet() const;
    void setApplet(QObject *applet);
    bool active() const;
    void setActive(bool active);
    bool recentFilesAllowed() const;
    void setRecentFilesAllowed(bool allowed);

    ProgramsPage *programs();
    PinnedModel *pinned();
    FrequentModel *frequent();
    RecentFilesModel *recent();
    SearchModel *search();
    ProgramMenu *programMenu();
    Session *session();

    /** Dolphin NG's list of what happened lately. */
    Q_INVOKABLE void openRecentList();

Q_SIGNALS:
    void appletChanged();
    void activeChanged();
    void recentFilesAllowedChanged();
    /** Something asked for could not be done; the message is for the user. */
    void failed(const QString &message);

private:
    void prepare();
    void refresh();
    QHash<QString, double> scoresOf(const QList<Usage::Used> &used) const;
    /** In the menu while it is open, as a notification once it has closed. */
    void tell(const QString &message);

    std::shared_ptr<ProgramStore> m_store;
    KActivities::Consumer *m_activities;
    ProgramsPage m_programs;
    PinnedModel m_pinned;
    FrequentModel m_frequent;
    RecentFilesModel m_recent;
    SearchModel m_search;
    ProgramMenu m_programMenu;
    Session m_session;
    QObject *m_applet = nullptr;
    QTimer m_prepare;
    int m_question = 0;
    bool m_active = false;
    bool m_recentAllowed = true;
};
