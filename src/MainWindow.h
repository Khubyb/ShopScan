#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "ThemeManager.h"

#include <QMainWindow>
#include <QImage>

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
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
    void showDecodedNumber(const QString &number);
    void showStatus(const QString &message, bool success);
    void switchPage(int index);

    // Clear helpers
    void clearGeneratedBarcode();
    void clearUploadedImage();

    // Sidebar navigation buttons
    QPushButton *m_navGenerateBtn = nullptr;
    QPushButton *m_navReadBtn     = nullptr;

    // Stacked pages
    QStackedWidget *m_pages = nullptr;

    // ── Generator page ────────────────────────────────────────
    QLineEdit    *m_numberInput     = nullptr;
    ImagePreview *m_barcodePreview  = nullptr;
    QPushButton  *m_saveButton      = nullptr;
    QPushButton  *m_clearGenBtn     = nullptr;   // ✕ on barcode preview

    // ── Reader page ───────────────────────────────────────────
    ImagePreview *m_uploadedPreview  = nullptr;
    QPushButton  *m_clearUploadBtn   = nullptr;  // ✕ on uploaded image
    QLabel       *m_bigNumberLabel   = nullptr;  // big prominent decoded number

    // ── Shared ────────────────────────────────────────────────
    QLabel      *m_statusLabel = nullptr;
    QPushButton *m_themeButton = nullptr;

    QImage m_generatedImage;

    ThemeManager::Mode       m_mode       = ThemeManager::Mode::Light;
    ThemeManager::StatusKind m_statusKind = ThemeManager::StatusKind::Info;

    int m_currentPage = 0;
};

#endif // MAINWINDOW_H
