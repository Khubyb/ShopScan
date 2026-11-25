#ifndef IMAGEPREVIEW_H
#define IMAGEPREVIEW_H

#include <QFrame>
#include <QImage>
#include <QString>

// A preview box that always shows the WHOLE image.
// The image is scaled to fit inside the box (keeping its proportions) every
// time the box is painted, so resizing the window never crops the picture.
class ImagePreview : public QFrame
{
    Q_OBJECT

public:
    explicit ImagePreview(const QString &placeholder, QWidget *parent = nullptr);

    void setImage(const QImage &image);
    void clearImage();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QImage m_image;
    QString m_placeholder;
};

#endif // IMAGEPREVIEW_H
