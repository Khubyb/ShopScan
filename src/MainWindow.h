#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "ThemeManager.h"

#include <QMainWindow>
#include <QImage>

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class CameraController;
class ImagePreview;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void buildInterface();
    void applyTheme();
    void toggleTheme();
    void generateBarcode();
    void uploadBarcodeImage();
    void saveBarcodeImage();
    void startCamera();
    void stopCamera();
    void handleCameraFrame(const QImage &frame);
    void showDecodedNumber(const QString &number);
    void showStatus(const QString &message, bool success);
    void switchPage(int index);

    // Clear helpers
    void clearGeneratedBarcode();
    void clearUploadedImage();
    void clearCameraPreview();

    // Sidebar navigation buttons
    QPushButton *m_navGenerateBtn = nullptr;
    QPushButton *m_navReadBtn     = nullptr;

    // Stacked pages
    QStackedWidget *m_pages = nullptr;

    // ── Generator page ────────────────────────────────────────
    QLineEdit    *m_numberInput     = nullptr;
    ImagePreview *m_barcodePreview  = nullptr;
    QLabel       *m_generatedResult = nullptr;
    QPushButton  *m_saveButton      = nullptr;
    QPushButton  *m_clearGenBtn     = nullptr;   // ✕ on barcode preview

    // ── Reader page ───────────────────────────────────────────
    ImagePreview *m_uploadedPreview  = nullptr;
    QPushButton  *m_clearUploadBtn   = nullptr;  // ✕ on uploaded image
    ImagePreview *m_cameraPreview    = nullptr;
    QPushButton  *m_clearCamBtn      = nullptr;  // ✕ on camera feed
    QLabel       *m_readerResult     = nullptr;
    QLabel       *m_bigNumberLabel   = nullptr;  // big prominent decoded number
    QPushButton  *m_stopCameraButton = nullptr;

    // ── Shared ────────────────────────────────────────────────
    QLabel      *m_statusLabel = nullptr;
    QPushButton *m_themeButton = nullptr;

    QImage m_generatedImage;
    CameraController *m_cameraController = nullptr;

    ThemeManager::Mode       m_mode       = ThemeManager::Mode::Light;
    ThemeManager::StatusKind m_statusKind = ThemeManager::StatusKind::Info;

    int m_currentPage = 0;
};

#endif // MAINWINDOW_H
