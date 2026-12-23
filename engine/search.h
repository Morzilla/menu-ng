/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The search. The programs and the settings pages are answered at once, from what is already known; files, folders,
// sums and the rest come from KRunner as each of its parts finds them. What is shown keeps its place: a late answer
// goes after the ones that are there.

#pragma once

#include <KRunner/QueryMatch>

#include <QObject>
#include <QTimer>
#include <QtQmlIntegration>

#include <memory>

#include "filefacts.h"
#include "lines.h"
#include "settingspages.h"
#include "words.h"

namespace KRunner
{
class RunnerManager;
}
class FrequentModel;
class ProgramStore;

class SearchModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Of the engine")
    /** What is typed. */
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    /** "all", or one of the kinds: "programs", "files", "folders", "settings", "answers", "other". */
    Q_PROPERTY(QString kind READ kind WRITE setKind NOTIFY kindChanged)
    /** The pills: [{kind, title, total}], "all" first; only the kinds that have something. */
    Q_PROPERTY(QVariantList kinds READ kinds NOTIFY changed)
    Q_PROPERTY(LinesModel *lines READ lines CONSTANT)
    /** The best hit, as a cell; empty when there is none yet. */
    Q_PROPERTY(QVariantMap best READ best NOTIFY changed)
    /** Something may still arrive. */
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    /** Everything has answered and there is nothing. */
    Q_PROPERTY(bool nothing READ nothing NOTIFY changed)
    /** Set it as soon as the selection leaves the best hit: from then on nothing changes place until the text changes. */
    Q_PROPERTY(bool held READ held WRITE setHeld NOTIFY heldChanged)
    Q_PROPERTY(int columns READ columns WRITE setColumns NOTIFY columnsChanged)
    /** How many of each kind when all are shown (2). */
    Q_PROPERTY(int few READ few WRITE setFew NOTIFY fewChanged)

public:
    /** Characters: a whole document pasted by mistake is not a search. */
    static constexpr int MostText = 300;

    SearchModel(std::shared_ptr<ProgramStore> store, FrequentModel *frequent, QObject *parent);
    ~SearchModel() override;

    QString text() const;
    void setText(const QString &text);
    QString kind() const;
    void setKind(const QString &kind);
    QVariantList kinds() const;
    LinesModel *lines();
    QVariantMap best() const;
    bool running() const;
    bool nothing() const;
    bool held() const;
    void setHeld(bool held);
    int columns() const;
    void setColumns(int columns);
    int few() const;
    void setFew(int few);

    /** The menu is open: the settings pages are looked up, so that the first letter finds them. */
    void setActive(bool active);
    void setRecentAllowed(bool allowed);

    /** Opens it. True when the menu is to be closed. */
    Q_INVOKABLE bool run(const QString &key);
    /** One of the "actions" of a cell. */
    Q_INVOKABLE bool runAction(const QString &key, const QString &action);
    /** Enter in the field: the best hit. While something that fits better may still arrive it waits for it, under a
     *  second; then `done` is emitted, or `noBest`. */
    Q_INVOKABLE bool runBest();
    /** The text for Text.StyledText, with the words typed in this colour. */
    Q_INVOKABLE QString mark(const QString &text, const QString &typed, const QColor &colour, bool underline = false) const;

Q_SIGNALS:
    void textChanged();
    void kindChanged();
    void changed();
    void runningChanged();
    void heldChanged();
    void columnsChanged();
    void fewChanged();
    /** The best hit asked for with runBest() has been opened: close the menu. */
    void done();
    /** Enter was pressed, everything has answered and there is no best hit: open what is selected. */
    void noBest();
    /** A part of KRunner wants this text in the field. */
    void textRequested(const QString &text);

private:
    struct Found {
        QString key;
        QString kind;
        QString name;
        QString subtitle;
        QVariant icon;
        QColor tint;
        QUrl url;
        QString mimeType;
        Ng::FileFacts facts;
        SettingsPage page;
        KRunner::QueryMatch match;
        int source = -1; // which manager; -1: ours
        int rank = 0;
        bool stale = false; // of the text before this one, still fitting: until the answers are in
    };
    struct Source {
        KRunner::RunnerManager *manager = nullptr;
        QList<Found> found;
        bool finished = true;
        int facts = 0; // answers waiting for the disk
    };
    enum { Files = 0, Answers = 1 };

    void makeManagers();
    void launch();
    void searchOurs();
    void take(int source, const QList<KRunner::QueryMatch> &matches);
    void finish(int source);
    void dropStale(int source);
    void publish();
    int scoreOf(const Found &found) const;
    void chooseBest(const QHash<QString, const Found *> &byKey, const QStringList &inOrder);
    void openIfWaiting();
    QVariantMap cellOf(const Found &found) const;
    const Found *find(const QString &key) const;
    void updateRunning();
    QString titleOf(const QString &kind, bool others) const;

    std::shared_ptr<ProgramStore> m_store;
    FrequentModel *m_frequent;
    LinesModel m_lines;
    QList<SettingsPage> m_pages;
    QList<Found> m_ours;
    Source m_sources[2];
    QHash<QString, QStringList> m_shown; // kind -> keys, in their places
    QStringList m_order; // of the kinds
    QHash<QString, Ng::FileFacts> m_facts;
    QTimer m_launch;
    QTimer m_patience;
    QTimer m_settle; // running: the best hit may still change
    // What the lists of ours are found by, ready to be compared
    QList<Ng::Findable> m_programWords;
    QList<Ng::Findable> m_pageWords;
    bool m_wordsReady = false;
    QString m_text;
    QString m_kind = QStringLiteral("all");
    QString m_best;
    int m_question = 0;
    int m_columns = 2;
    int m_few = 2;
    bool m_held = false;
    bool m_running = false;
    bool m_waiting = false; // Enter was pressed before anything arrived
    bool m_pagesAsked = false;
    bool m_recentAllowed = true;
};
