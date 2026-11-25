// ============================================================
// OrderPage.h
// POS order-recording widget (multi-step workflow).
//
// Responsibilities (SRP):
//   • Provide an intuitive multi-step cashier workflow:
//       1. Product Scanning (Camera + Manual)
//       2. Product Description (Specification inspector)
//       3. Cart Management (Quantities, line totals, discounts)
//       4. Customer Details (Name, contact)
//       5. Payment Processing (Cash/Card/Wallet, merchants, change, order status)
//       6. Bill Review (on-screen bill; "Complete Order" saves Order.txt,
//          OrderDetail.txt, Bill.txt and then reduces the stock in Product.txt)
//   • Validate quantity against available stock in Product.txt
//   • Enforce all Increment 2 constraints on Orders and Bills
//   • Decrement inventory upon order completion and persist changes
//
// Signals produced for the parent window:
//   statusMessage(text, isSuccess) – forwarded to the main status bar
// ============================================================

#ifndef ORDERPAGE_H
#define ORDERPAGE_H

#include "Bill.h"
#include "Order.h"
#include "Product.h"
#include "ProductRepository.h"

#include <QList>
#include <QString>
#include <QWidget>

class CameraWidget;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QTextBrowser;

// A lightweight cart row: product + requested quantity
struct CartItem
{
    Product product;
    int     quantity = 0;
};

class OrderPage : public QWidget
{
    Q_OBJECT

public:
    /**
     * @param productRepo  Shared product catalogue (pre-loaded).
     * @param dataDir      Directory that holds Order.txt, OrderDetail.txt, Bill.txt.
     * @param parent       Parent widget.
     */
    explicit OrderPage(ProductRepository *productRepo,
                       const QString     &dataDir,
                       QWidget           *parent = nullptr);

    /** Called by MainWindow to inject the current stylesheet before show. */
    void setAppStyleSheet(const QString &css);

    /** Called when navigating away from the POS tab so camera resources are released. */
    void stopCamera();

signals:
    void statusMessage(const QString &text, bool success);

public slots:
    /** Called when the camera on this page detects a barcode. */
    void onBarcodeScanned(const QString &barcode);

    /** Navigates directly to a specific step in the cashier workflow. */
    void goToStep(int index);

private slots:
    void addItemToCart();
    void increaseSelectedItemQty();
    void decreaseSelectedItemQty();
    void clearCart();
    void generateBill();
    void completeAndSaveOrder();
    void resetNewOrder();
    void showDescriptionForSelected();
    void onProductSelectedInInspector(int comboIndex);
    void onPaymentModeChanged(int modeIndex);
    void onAmountTenderedChanged(const QString &text);
    void removeLastScannedItem();

private:
    void buildUi();
    QWidget *buildScanStep();
    QWidget *buildDescriptionStep();
    QWidget *buildCartStep();
    QWidget *buildCustomerStep();
    QWidget *buildPaymentStep();
    QWidget *buildBillStep();

    void refreshCartTable();
    void refreshTotals();
    void refreshBillPreview();
    void updateStepIndicator();
    void addProductToCart(const Product &product, int qty);
    void validateAndAddByBarcode(const QString &barcode);
    void displayProductInInspector(const Product &product);
    void updateLastScannedCard(const Product &product, int qty);
    void clearScannedProductCard();

    /** True when the customer name holds letters and spaces only. Shows a
     *  message otherwise (and jumps to the customer step if asked to). */
    bool validateCustomerName(bool goToCustomerStep = false);
    bool validateCashPayment(bool showMessage = true);

    Bill buildBill() const;
    Order buildOrder() const;
    QList<OrderDetail> buildOrderDetails() const;

    bool saveCurrentOrderAndBill(bool showPrompt = true);
    void ensureOrderAndBillIds();

    // Repositories
    ProductRepository *m_productRepo = nullptr;
    QString            m_dataDir;

