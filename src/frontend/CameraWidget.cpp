#include "CameraWidget.h"

#include "BarcodeReader.h"

#include <QColor>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QTimer>
#include <QVBoxLayout>

#include <opencv2/imgproc.hpp>

#ifdef _WIN32
#include <windows.h>
#endif

#include <algorithm>
#include <chrono>
#include <thread>

namespace {

// Converts a camera picture (BGR) to a Qt image.
QImage matToImage(const cv::Mat &m)
{
    cv::Mat rgb;
    if (m.channels() == 1)
        cv::cvtColor(m, rgb, cv::COLOR_GRAY2RGB);
    else if (m.channels() == 4)
        cv::cvtColor(m, rgb, cv::COLOR_BGRA2RGB);
    else
        cv::cvtColor(m, rgb, cv::COLOR_BGR2RGB);

    return QImage(rgb.data, rgb.cols, rgb.rows,
                  static_cast<int>(rgb.step), QImage::Format_RGB888).copy();
}

// Opens the camera quickly in a background thread so the window never freezes.
std::unique_ptr<cv::VideoCapture> openCamera(std::shared_future<void> previousRelease)
{
    // If the camera was closed a moment ago, let that finish first.
    if (previousRelease.valid())
        previousRelease.wait();

    auto cap = std::make_unique<cv::VideoCapture>();

    // Open with DirectShow on Windows for fast instant initialization
    bool opened = cap->open(0, cv::CAP_DSHOW);
    if (!opened)
        opened = cap->open(0);

    if (!opened || !cap->isOpened())
        return nullptr;

    // Request 1280x720 HD with MJPG for smooth, instant frame delivery
    cap->set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));
    cap->set(cv::CAP_PROP_FRAME_WIDTH, 1280);
    cap->set(cv::CAP_PROP_FRAME_HEIGHT, 720);
    cap->set(cv::CAP_PROP_FPS, 30);
    cap->set(cv::CAP_PROP_BUFFERSIZE, 1);

    // Verify first frame is readable
    cv::Mat f;
    for (int i = 0; i < 5; ++i) {
        if (cap->read(f) && !f.empty())
            return cap;
    }

    // Fallback to 640x480 if 720p is not supported by driver
    cap->set(cv::CAP_PROP_FRAME_WIDTH, 640);
    cap->set(cv::CAP_PROP_FRAME_HEIGHT, 480);
    for (int i = 0; i < 5; ++i) {
        if (cap->read(f) && !f.empty())
            return cap;
    }

    return cap;
}

} // namespace

// ─────────────────────────────────────────────────────────────
CameraWidget::CameraWidget(QWidget *parent)
    : QWidget(parent)
{
    // Leave some CPU for the window itself so the program never freezes.
    cv::setNumThreads(2);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    m_titleLabel = new QLabel("Live Camera Scanner");
    m_titleLabel->setObjectName("sectionTitle");
    layout->addWidget(m_titleLabel);

    // Camera picture display (expanded area, no zoom bar clutter)
    m_cameraLabel = new QLabel;
    m_cameraLabel->setAlignment(Qt::AlignCenter);
    m_cameraLabel->setMinimumSize(220, 160);
    m_cameraLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_cameraLabel->setStyleSheet(
        "QLabel { background-color: #111827; color: #94a3b8; border: 2px solid #1e293b; border-radius: 12px; }");
    layout->addWidget(m_cameraLabel, 1);

    // Floating red cross button on the top right of the camera view
    m_cancelBtn = new QPushButton(m_cameraLabel);
    m_cancelBtn->setObjectName("cameraCancelBtn");
    m_cancelBtn->setFixedSize(34, 34);
    m_cancelBtn->setCursor(Qt::PointingHandCursor);
    m_cancelBtn->setText(QString::fromUtf8("\u2715"));
    QFont cFont = m_cancelBtn->font();
    cFont.setPointSize(16);
    cFont.setBold(true);
    m_cancelBtn->setFont(cFont);
    m_cancelBtn->setStyleSheet(
        "QPushButton#cameraCancelBtn { background-color: #ef4444; color: #ffffff; border-radius: 6px; border: none; padding: 0px; margin: 0px; font-size: 16px; font-weight: bold; text-align: center; } "
        "QPushButton#cameraCancelBtn:hover { background-color: #dc2626; } "
        "QPushButton#cameraCancelBtn:pressed { background-color: #b91c1c; }");
    m_cancelBtn->setToolTip("Remove detected product / Cancel scan");

    m_cancelBtn->setVisible(false);
    m_cancelBtn->raise();
    connect(m_cancelBtn, &QPushButton::clicked, this, [this] {
        resetView();
        emit cancelDetected();
    });

    // Start / Stop buttons
    QHBoxLayout *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(10);

    m_startBtn = new QPushButton("  Start Camera");
    m_startBtn->setObjectName("primaryButton");
    m_startBtn->setMinimumHeight(44);
    m_startBtn->setCursor(Qt::PointingHandCursor);

    m_stopBtn = new QPushButton("  Stop Camera");
    m_stopBtn->setObjectName("dangerButton");
    m_stopBtn->setMinimumHeight(44);
    m_stopBtn->setCursor(Qt::PointingHandCursor);

    buttonRow->addWidget(m_startBtn, 1);
    buttonRow->addWidget(m_stopBtn, 1);
    layout->addLayout(buttonRow);

    m_statusLabel = new QLabel;
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setObjectName("pageSubtitle");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_statusLabel);

    m_timer = new QTimer(this);
    m_timer->setInterval(33);
    connect(m_timer, &QTimer::timeout, this, &CameraWidget::readCameraFrame);

    m_openTimer = new QTimer(this);
    m_openTimer->setInterval(50);
    connect(m_openTimer, &QTimer::timeout, this, &CameraWidget::checkOpenFinished);

    connect(m_startBtn, &QPushButton::clicked, this, &CameraWidget::startCamera);
    connect(m_stopBtn,  &QPushButton::clicked, this, &CameraWidget::stopCamera);

    showIdleMessage("Camera is stopped.\nPress \"Start Camera\" to scan a barcode.");
    m_statusLabel->setText("Camera is ready.");
    updateUi();
}

