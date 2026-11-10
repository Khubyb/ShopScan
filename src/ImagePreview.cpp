#include "ImagePreview.h"

#include <QPainter>
#include <QSizePolicy>

ImagePreview::ImagePreview(const QString &placeholder, QWidget *parent)
    : QFrame(parent), m_placeholder(placeholder)
{
    setObjectName("preview");
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ImagePreview::setImage(const QImage &image)
{
    m_image = image;
    update();
}

void ImagePreview::clearImage()
{
    m_image = QImage();
    update();
}

QSize ImagePreview::sizeHint() const
{
    return QSize(260, 140);
}

QSize ImagePreview::minimumSizeHint() const
{
    return QSize(120, 80);
}

void ImagePreview::paintEvent(QPaintEvent *event)
{
    // Draws the background and dashed border from the style sheet.
    QFrame::paintEvent(event);

    QPainter painter(this);
    const QRect area = contentsRect().adjusted(10, 10, -10, -10);
    if (area.width() <= 0 || area.height() <= 0)
        return;

    if (m_image.isNull()) {
        painter.setPen(palette().color(foregroundRole()));
        painter.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, m_placeholder);
        return;
    }

    // Fit the whole image inside the box without distortion, centered.
    QSize target = m_image.size();
    target.scale(area.size(), Qt::KeepAspectRatio);

    QRect targetRect(QPoint(0, 0), target);
    targetRect.moveCenter(area.center());

    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.drawImage(targetRect, m_image);
}
