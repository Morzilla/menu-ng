/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "iconlook.h"
#include "worker.h"

#include <KIconLoader>

#include <QHash>
#include <QImageReader>
#include <QSet>

#include <cmath>

using namespace Qt::StringLiterals;

namespace
{
// One for all: the answers for the icon theme of now
class Looks : public QObject
{
    Q_OBJECT

public:
    static Looks *self()
    {
        static auto *looks = new Looks(QCoreApplication::instance());
        return looks;
    }

    // Main thread: 1 yes, 0 no, -1 being looked at
    int ask(const QString &name)
    {
        if (const auto known = m_known.constFind(name); known != m_known.cend()) {
            return *known;
        }
        if (name.isEmpty() || m_asked.contains(name)) {
            return -1;
        }
        const QString path = fileOf(name);
        if (path.isEmpty()) {
            m_known.insert(name, 0);
            return 0;
        }
        m_asked.insert(name);
        Ng::later(
            this,
            [path] {
                QImageReader reader(path);
                reader.setScaledSize(QSize(48, 48));
                return IconLook::isOutline(reader.read());
            },
            [this, name, theme = m_theme](bool outline) {
                if (theme != m_theme) {
                    return;
                }
                m_asked.remove(name);
                m_known.insert(name, outline ? 1 : 0);
                Q_EMIT known(name);
            });
        return -1;
    }

Q_SIGNALS:
    void known(const QString &name);
    void themeChanged();

private:
    static QString fileOf(const QString &name)
    {
        const auto inTheme = [](const QString &icon) {
            return KIconLoader::global()->iconPath(icon, -KIconLoader::SizeLarge, true);
        };
        if (!name.startsWith(u'/')) {
            return inTheme(name);
        }
        // (Kirigami.Icon shows the theme's own drawing for a program that names a picture in this folder)
        const QString own = name.startsWith("/usr/share/pixmaps/"_L1) ? inTheme(name.section(u'/', -1).section(u'.', 0, -2)) : QString();
        return own.isEmpty() ? name : own;
    }

    explicit Looks(QObject *parent)
        : QObject(parent)
    {
        connect(KIconLoader::global(), &KIconLoader::iconChanged, this, [this] {
            ++m_theme;
            m_known.clear();
            m_asked.clear();
            Q_EMIT themeChanged();
        });
    }

    QHash<QString, int> m_known;
    QSet<QString> m_asked;
    int m_theme = 0;
};
}

IconLook::IconLook(QObject *parent)
    : QObject(parent)
{
    connect(Looks::self(), &Looks::known, this, [this](const QString &name) {
        if (name == m_source) {
            look();
        }
    });
    connect(Looks::self(), &Looks::themeChanged, this, &IconLook::look);
}

QString IconLook::source() const
{
    return m_source;
}

void IconLook::setSource(const QString &source)
{
    if (source != m_source) {
        m_source = source;
        Q_EMIT sourceChanged();
        look();
    }
}

bool IconLook::outline() const
{
    return m_outline;
}

void IconLook::look()
{
    const int answer = Looks::self()->ask(m_source);
    const bool outline = answer == 1;
    if (answer >= 0 && outline != m_outline) {
        m_outline = outline;
        Q_EMIT outlineChanged();
    }
}

void IconLook::prepare(const QStringList &names)
{
    for (const QString &name : names) {
        Looks::self()->ask(name);
    }
}

bool IconLook::isOutline(const QImage &from)
{
    if (from.isNull()) {
        return false;
    }
    const QImage image = from.convertToFormat(QImage::Format_ARGB32);
    double weight = 0;
    double sums[3] = {0, 0, 0};
    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const double a = qAlpha(line[x]) / 255.0;
            weight += a;
            sums[0] += a * qRed(line[x]);
            sums[1] += a * qGreen(line[x]);
            sums[2] += a * qBlue(line[x]);
        }
    }
    const double area = image.width() * image.height();
    // (a full shape of one colour, or nothing at all, is not a line drawing)
    if (weight < area * 0.02 || weight > area * 0.55) {
        return false;
    }
    double spread = 0;
    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            // (at the very edge the colour of a nearly transparent point means nothing)
            if (const double a = qAlpha(line[x]) / 255.0; a > 0.2) {
                const double r = qRed(line[x]) - sums[0] / weight;
                const double g = qGreen(line[x]) - sums[1] / weight;
                const double b = qBlue(line[x]) - sums[2] / weight;
                spread += a * std::sqrt(r * r + g * g + b * b);
            }
        }
    }
    return spread / weight < 12;
}

#include "iconlook.moc"

#include "moc_iconlook.cpp"