CameraWidget::~CameraWidget()
{
    m_timer->stop();
    m_openTimer->stop();

    if (m_openFuture.valid()) {
        std::unique_ptr<cv::VideoCapture> cap = m_openFuture.get();
        if (cap)
            cap->release();
    }

    if (m_grab)
        m_grab->run = false;
    if (m_grabThread.joinable())
        m_grabThread.join();
    if (m_camera)
        m_camera->release();
    // A running decode (if any) is waited for by the future's destructor.
}

// ─────────────────────────────────────────────────────────────
//  Start / stop
// ─────────────────────────────────────────────────────────────
void CameraWidget::startCamera()
{
    if (m_state == State::Opening || m_state == State::Scanning)
        return;

    // Clear the paused picture and the old result.
    m_shownImage = QImage();
    m_decodeFrame = cv::Mat();
    m_decodeGap.invalidate();
    m_detectedNumber.clear();
    m_pendingNumber.clear();
    m_pendingCount = 0;
    m_missCount = 0;
    m_failedReads = 0;
    ++m_session;

    if (m_camera && m_camera->isOpened()) {
        m_state = State::Scanning;
        if (m_cancelBtn)
            m_cancelBtn->setVisible(false);
        m_statusLabel->setText("Scanning for barcode...");
        updateUi();
        m_timer->start();
        emit scanningStarted();
        return;
    }

    m_state = State::Opening;
    if (m_cancelBtn)
        m_cancelBtn->setVisible(false);
    showIdleMessage("Opening camera...");
    m_statusLabel->setText("Opening camera... please wait a moment.");
    updateUi();
    emit scanningStarted();

    // If an earlier open is still running, just wait for that one.
    if (!m_openFuture.valid()) {
        m_openFuture = std::async(std::launch::async, openCamera, m_releaseFuture);
    }
    m_openTimer->start();
}