    // Current cart state
    QList<CartItem> m_cart;
    QString         m_currentOrderId;
    QString         m_currentBillId;
    bool            m_orderAlreadySaved = false;

    // Navigation & Stack
    QStackedWidget       *m_stack = nullptr;
    QList<QPushButton*>  m_stepButtons;
    int                  m_currentStep = 0;

    // ── Step 1: Scanning Controls ─────────────────────────
    CameraWidget *m_cameraWidget       = nullptr;
    QLineEdit    *m_barcodeEdit        = nullptr;
    QLineEdit    *m_qtyEdit            = nullptr;
    QPushButton  *m_addItemBtn         = nullptr;
    QWidget      *m_lastScannedCard    = nullptr;
    QLabel       *m_scannedNameLbl     = nullptr;
    QLabel       *m_scannedIdLbl       = nullptr;
    QLabel       *m_scannedBarcodeLbl  = nullptr;
    QLabel       *m_scannedAcronymLbl  = nullptr;
    QLabel       *m_scannedPriceLbl    = nullptr;
    QLabel       *m_scannedTaxLbl      = nullptr;
    QLabel       *m_scannedDiscountLbl = nullptr;
    QLabel       *m_scannedUnitLbl     = nullptr;
    QLabel       *m_scannedStockLbl    = nullptr;
    QLabel       *m_scannedPathLbl     = nullptr;
    QPushButton  *m_inspectFromScanBtn = nullptr;  // "Inspect Full Specification" button
    Product       m_lastScannedProduct;            // track the last scanned product
    bool          m_hasScannedProduct  = false;    // whether a product has been scanned

    // ── Step 2: Description Controls ──────────────────────
    QComboBox    *m_descProductCombo  = nullptr;
    QLineEdit    *m_descBarcodeSearch = nullptr;
    QTableWidget *m_descSpecsTable    = nullptr;
    QLabel       *m_descNameHeader    = nullptr;

    // ── Step 3: Cart Management Controls ──────────────────
    QTableWidget *m_cartTable         = nullptr;
    QLabel       *m_cartItemsCountLbl = nullptr;
    QLabel       *m_cartSubtotalLbl   = nullptr;
    QLabel       *m_cartDiscountLbl   = nullptr;
    QLabel       *m_cartTaxLbl        = nullptr;
    QLabel       *m_cartTotalPayableLbl = nullptr;
    QPushButton  *m_increaseQtyBtn    = nullptr;
    QPushButton  *m_decreaseQtyBtn    = nullptr;
    QPushButton  *m_clearBtn          = nullptr;
    QPushButton  *m_cartInspectBtn    = nullptr;

    // ── Step 4: Customer Info Controls ────────────────────
    QLineEdit    *m_customerNameEdit    = nullptr;
    QLineEdit    *m_customerContactEdit = nullptr;
    QComboBox    *m_orderStatusCombo    = nullptr;
    QLabel       *m_previewOrderIdLbl   = nullptr;
    QLabel       *m_previewOrderDateLbl  = nullptr;

    // ── Step 5: Payment Processing Controls ───────────────
    QLabel       *m_payAmountDueLbl   = nullptr;
    QComboBox    *m_paymentModeCombo  = nullptr;
    QComboBox    *m_merchantCombo     = nullptr;
    QLineEdit    *m_customMerchantEdit= nullptr;
    QLineEdit    *m_amountTenderedEdit= nullptr;
    QLabel       *m_changeReturnLbl   = nullptr;

    // ── Step 6: Bill Preview & Generation Controls ────────
    QTextBrowser *m_billReceiptBrowser = nullptr;
    QPushButton  *m_completeOrderBtn   = nullptr;
    QPushButton  *m_newOrderBtn        = nullptr;
    QLabel       *m_billStatusBadge    = nullptr;

    // Stylesheet cache (passed from MainWindow)
    QString m_styleSheet;
};

#endif // ORDERPAGE_H
