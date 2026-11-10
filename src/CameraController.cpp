#include "CameraController.h"

#include <QCamera>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QVideoSink>
#include <QVideoFrame>

CameraController::CameraController(QObject *parent)
    : QObject(parent)
{
    const QCameraDevice cameraDevice = QMediaDevices::defaultVideoInput();

    if (cameraDevice.isNull()) {
        m_hasCamera = false;
        return;
    }

    m_hasCamera = true;
    m_camera = new QCamera(cameraDevice, this);
    m_captureSession = new QMediaCaptureSession(this);
    m_videoSink = new QVideoSink(this);

    m_captureSession->setCamera(m_camera);
    m_captureSession->setVideoSink(m_videoSink);

    connect(m_videoSink, &QVideoSink::videoFrameChanged,
            this, [this](const QVideoFrame &frame) {
        if (!frame.isValid())
            return;

        const QImage image = frame.toImage();
        if (!image.isNull())
            emit frameReady(image);
    });

    connect(m_camera, &QCamera::errorOccurred,
            this, [this](QCamera::Error, const QString &message) {
        emit cameraError(message);
    });
}

CameraController::~CameraController()
{
    stop();
}

bool CameraController::hasCamera() const
{
    return m_hasCamera;
}

void CameraController::start()
{
    if (!m_hasCamera || !m_camera) {
        emit cameraError("No laptop camera was detected.");
        return;
    }

    m_camera->start();
}

void CameraController::stop()
{
    if (m_camera)
        m_camera->stop();
}
