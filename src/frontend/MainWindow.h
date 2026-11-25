#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "Product.h"
#include "ThemeManager.h"
#include "UserRole.h"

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
class CategoryRepository;
class CategoryManager;
class InventoryManager;
class SeasonRepository;
class SeasonManager;
class BillRepository;
class BillDetailRepository;
class OrderRepository;
class OrderEditor;
class ReportRepository;
class ManagerDashboard;
class CashierDashboard;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void promptRoleSelection();
    void onEditOrderRequested(const QString &orderId);

private:
    void ensureInitialDataFiles();
    void buildInterface();
    void applyTheme();
    void toggleTheme();
    void generateBarcode();
    void uploadBarcodeImage();
    void saveBarcodeImage();
    void showDecodedNumber(const QString &number);
    void showStatus(const QString &message, bool success);
    void switchPage(int index);
    void updateRoleUi();

    // Clear helpers
    void clearGeneratedBarcode();
    void clearUploadedImage();

    // Sidebar navigation buttons
    QPushButton *m_navGenerateBtn = nullptr;
    QPushButton *m_navReadBtn     = nullptr;
    QPushButton *m_navPosBtn      = nullptr; // POS page (Cashier)
    QPushButton *m_navManagerBtn  = nullptr; // Manager Dashboard (Manager)
    QPushButton *m_navRoleBtn     = nullptr; // Role Switcher

    // Stacked pages
    QStackedWidget *m_pages = nullptr;

    // ── Generator page (index 0) ──────────────────────────────
    QLineEdit    *m_numberInput     = nullptr;
    ImagePreview *m_barcodePreview  = nullptr;
    QPushButton  *m_saveButton      = nullptr;
    QPushButton  *m_clearGenBtn     = nullptr; // ✕ on barcode preview

    // ── Reader page (index 1) ─────────────────────────────────
    ImagePreview *m_uploadedPreview    = nullptr;
    CameraWidget *m_cameraWidget      = nullptr;
    QPushButton  *m_clearUploadBtn     = nullptr; // ✕ on uploaded image
    QLabel       *m_bigNumberLabel     = nullptr; // big prominent decoded number

    // ── POS / Cashier Terminal (index 2) ─────────────────────
    OrderPage        *m_orderPage        = nullptr;
    CashierDashboard *m_cashierDashboard = nullptr;

    // ── Manager Dashboard (index 3) ──────────────────────────
    ManagerDashboard *m_managerDashboard = nullptr;

    // ── Repositories & Managers (owned by MainWindow) ────────
    ProductRepository    *m_productRepo    = nullptr;
    CategoryRepository   *m_catRepo        = nullptr;
    CategoryManager      *m_catMgr         = nullptr;
    InventoryManager     *m_invMgr         = nullptr;
    SeasonRepository     *m_seasonRepo     = nullptr;
    SeasonManager        *m_seasonMgr      = nullptr;
    BillRepository       *m_billRepo       = nullptr;
    BillDetailRepository *m_billDetailRepo = nullptr;
    OrderRepository      *m_orderRepo      = nullptr;
    OrderEditor          *m_orderEditor    = nullptr;
    ReportRepository     *m_reportRepo     = nullptr;

    // ── Shared ────────────────────────────────────────────────
    QLabel      *m_statusLabel = nullptr;
    QLabel      *m_roleBadge   = nullptr;
    QPushButton *m_themeButton = nullptr;

    QImage  m_generatedImage;
    QString m_generatedNumber;

    ThemeManager::Mode       m_mode       = ThemeManager::Mode::Light;
    ThemeManager::StatusKind m_statusKind = ThemeManager::StatusKind::Info;

    int m_currentPage = 0;
    QString m_dataDir;
};

#endif // MAINWINDOW_H