void CameraWidget::checkOpenFinished()
{
    if (!m_openFuture.valid()) {
        m_openTimer->stop();
        return;
    }
    if (m_openFuture.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
        return;

    m_openTimer->stop();
    std::unique_ptr<cv::VideoCapture> cap = m_openFuture.get();

    // The user pressed Stop while the camera was still opening.
    if (m_state != State::Opening) {
        if (cap) {
            std::shared_ptr<cv::VideoCapture> shared(std::move(cap));
            m_releaseFuture = std::async(std::launch::async, [shared]() mutable {
                shared->release();
                shared.reset();
            }).share();
        }
        return;
    }

    if (!cap || !cap->isOpened()) {
        m_state = State::Idle;
        const QString message =
            "Could not open the camera. Check that your webcam is connected and not used by another app.";
        showIdleMessage("Camera unavailable");
        m_statusLabel->setText(message);
        updateUi();
        emit cameraError(message);
        return;
    }

    m_camera = std::shared_ptr<cv::VideoCapture>(std::move(cap));
    m_grab = std::make_shared<GrabState>();

    // A background thread reads the camera all the time, so the window never
    // waits for the camera.
    m_grabThread = std::thread([cam = m_camera, st = m_grab]() {
        while (st->run) {
            cv::Mat f;
            if (cam->read(f) && !f.empty()) {
                std::lock_guard<std::mutex> lock(st->mutex);
                st->frame = std::move(f);
                st->fresh = true;
                st->failures = 0;
            } else {
                ++st->failures;
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
    });

    m_state = State::Scanning;
    m_statusLabel->setText(
        "Camera is running. Hold the barcode inside the camera view.");
    updateUi();
    m_timer->start();
}

void CameraWidget::releaseCameraAsync()
{
    if (!m_camera)
        return;

    // Stop the reading thread, then close the camera, all in the background
    // (closing a webcam can take a moment).
    if (m_grab)
        m_grab->run = false;

    std::shared_ptr<cv::VideoCapture> cam = std::move(m_camera);
    std::shared_ptr<GrabState> grab = std::move(m_grab);
    std::thread worker = std::move(m_grabThread);

    m_releaseFuture = std::async(std::launch::async,
                                 [cam, grab, worker = std::move(worker)]() mutable {
        if (worker.joinable())
            worker.join();
        cam->release();
    }).share();
}

void CameraWidget::stopCamera()
{
    // A paused picture with a detected barcode stays on screen.
    if (m_state == State::Detected || m_state == State::Idle)
        return;

    if (m_cancelBtn)
        m_cancelBtn->setVisible(false);

    m_timer->stop();
    ++m_session;                 // any decode still running is ignored
    m_state = State::Idle;
    releaseCameraAsync();

    m_shownImage = QImage();
    m_pendingNumber.clear();
    m_pendingCount = 0;

    showIdleMessage("Camera is stopped.\nPress \"Start Camera\" to scan a barcode.");
    m_statusLabel->setText("Camera stopped.");
    updateUi();
}

// ─────────────────────────────────────────────────────────────
//  Frames and decoding
// ─────────────────────────────────────────────────────────────
void CameraWidget::readCameraFrame()
{
    if (m_state != State::Scanning || !m_camera || !m_grab)
        return;

    pollDecodeResult();
    if (m_state != State::Scanning)     // a barcode was just found: stay paused
        return;

    // Take the newest picture from the camera thread (does not wait).
    cv::Mat frame;
    {
        std::lock_guard<std::mutex> lock(m_grab->mutex);
        if (m_grab->fresh) {
            frame = std::move(m_grab->frame);
            m_grab->fresh = false;
        }
    }

    if (frame.empty()) {
        if (m_grab->failures.load() > 150) {
            const QString message = "The camera stopped sending pictures.";
            stopCamera();
            m_statusLabel->setText(message);
            emit cameraError(message);
        }
        return;
    }

    // Digital zoom is removed: use full camera frame for maximum clarity and coverage.
    cv::Mat view = frame;

    // 1) Live picture: shrink to the size of the preview first. This is much
    //    cheaper than converting and scaling the full picture every time.
    const QSize box = m_cameraLabel->size();
    if (box.width() >= 10 && box.height() >= 10) {
        const double sc = std::min(static_cast<double>(box.width()) / view.cols,
                                   static_cast<double>(box.height()) / view.rows);
        cv::Mat small;
        cv::resize(view, small,
                   cv::Size(std::max(1, cvRound(view.cols * sc)),
                            std::max(1, cvRound(view.rows * sc))),
                   0, 0, sc < 1.0 ? cv::INTER_AREA : cv::INTER_LINEAR);
        m_shownImage = matToImage(small);
        renderPreview();
    }

    // 2) Barcode reading in a background thread, one picture at a time, with a
    //    short pause in between. The full quality picture is used here.
    if (!m_decodeFuture.valid()
        && (!m_decodeGap.isValid() || m_decodeGap.elapsed() >= 40)) {
        m_decodeFrame = view.clone();
        m_decodeSession = m_session;
        m_decodeFuture = std::async(std::launch::async, [mat = m_decodeFrame]() {
#ifdef _WIN32
            // Reading the barcode must never slow down the window.
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
            cv::Mat gray;
            if (mat.channels() == 1)
                gray = mat;
            else if (mat.channels() == 4)
                cv::cvtColor(mat, gray, cv::COLOR_BGRA2GRAY);
            else
                cv::cvtColor(mat, gray, cv::COLOR_BGR2GRAY);

            const QImage img(gray.data, gray.cols, gray.rows,
                             static_cast<int>(gray.step), QImage::Format_Grayscale8);
            return BarcodeReader::decodeImage(img);
        });
    }
}

void CameraWidget::pollDecodeResult()
{
    if (!m_decodeFuture.valid())
        return;
    if (m_decodeFuture.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
        return;

    const QString number = m_decodeFuture.get();
    m_decodeGap.restart();

    // Ignore results that belong to an earlier start/stop.
    if (m_decodeSession != m_session || m_state != State::Scanning)
        return;

    handleDecodeResult(number);
}

void CameraWidget::handleDecodeResult(const QString &number)
{
    if (number.isEmpty()) {
        if (++m_missCount >= 4) {          // lost the barcode: start counting again
            m_pendingNumber.clear();
            m_pendingCount = 0;
        }
        return;
    }

    m_missCount = 0;
    m_pendingNumber = number;
    m_pendingCount = 1;

    m_timer->stop();
    m_state = State::Detected;
    m_detectedNumber = number;
    m_shownImage = matToImage(m_decodeFrame);   // the picture in which the barcode was read

    renderPreview();
    if (m_cancelBtn) {
        m_cancelBtn->move(m_cameraLabel->width() - m_cancelBtn->width() - 8, 8);
        m_cancelBtn->setVisible(true);
        m_cancelBtn->raise();
    }
    m_statusLabel->setText("Barcode detected: " + number
                           + ". Camera paused. Click \"Add More Items\" to scan another product.");
    updateUi();
    emit barcodeDetected(number);
}

// ─────────────────────────────────────────────────────────────
//  Drawing & Preview
// ─────────────────────────────────────────────────────────────
void CameraWidget::resetView()
{
    m_timer->stop();
    ++m_session;
    m_state = State::Idle;
    releaseCameraAsync();
    if (m_cancelBtn)
        m_cancelBtn->setVisible(false);
    m_shownImage = QImage();
    m_decodeFrame = cv::Mat();
    m_detectedNumber.clear();
    m_pendingNumber.clear();
    m_pendingCount = 0;
    m_missCount = 0;
    showIdleMessage("Camera is stopped.\nPress \"Start Camera\" to scan a barcode.");
    m_statusLabel->setText("Camera is ready.");
    updateUi();
}

void CameraWidget::restartCamera()
{
    if (m_camera && m_camera->isOpened()) {
        m_shownImage = QImage();
        m_decodeFrame = cv::Mat();
        m_decodeGap.invalidate();
        m_detectedNumber.clear();
        m_pendingNumber.clear();
        m_pendingCount = 0;
        m_missCount = 0;
        m_failedReads = 0;
        ++m_session;

        m_state = State::Scanning;
        if (m_cancelBtn)
            m_cancelBtn->setVisible(false);
        m_statusLabel->setText("Scanning for barcode...");
        updateUi();
        m_timer->start();
        emit scanningStarted();
    } else {
        resetView();
        startCamera();
    }
}

void CameraWidget::showIdleMessage(const QString &text)
{
    const QSize sz = m_cameraLabel->size();
    const int w = std::max(200, sz.width());
    const int h = std::max(150, sz.height());

    QPixmap pm(w, h);
    pm.fill(QColor(17, 24, 39)); // modern dark slate background

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Subtle center viewfinder outline
    const int boxW = static_cast<int>(w * 0.75);
    const int boxH = static_cast<int>(h * 0.50);
    const QRect box((w - boxW) / 2, (h - boxH) / 2 - 8, boxW, boxH);
    p.setPen(QPen(QColor(51, 65, 85), 2, Qt::DashLine));
    p.setBrush(QColor(15, 23, 42, 180));
    p.drawRoundedRect(box, 10, 10);

    // Camera Icon & message
    QFont iconFont = p.font();
    iconFont.setPointSize(24);
    p.setFont(iconFont);
    p.setPen(QColor(148, 163, 184));
    p.drawText(QRect(0, box.center().y() - 36, w, 36), Qt::AlignCenter, QString::fromUtf8("\U0001F4F7"));

    QFont textFont = p.font();
    textFont.setPointSize(11);
    textFont.setBold(true);
    p.setFont(textFont);
    p.setPen(QColor(226, 232, 240));
    p.drawText(QRect(0, box.center().y() + 4, w, 22), Qt::AlignCenter,
               m_state == State::Opening ? "Initializing Camera..." : "Camera Scanner Inactive");

    QFont subFont = p.font();
    subFont.setPointSize(9);
    subFont.setBold(false);
    p.setFont(subFont);
    p.setPen(QColor(148, 163, 184));
    p.drawText(QRect(0, box.center().y() + 26, w, 20), Qt::AlignCenter,
               m_state == State::Opening ? "Connecting to webcam device, please wait..." : "Click \"Start Camera\" to begin scanning barcodes");

    p.end();
    m_cameraLabel->setPixmap(pm);
}

void CameraWidget::renderPreview()
{
    if (m_shownImage.isNull())
        return;

    const QSize target = m_cameraLabel->size();
    if (target.width() < 10 || target.height() < 10)
        return;

    QPixmap pm = QPixmap::fromImage(m_shownImage)
                     .scaled(target, Qt::KeepAspectRatio,
                              m_state == State::Scanning ? Qt::FastTransformation
                                                         : Qt::SmoothTransformation);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRect r = pm.rect();

    if (m_state == State::Detected) {
        // Crisp emerald frame & header banner on paused picture
        const QColor green(16, 185, 129);
        p.setPen(QPen(green, 6));
        p.setBrush(Qt::NoBrush);
        p.drawRect(r.adjusted(3, 3, -3, -3));

        QFont f = p.font();
        f.setBold(true);
        f.setPointSize(14);
        p.setFont(f);
        const QRect banner(0, 0, r.width(), 44);
        p.fillRect(banner, QColor(16, 185, 129, 235));
        p.setPen(Qt::white);
        p.drawText(banner, Qt::AlignCenter,
                   QString::fromUtf8("\u2714  BARCODE DETECTED: ") + m_detectedNumber);
    } else if (m_state == State::Scanning) {
        // High-tech viewfinder box: 78% width, 38% height
        const int bw = static_cast<int>(r.width() * 0.78);
        const int bh = static_cast<int>(r.height() * 0.38);
        const QRect box((r.width() - bw) / 2, (r.height() - bh) / 2, bw, bh);

        // Darken outside regions (letterbox scrim) to focus user on scanning zone
        QRegion outer(r);
        outer = outer.subtracted(QRegion(box));
        p.setClipRegion(outer);
        p.fillRect(r, QColor(0, 0, 0, 95));
        p.setClipping(false);

        // Viewfinder boundary
        QPen dashed(QColor(255, 255, 255, 160), 1.5, Qt::DashLine);
        p.setPen(dashed);
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(box, 8, 8);

        // Corner reticle brackets (cyan accent)
        const QColor accent(56, 189, 248);
        p.setPen(QPen(accent, 4, Qt::SolidLine, Qt::RoundCap));
        const int len = std::max(18, std::min(bw, bh) / 5);
        const QPoint tl = box.topLeft(), tr = box.topRight(),
                     bl = box.bottomLeft(), br = box.bottomRight();
        p.drawLine(tl, tl + QPoint(len, 0));  p.drawLine(tl, tl + QPoint(0, len));
        p.drawLine(tr, tr + QPoint(-len, 0)); p.drawLine(tr, tr + QPoint(0, len));
        p.drawLine(bl, bl + QPoint(len, 0));  p.drawLine(bl, bl + QPoint(0, -len));
        p.drawLine(br, br + QPoint(-len, 0)); p.drawLine(br, br + QPoint(0, -len));
    }

    p.end();
    m_cameraLabel->setPixmap(pm);
}

void CameraWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_cancelBtn && m_cancelBtn->isVisible()) {
        m_cancelBtn->move(m_cameraLabel->width() - m_cancelBtn->width() - 8, 8);
        m_cancelBtn->raise();
    }
    if (m_state == State::Idle || m_state == State::Opening)
        showIdleMessage(m_state == State::Opening ? "Opening camera..." : "Camera is stopped.");
    else
        renderPreview();
}

void CameraWidget::updateUi()
{
    const bool running = (m_state == State::Opening || m_state == State::Scanning);
    m_startBtn->setEnabled(!running);
    m_stopBtn->setEnabled(running);
}
