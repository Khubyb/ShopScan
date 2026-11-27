// ============================================================
// OrderPage.h
// POS order-recording widget with fast cashier workflow (Increment 3)
// ============================================================

#ifndef ORDERPAGE_H
#define ORDERPAGE_H

#include "Bill.h"
#include "Order.h"
#include "Product.h"
#include "ProductRepository.h"
#include "SeasonManager.h"
#include "OrderEditor.h"
#include "BillDetailRepository.h"

#include <QList>
#include <QString>
#include <QWidget>

class CameraWidget;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QTextBrowser;

struct CartItem
{
    Product product;
    int     quantity = 0;
};

class OrderPage : public QWidget
{
    Q_OBJECT

public:
    explicit OrderPage(ProductRepository    *productRepo,
                       const QString        &dataDir,
                       SeasonManager        *seasonMgr      = nullptr,
                       OrderEditor          *orderEditor    = nullptr,
                       BillDetailRepository *billDetailRepo = nullptr,
                       QWidget              *parent         = nullptr);

    void setAppStyleSheet(const QString &css);
    void stopCamera();

    // Fast Cashier Workflow Actions (Requirement 10)
    void holdCurrentOrder();
    void resumeHeldOrder();
    void openProductLookup();
    void quickCheckout();
    void loadOrderForEditing(const QString &orderId);

signals:
    void statusMessage(const QString &text, bool success);

public slots:
    void onBarcodeScanned(const QString &barcode);
    void goToStep(int index);

private slots:
    void increaseSelectedItemQty();
    void decreaseSelectedItemQty();
    void clearCart();
    void generateBill();
    void printPdfBill();
    void completeAndSaveOrder();
    void resetNewOrder();
    void showDescriptionForSelected();
    void onProductSelectedInInspector(int comboIndex);
    void onPaymentModeChanged(int modeIndex);
    void onSpecialDiscountChanged(double value);
    void onAmountTenderedChanged(const QString &text);
    void removeLastScannedItem();
    void removeSelectedFromCart();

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
    void submitFastBarcodeIfPresent();
    void validateAndAddByBarcode(const QString &barcode);
    void displayProductInInspector(const Product &product);
    void updateLastScannedCard(const Product &product, int qty);
    void clearScannedProductCard();
    void showProductUnavailable(const QString &barcode, const QString &message);

    bool validateCustomerName(bool goToCustomerStep = false);
    bool validateCashPayment(bool showMessage = true);

    Bill buildBill() const;
    Order buildOrder() const;
    QList<OrderDetail> buildOrderDetails() const;

    bool saveCurrentOrderAndBill(bool showPrompt = true);
    void ensureOrderAndBillIds();

    // Repositories & Managers
    ProductRepository    *m_productRepo    = nullptr;
    QString               m_dataDir;
    SeasonManager        *m_seasonMgr      = nullptr;
    OrderEditor          *m_orderEditor    = nullptr;
    BillDetailRepository *m_billDetailRepo = nullptr;

    // Cart and Order state
    QList<CartItem> m_cart;
    QString         m_currentOrderId;
    QString         m_currentBillId;
    bool            m_orderAlreadySaved = false;

    // Order editing state
    bool            m_isEditingExistingOrder = false;
    QString         m_editingOriginalOrderId;

    // Navigation & Stack
    QStackedWidget      *m_stack = nullptr;
    QList<QPushButton*>  m_stepButtons;
    int                  m_currentStep = 0;

    // Fast POS Top Shortcut Bar
    QFrame      *m_fastBarFrame     = nullptr;
    QLineEdit   *m_fastBarcodeInput = nullptr;
    QPushButton *m_fastBarcodeOkBtn = nullptr;

    // Step 0: Scanning Controls
    CameraWidget *m_cameraWidget           = nullptr;
    QWidget      *m_emptyPlaceholderCard   = nullptr;
    QWidget      *m_lastScannedCard        = nullptr;
    QLabel       *m_productLookupStatusLbl = nullptr;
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
    QLabel       *m_scannedAddedQtyLbl = nullptr;
    Product       m_lastScannedProduct;
    bool          m_hasScannedProduct  = false;

    // Step 1: Description Controls
    QComboBox    *m_descProductCombo  = nullptr;
    QLineEdit    *m_descBarcodeSearch = nullptr;
    QTableWidget *m_descSpecsTable    = nullptr;
    QLabel       *m_descNameHeader    = nullptr;

    // Step 2: Cart Management Controls
    QTableWidget *m_cartTable           = nullptr;
    QLabel       *m_cartItemsCountLbl   = nullptr;
    QLabel       *m_cartSubtotalLbl     = nullptr;
    QLabel       *m_cartDiscountLbl     = nullptr;
    QLabel       *m_cartSeasonalDiscLbl = nullptr;
    QLabel       *m_cartSpecialDiscLbl  = nullptr;
    QLabel       *m_cartTaxLbl          = nullptr;
    QLabel       *m_cartTotalPayableLbl = nullptr;
    QPushButton  *m_increaseQtyBtn      = nullptr;
    QPushButton  *m_decreaseQtyBtn      = nullptr;
    QPushButton  *m_clearBtn            = nullptr;
    QPushButton  *m_cartInspectBtn      = nullptr;

    // Step 3: Customer Info Controls
    QLineEdit    *m_customerNameEdit    = nullptr;
    QLineEdit    *m_customerContactEdit = nullptr;
    QComboBox    *m_orderStatusCombo    = nullptr;
    QLabel       *m_previewOrderIdLbl   = nullptr;
    QLabel       *m_previewOrderDateLbl = nullptr;

    // Step 4: Payment Processing Controls
    QLabel          *m_payAmountDueLbl     = nullptr;
    QDoubleSpinBox  *m_specialDiscountSpin = nullptr;
    QComboBox       *m_paymentModeCombo    = nullptr;
    QComboBox    *m_merchantCombo      = nullptr;
    QLineEdit    *m_customMerchantEdit = nullptr;
    QLineEdit    *m_amountTenderedEdit = nullptr;
    QLabel       *m_changeReturnLbl    = nullptr;

    // Step 5: Bill Preview & Generation Controls
    QTextBrowser *m_billReceiptBrowser = nullptr;
    QPushButton  *m_completeOrderBtn   = nullptr;
    QPushButton  *m_newOrderBtn        = nullptr;
    QPushButton  *m_printPdfBtn        = nullptr;
    QLabel       *m_billStatusBadge    = nullptr;

    QString m_styleSheet;
};

#endif // ORDERPAGE_H
