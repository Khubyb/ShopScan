#ifndef CAMERACONTROLLER_H
#define CAMERACONTROLLER_H

#include <QObject>
#include <QImage>

class QCamera;
class QMediaCaptureSession;
class QVideoSink;

class CameraController : public QObject
{
    Q_OBJECT
    

public:
    explicit CameraController(QObject *parent = nullptr);
    ~CameraController() override;

    bool hasCamera() const;
    void start();
    void stop();

signals:
    void frameReady(const QImage &image);
    void cameraError(const QString &message);

private:
    QCamera *m_camera = nullptr;
    QMediaCaptureSession *m_captureSession = nullptr;
    QVideoSink *m_videoSink = nullptr;
    bool m_hasCamera = false;
};

#endif // CAMERACONTROLLER_H
