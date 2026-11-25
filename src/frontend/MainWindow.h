#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "Product.h"
#include "ThemeManager.h"

#include <QMainWindow>
#include <QImage>

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QFrame;
class ImagePreview;
class CameraWidget;
class OrderPage;
class ProductRepository;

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
    QPushButton *m_navPosBtn      = nullptr;   // NEW: POS page

    // Stacked pages
    QStackedWidget *m_pages = nullptr;

    // ── Generator page ────────────────────────────────────────
    QLineEdit    *m_numberInput     = nullptr;
    ImagePreview *m_barcodePreview  = nullptr;
    QPushButton  *m_saveButton      = nullptr;
    QPushButton  *m_clearGenBtn     = nullptr;   // ✕ on barcode preview

    // ── Reader page ───────────────────────────────────────────
    ImagePreview *m_uploadedPreview    = nullptr;
    CameraWidget *m_cameraWidget      = nullptr;
    QPushButton  *m_clearUploadBtn     = nullptr;  // ✕ on uploaded image
    QLabel       *m_bigNumberLabel     = nullptr;  // big prominent decoded number

    // ── POS / Order page (page 2) ────────────────────────────
    OrderPage          *m_orderPage      = nullptr;
    ProductRepository  *m_productRepo    = nullptr;  // owned, deleted in destructor

    // ── Shared ────────────────────────────────────────────────
    QLabel      *m_statusLabel = nullptr;
    QPushButton *m_themeButton = nullptr;

    QImage  m_generatedImage;
    QString m_generatedNumber;   // the number inside m_generatedImage

    ThemeManager::Mode       m_mode       = ThemeManager::Mode::Light;
    ThemeManager::StatusKind m_statusKind = ThemeManager::StatusKind::Info;

    int m_currentPage = 0;

    // Data directory (where Product.txt, Order.txt etc. live)
    QString m_dataDir;
};

#endif // MAINWINDOW_H
