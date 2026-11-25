#ifndef CAMERAWIDGET_H
#define CAMERAWIDGET_H

#include <QElapsedTimer>
#include <QImage>
#include <QString>
#include <QWidget>

#include <atomic>
#include <future>
#include <memory>
#include <mutex>
#include <thread>

#include <opencv2/videoio.hpp>

class QLabel;
class QPushButton;
class QTimer;
class QResizeEvent;

// Live camera scanner.
//   * "Start Camera" opens the camera (in the background, the window never freezes).
//   * "Stop Camera"  closes it.
//   * As soon as a barcode is read, the camera stops and the picture with the
//     barcode stays on screen (paused) and the number is sent to the window.
//   * A professional viewfinder guide helps the user to aim at the barcode.
class CameraWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CameraWidget(QWidget *parent = nullptr);
    ~CameraWidget() override;

    // Used by the window when the user leaves the page. A paused (detected)
    // picture is kept on screen.
    void stopCamera();

    // Reset camera preview to idle placeholder
    void resetView();
    // Restart a fresh camera scan after a barcode has been detected.
    void restartCamera();

signals:
    void scanningStarted();
    void barcodeDetected(const QString &number);
    void cameraError(const QString &message);
    void cancelDetected();

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void startCamera();
    void checkOpenFinished();
    void readCameraFrame();

private:
    enum class State { Idle, Opening, Scanning, Detected };

    // Shared between the window and the background thread that reads the camera.
    struct GrabState
    {
        std::atomic<bool> run{true};
        std::atomic<int>  failures{0};
        std::mutex        mutex;
        cv::Mat           frame;       // newest picture from the camera
        bool              fresh = false;
    };

    void releaseCameraAsync();
    void pollDecodeResult();
    void handleDecodeResult(const QString &number);
    void showIdleMessage(const QString &text);
    void renderPreview();
    void updateUi();

    // Widgets
    QLabel      *m_titleLabel  = nullptr;
    QLabel      *m_cameraLabel = nullptr;
    QLabel      *m_statusLabel = nullptr;
    QPushButton *m_startBtn    = nullptr;
    QPushButton *m_stopBtn     = nullptr;
    QPushButton *m_cancelBtn   = nullptr;

    QTimer *m_timer     = nullptr;   // reads camera frames
    QTimer *m_openTimer = nullptr;   // waits for the camera to finish opening

    State m_state = State::Idle;

    // Camera and background work
    std::shared_ptr<cv::VideoCapture>                 m_camera;
    std::shared_ptr<GrabState>                        m_grab;
    std::thread                                       m_grabThread;   // reads the camera
    std::future<std::unique_ptr<cv::VideoCapture>>    m_openFuture;
    std::shared_future<void>                          m_releaseFuture;
    std::future<QString>                              m_decodeFuture;

    // Picture currently shown / picture that is being decoded
    QImage  m_shownImage;
    cv::Mat m_decodeFrame;      // full-quality picture that is being decoded
    QElapsedTimer m_decodeGap;  // pause between two decodes (keeps the PC cool)
    QString m_detectedNumber;

    // A number must be read twice in a row before it is accepted.
    QString m_pendingNumber;
    int     m_pendingCount  = 0;
    int     m_missCount     = 0;
    int     m_failedReads   = 0;

    int m_session       = 0;   // changes on every start/stop, drops old results
    int m_decodeSession = 0;
};

#endif // CAMERAWIDGET_H
