/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Whether an icon is a drawing in one colour (NeoLine and the like), which wants a coloured tile behind it, or a picture
// with colours of its own, which is shown as it is.

#pragma once

#include <QImage>
#include <QObject>
#include <QtQmlIntegration>

class IconLook : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    /** The name of an icon, or the path of its file. */
    Q_PROPERTY(QString source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(bool outline READ outline NOTIFY outlineChanged)

public:
    explicit IconLook(QObject *parent = nullptr);

    QString source() const;
    void setSource(const QString &source);
    bool outline() const;

    static bool isOutline(const QImage &image);
    /** Looked at in advance, so that the first page does not change under the eyes. */
    static void prepare(const QStringList &names);

Q_SIGNALS:
    void sourceChanged();
    void outlineChanged();

private:
    void look();

    QString m_source;
    bool m_outline = false;
};
