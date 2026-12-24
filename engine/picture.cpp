/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "picture.h"

#include <KConfigGroup>
#include <KFileItem>
#include <KIO/PreviewJob>
#include <KSharedConfig>

#include <QCache>
#include <QMimeDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QQuickWindow>

// The last few, so that the menu opens with its pictures instead of filling up again (12 MB: the large cover asks for
// one of 1 to 3 MB)
static QCache<QString, QImage> &kept()
{
    static QCache<QString, QImage> cache(12 * 1024);
    return cache;
}

// The kinds of files that have a picture in the file manager have one here (left alone, KIO knows only of images)
static QStringList previewers()
{
    const auto config = KSharedConfig::openConfig(QStringLiteral("dolphinrc"));
    return config->group(QStringLiteral("PreviewSettings")).readEntry("Plugins", KIO::PreviewJob::defaultPlugins());
}

FilePicture::FilePicture(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    m_ask.setSingleShot(true);
    m_ask.setInterval(0);
    connect(&m_ask, &QTimer::timeout, this, &FilePicture::ask);
    // (a preview may take its time: the icon does not wait for it for ever)
    m_patience.setSingleShot(true);
    m_patience.setInterval(350);
    connect(&m_patience, &QTimer::timeout, this, [this] {
        setSettled(true);
    });
}

FilePicture::~FilePicture()
{
    if (m_job) {
        m_job->kill();
    }
}

QUrl FilePicture::source() const
{
    return m_source;
}

QString FilePicture::mimeType() const
{
    return m_mimeType;
}

qreal FilePicture::radius() const
{
    return m_radius;
}

bool FilePicture::ready() const
{
    return !m_image.isNull();
}

bool FilePicture::settled() const
{
    return m_settled;
}

const QImage &FilePicture::image() const
{
    return m_image;
}

void FilePicture::setSettled(bool settled)
{
    if (settled) {
        m_patience.stop();
    }
    if (settled != m_settled) {
        m_settled = settled;
        Q_EMIT settledChanged();
    }
}

QString FilePicture::iconName() const
{
    const QMimeDatabase db;
    const QMimeType type = m_mimeType.isEmpty() ? db.mimeTypeForFile(m_source.fileName(), QMimeDatabase::MatchExtension) : db.mimeTypeForName(m_mimeType);
    return type.isValid() ? type.iconName() : QStringLiteral("text-x-generic");
}

void FilePicture::setSource(const QUrl &source)
{
    if (source != m_source) {
        m_source = source;
        setImage({});
        setSettled(source.isEmpty());
        m_ask.start();
        Q_EMIT sourceChanged();
    }
}

void FilePicture::setMimeType(const QString &type)
{
    if (type != m_mimeType) {
        m_mimeType = type;
        m_ask.start();
        Q_EMIT sourceChanged();
    }
}

void FilePicture::setRadius(qreal radius)
{
    if (!qFuzzyCompare(radius, m_radius)) {
        m_radius = radius;
        update();
        Q_EMIT radiusChanged();
    }
}

void FilePicture::geometryChange(const QRectF &now, const QRectF &before)
{
    QQuickPaintedItem::geometryChange(now, before);
    if (now.size() != before.size()) {
        m_ask.start();
    }
}

void FilePicture::itemChange(ItemChange change, const ItemChangeData &data)
{
    QQuickPaintedItem::itemChange(change, data);
    if (change == ItemVisibleHasChanged || change == ItemSceneChange) {
        m_ask.start();
    }
}

void FilePicture::setImage(const QImage &image)
{
    const bool was = ready();
    m_image = image;
    // (it is measured and laid down in its own points: with the scale of the screen in it a brush would repeat it)
    m_image.setDevicePixelRatio(1);
    update();
    if (was != ready()) {
        Q_EMIT readyChanged();
    }
    if (ready()) {
        setSettled(true);
    }
}

void FilePicture::ask()
{
    if (m_job) {
        m_job->disconnect(this);
        m_job->kill();
    }
    if (!m_source.isLocalFile()) {
        setSettled(true);
        return;
    }
    if (!isVisible() || !window() || width() < 1 || height() < 1) {
        return;
    }
    const qreal dpr = window()->effectiveDevicePixelRatio();
    // (a preview keeps the proportions of the file and here it is cut: asked larger, or a tall page would be blurred)
    const int side = int(std::ceil(std::max(width(), height()) * 1.5));
    const QString key = m_source.toLocalFile() + QLatin1Char('|') + QString::number(int(side * dpr));
    if (const QImage *image = kept().object(key); image && m_image.isNull()) {
        setImage(*image); // (shown at once; asked again all the same: the file may have changed)
    }
    KFileItem item(m_source, m_mimeType.isEmpty() ? QMimeDatabase().mimeTypeForFile(m_source.fileName(), QMimeDatabase::MatchExtension).name() : m_mimeType);
    const QStringList plugins = previewers();
    auto *job = KIO::filePreview({item}, QSize(side, side), &plugins);
    job->setDevicePixelRatio(dpr);
    job->setUiDelegate(nullptr);
    m_job = job;
    connect(job, &KIO::PreviewJob::generated, this, [this, key](const KFileItem &, const QImage &preview) {
        if (!preview.isNull()) {
            kept().insert(key, new QImage(preview), std::max<int>(1, preview.sizeInBytes() / 1024));
            setImage(preview);
        }
    });
    connect(job, &KJob::finished, this, [this] {
        setSettled(true);
    });
    if (!m_settled) {
        m_patience.start();
    }
}

void FilePicture::paint(QPainter *painter)
{
    if (m_image.isNull()) {
        return;
    }
    const QRectF box = boundingRect();
    QRectF part(QPointF(0, 0), QSizeF(m_image.size()));
    const qreal wanted = box.width() / box.height();
    if (part.width() / part.height() > wanted) {
        const qreal w = part.height() * wanted;
        part = QRectF((part.width() - w) / 2, 0, w, part.height());
    } else {
        // (of a page, the top says more than the middle)
        const qreal h = part.width() / wanted;
        const bool page = part.height() > part.width() * 1.2;
        part = QRectF(0, page ? 0 : (part.height() - h) / 2, part.width(), h);
    }
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath shape;
    shape.addRoundedRect(box, m_radius, m_radius);
    // (as a brush and not a clip: a clip has jagged corners)
    QBrush brush(m_image);
    QTransform fit;
    fit.translate(box.x(), box.y());
    fit.scale(box.width() / part.width(), box.height() / part.height());
    fit.translate(-part.x(), -part.y());
    brush.setTransform(fit);
    painter->fillPath(shape, brush);
}

#include "moc_picture.cpp"
