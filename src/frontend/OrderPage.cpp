// ============================================================
// OrderPage.cpp
// POS order-recording widget with fast cashier workflow (Increment 3)
// ============================================================

#include "OrderPage.h"

#include "BillDialog.h"
#include "BillPrintDialog.h"
#include "BillRepository.h"
#include "CameraWidget.h"
#include "OrderRepository.h"
#include "ProductDescriptionDialog.h"
#include "ProductLookupDialog.h"
#include "HeldOrdersDialog.h"
#include "BillCalculator.h"
#include "PDFGenerator.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextBrowser>
#include <QVBoxLayout>

// ─────────────────────────────────────────────────────────────
OrderPage::OrderPage(ProductRepository    *productRepo,
                     const QString        &dataDir,
                     SeasonManager        *seasonMgr,
                     OrderEditor          *orderEditor,
                     BillDetailRepository *billDetailRepo,
                     QWidget              *parent)
    : QWidget(parent)
    , m_productRepo(productRepo)
    , m_dataDir(dataDir)
    , m_seasonMgr(seasonMgr)
    , m_orderEditor(orderEditor)
    , m_billDetailRepo(billDetailRepo)
{
    buildUi();
}

void OrderPage::setAppStyleSheet(const QString &css)
{
    m_styleSheet = css;
}

void OrderPage::stopCamera()
{
    if (m_cameraWidget)
        m_cameraWidget->stopCamera();
}

void OrderPage::openProductLookup()
{
    ProductLookupDialog dlg(m_productRepo, this);
    if (dlg.exec() == QDialog::Accepted) {
        auto optP = dlg.getSelectedProduct();
        if (optP.has_value()) {
            const int qty = dlg.getSelectedQuantity();
            addProductToCart(optP.value(), qty);
            updateLastScannedCard(optP.value(), qty);
            goToStep(0); // Show product information in left window
        }
    }
}

void OrderPage::holdCurrentOrder()
{
    if (m_cart.isEmpty()) {
        emit statusMessage("Cart is empty — nothing to hold.", false);
        return;
    }

    ensureOrderAndBillIds();

    Order order = buildOrder();
    order.status = "on-hold";
    QList<OrderDetail> details = buildOrderDetails();
    QString orderPath  = m_dataDir + "/Order.txt";
    QString detailPath = m_dataDir + "/OrderDetail.txt";
    OrderRepository repo(orderPath, detailPath);
    const bool replacingDetails = !repo.loadDetailsForOrder(order.orderId).isEmpty();

    if (repo.saveOrder(order) && (replacingDetails
                                      ? repo.updateDetailsForOrder(order.orderId, details)
                                      : repo.saveDetails(details))) {
        emit statusMessage(QString("Order #%1 held.").arg(order.orderId), true);
        resetNewOrder();
    } else {
        emit statusMessage("Could not hold order — disk error.", false);
    }
}

void OrderPage::resumeHeldOrder()
{
    QString orderPath  = m_dataDir + "/Order.txt";
    QString detailPath = m_dataDir + "/OrderDetail.txt";
    OrderRepository repo(orderPath, detailPath);

    HeldOrdersDialog dlg(&repo, this);
    if (dlg.exec() == QDialog::Accepted) {
        const QString oid = dlg.selectedOrderId();
        if (oid.isEmpty()) return;

        auto optOrder = repo.findOrderById(oid);
        if (!optOrder.has_value()) return;

        // Clear current cart and load the held order
        m_cart.clear();
        m_currentOrderId = oid;
        m_currentBillId = Bill::generateId();

        m_customerNameEdit->setText(optOrder->customerName);
        m_customerContactEdit->setText(optOrder->customerContact == "-" ? "" : optOrder->customerContact);

        for (const OrderDetail &od : repo.loadDetailsForOrder(oid)) {
            auto optP = m_productRepo->findById(od.productId);
            if (optP.has_value()) {
                CartItem ci;
                ci.product  = optP.value();
                ci.quantity = od.quantity;
                m_cart.append(ci);
            }
        }

        // Update the order status from 'on-hold' to 'in-progress' in Order.txt
        Order updatedO = optOrder.value();
        updatedO.status = "in-progress";
        repo.updateOrder(updatedO);

        refreshCartTable();
        goToStep(2); // Jump to cart review
        emit statusMessage(QString("Resumed on-hold order #%1.").arg(oid), true);
    }
}

void OrderPage::quickCheckout()
{
    if (m_cart.isEmpty()) {
        emit statusMessage("Cart is empty.", false);
        return;
    }
    goToStep(4); // Payment step
}

void OrderPage::loadOrderForEditing(const QString &orderId)
{
    QString orderPath  = m_dataDir + "/Order.txt";
    QString detailPath = m_dataDir + "/OrderDetail.txt";
    OrderRepository repo(orderPath, detailPath);

    auto optOrder = repo.findOrderById(orderId);
    if (!optOrder.has_value()) {
        QMessageBox::warning(this, "Order Not Found", QString("Order #%1 could not be found.").arg(orderId));
        return;
    }

    const Order o = optOrder.value();
    m_cart.clear();
    m_isEditingExistingOrder = true;
    m_editingOriginalOrderId = orderId;
    m_currentOrderId = orderId;

    // Check existing bill
    QString billPath = m_dataDir + "/Bill.txt";
    BillRepository bRepo(billPath);
    auto optB = bRepo.findByOrderId(orderId);
    if (optB.has_value()) {
        m_currentBillId = optB->billId;
    } else {
        m_currentBillId = Bill::generateId();
    }

    m_customerNameEdit->setText(o.customerName);
    m_customerContactEdit->setText(o.customerContact == "-" ? "" : o.customerContact);
    if (m_orderStatusCombo) {
        const int statusIndex = m_orderStatusCombo->findText(o.status, Qt::MatchFixedString);
        if (statusIndex >= 0) m_orderStatusCombo->setCurrentIndex(statusIndex);
    }

    // Populate payment mode
    for (int i = 0; i < m_paymentModeCombo->count(); ++i) {
        if (m_paymentModeCombo->itemText(i).toLower() == o.paymentMode.toLower()) {
            m_paymentModeCombo->setCurrentIndex(i);
            break;
        }
    }
    if (m_merchantCombo) {
        const int merchantIndex = m_merchantCombo->findText(o.paymentMerchant, Qt::MatchFixedString);
        if (merchantIndex >= 0) m_merchantCombo->setCurrentIndex(merchantIndex);
        else if (m_customMerchantEdit) m_customMerchantEdit->setText(o.paymentMerchant);
    }
    if (m_amountTenderedEdit) {
        const double amountAlreadyReceived = optB.has_value() ? optB->amountReceived : o.paymentAmount;
        m_amountTenderedEdit->setText(QString::number(amountAlreadyReceived, 'f', 2));
    }
    if (m_specialDiscountSpin) {
        if (optB.has_value() && optB->specialDiscount > 0.0) {
            const double base = optB->totalWithoutTax - optB->totalDiscount;
            if (base > 0.0) {
                const double pct = (optB->specialDiscount / base) * 100.0;
                m_specialDiscountSpin->setValue(std::clamp(pct, 0.0, 8.0));
            } else {
                m_specialDiscountSpin->setValue(0.0);
            }
        } else {
            m_specialDiscountSpin->setValue(0.0);
        }
    }

    // Load items
    for (const OrderDetail &od : repo.loadDetailsForOrder(orderId)) {
        auto optP = m_productRepo->findById(od.productId);
        if (optP.has_value()) {
            CartItem ci;
            ci.product  = optP.value();
            ci.quantity = od.quantity;
            m_cart.append(ci);
        }
    }

    refreshCartTable();
    goToStep(2); // Cart step
    emit statusMessage(QString("Editing Order #%1 (Status: %2). Make edits and confirm.").arg(orderId).arg(o.status.toUpper()), true);
}

// ─────────────────────────────────────────────────────────────
//  UI Construction
// ─────────────────────────────────────────────────────────────
void OrderPage::buildUi()
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(10);

    // ── Cashier barcode entry and product lookup ──────────────
    QFrame *fastBar = new QFrame(this);
    m_fastBarFrame = fastBar;
    fastBar->setStyleSheet("background-color: #0f172a; border: 1px solid #1e293b; border-radius: 8px; padding: 6px;");
    QHBoxLayout *fastLay = new QHBoxLayout(fastBar);
    fastLay->setContentsMargins(8, 4, 8, 4);
    fastLay->setSpacing(10);

    QLabel *fastIcon = new QLabel("BARCODE");
    fastIcon->setStyleSheet("color: #38bdf8; font-weight: bold; font-size: 12px;");
    fastLay->addWidget(fastIcon);

    // Unified bar container where OK button is placed at the left corner inside the bar
    QFrame *barcodeBarFrame = new QFrame;
    barcodeBarFrame->setStyleSheet(
        "QFrame { background-color: #1e293b; border: 1px solid #334155; border-radius: 6px; } "
        "QFrame:focus-within { border: 1px solid #38bdf8; }");
    QHBoxLayout *barInnerLay = new QHBoxLayout(barcodeBarFrame);
    barInnerLay->setContentsMargins(0, 0, 0, 0);
    barInnerLay->setSpacing(0);

    // OK button placed inside the bar at the left side corner
    m_fastBarcodeOkBtn = new QPushButton("OK");
    m_fastBarcodeOkBtn->setObjectName("primaryButton");
    m_fastBarcodeOkBtn->setMinimumHeight(34);
    m_fastBarcodeOkBtn->setMinimumWidth(58);
    m_fastBarcodeOkBtn->setCursor(Qt::PointingHandCursor);
    m_fastBarcodeOkBtn->setStyleSheet(
        "QPushButton { background-color: #0284c7; color: #ffffff; font-weight: bold; font-size: 12px; "
        "border: none; border-top-left-radius: 5px; border-bottom-left-radius: 5px; "
        "border-top-right-radius: 0px; border-bottom-right-radius: 0px; padding: 0 16px; } "
        "QPushButton:hover { background-color: #0369a1; } QPushButton:pressed { background-color: #075985; }");
    connect(m_fastBarcodeOkBtn, &QPushButton::clicked, this, [this] {
        if (m_currentStep != 0) goToStep(0);
        submitFastBarcodeIfPresent();
    });
    barInnerLay->addWidget(m_fastBarcodeOkBtn);

    m_fastBarcodeInput = new QLineEdit;
    m_fastBarcodeInput->setPlaceholderText("Type a barcode...");
    m_fastBarcodeInput->setMaxLength(6);
    m_fastBarcodeInput->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,6}"), m_fastBarcodeInput));
    m_fastBarcodeInput->setMinimumHeight(34);
    m_fastBarcodeInput->setStyleSheet(
        "QLineEdit { background: transparent; color: #f8fafc; font-weight: 500; font-size: 13px; "
        "border: none; padding: 0 12px; }");
    connect(m_fastBarcodeInput, &QLineEdit::returnPressed, this, [this] {
        if (m_currentStep != 0) goToStep(0);
        submitFastBarcodeIfPresent();
    });
    barInnerLay->addWidget(m_fastBarcodeInput, 1);

    fastLay->addWidget(barcodeBarFrame, 1);

    QPushButton *lookupBtn = new QPushButton("Product Lookup");
    lookupBtn->setObjectName("primaryButton");
    lookupBtn->setMinimumHeight(36);
    lookupBtn->setCursor(Qt::PointingHandCursor);
    lookupBtn->setStyleSheet(
        "QPushButton { background-color: #10b981; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #34d399; } "
        "QPushButton:hover { background-color: #059669; } QPushButton:pressed { background-color: #047857; }");
    connect(lookupBtn, &QPushButton::clicked, this, &OrderPage::openProductLookup);
    fastLay->addWidget(lookupBtn);

    root->addWidget(fastBar);

    // ── Stepper Navigation Bar ────────────────────────────
    QFrame *stepperFrame = new QFrame(this);
    stepperFrame->setObjectName("panel");
    stepperFrame->setStyleSheet(
        "QFrame#panel { background-color: #172133; border: 1px solid #26344d; border-radius: 10px; padding: 4px; }");
    QHBoxLayout *stepLay = new QHBoxLayout(stepperFrame);
    stepLay->setContentsMargins(6, 6, 6, 6);
    stepLay->setSpacing(6);

    const QStringList stepNames = {"Scan", "Specification", "Cart", "Customer", "Payment", "Receipt"};

    for (int i = 0; i < stepNames.size(); ++i) {
        QPushButton *btn = new QPushButton(stepNames[i], stepperFrame);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setMinimumHeight(34);
        btn->setStyleSheet(
            "QPushButton { font-weight: 600; font-size: 11px; border-radius: 6px; padding: 0px 7px; }");
        connect(btn, &QPushButton::clicked, this, [this, i] { goToStep(i); });
        m_stepButtons.append(btn);
        stepLay->addWidget(btn, 1);
    }
    root->addWidget(stepperFrame);

    // ── Stacked Widget for Step Content ───────────────────────
    m_stack = new QStackedWidget(this);
    m_stack->addWidget(buildScanStep());        // Step 0
    m_stack->addWidget(buildDescriptionStep()); // Step 1
    m_stack->addWidget(buildCartStep());       // Step 2
    m_stack->addWidget(buildCustomerStep());   // Step 3
    m_stack->addWidget(buildPaymentStep());    // Step 4
    m_stack->addWidget(buildBillStep());       // Step 5

    root->addWidget(m_stack, 1);

    refreshCartTable();
    goToStep(0);
}

// ─────────────────────────────────────────────────────────────
//  STEP 0 : PRODUCT SCANNING
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildScanStep()
{
    QWidget *page = new QWidget;
    QHBoxLayout *mainRow = new QHBoxLayout(page);
    mainRow->setContentsMargins(0, 0, 0, 0);
    mainRow->setSpacing(16);

    QWidget *leftCol = new QWidget;
    QVBoxLayout *leftLay = new QVBoxLayout(leftCol);
    leftLay->setContentsMargins(0, 0, 0, 0);
    leftLay->setSpacing(12);

    // 1) Empty state placeholder card shown when nothing has been added or scanned yet
    m_emptyPlaceholderCard = new QFrame;
    m_emptyPlaceholderCard->setObjectName("panel");
    m_emptyPlaceholderCard->setStyleSheet(
        "QFrame#panel { background-color: #0f172a; border: 2px dashed #1e293b; border-radius: 12px; }");
    QVBoxLayout *emptyLay = new QVBoxLayout(m_emptyPlaceholderCard);
    emptyLay->setContentsMargins(20, 36, 20, 36);
    emptyLay->setSpacing(12);
    emptyLay->setAlignment(Qt::AlignCenter);

    QLabel *emptyIcon = new QLabel(QString::fromUtf8("\U0001F6D2")); // Cart icon
    emptyIcon->setAlignment(Qt::AlignCenter);
    emptyIcon->setStyleSheet("font-size: 40px; background: transparent; color: #38bdf8;");
    emptyLay->addWidget(emptyIcon);

    QLabel *emptyTitle = new QLabel("No Product Scanned Yet");
    emptyTitle->setAlignment(Qt::AlignCenter);
    emptyTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #38bdf8; background: transparent;");
    emptyLay->addWidget(emptyTitle);

    QLabel *emptySub = new QLabel(
        "Scan a barcode with the camera, type a barcode above and click OK, or use Product Lookup to view item attributes here.");
    emptySub->setAlignment(Qt::AlignCenter);
    emptySub->setWordWrap(true);
    emptySub->setStyleSheet("font-size: 13px; color: #94a3b8; background: transparent;");
    emptyLay->addWidget(emptySub);

    QPushButton *emptyCartBtn = new QPushButton("View Cart \u2192");
    emptyCartBtn->setObjectName("secondaryButton");
    emptyCartBtn->setStyleSheet("font-weight: bold; padding: 6px 16px; margin-top: 10px;");
    connect(emptyCartBtn, &QPushButton::clicked, this, [this] {
        if (m_cart.isEmpty()) {
            emit statusMessage("Cart is empty. Scan or enter a product first.", false);
            return;
        }
        goToStep(2);
    });
    emptyLay->addWidget(emptyCartBtn, 0, Qt::AlignCenter);

    leftLay->addWidget(m_emptyPlaceholderCard);

    // 2) Product information card shown after detection or barcode entry
    m_lastScannedCard = new QFrame;
    m_lastScannedCard->setObjectName("panel");
    m_lastScannedCard->setStyleSheet(
        "QFrame#panel { background-color: #0f172a; border: 1px solid #1e293b; border-radius: 12px; }");
    m_lastScannedCard->setVisible(false); // Initially empty / hidden!

    QVBoxLayout *cardLay = new QVBoxLayout(m_lastScannedCard);
    cardLay->setContentsMargins(16, 16, 16, 16);
    cardLay->setSpacing(10);

    QLabel *cardTitle = new QLabel("Product Information");
    cardTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #38bdf8;");
    cardLay->addWidget(cardTitle);

    m_productLookupStatusLbl = new QLabel("Scan or type a barcode to show product details here.");
    m_productLookupStatusLbl->setWordWrap(true);
    m_productLookupStatusLbl->setStyleSheet("font-size: 12px; color: #94a3b8; padding: 2px 0;");
    cardLay->addWidget(m_productLookupStatusLbl);

    QGridLayout *grid = new QGridLayout;
    grid->setSpacing(7);

    auto addRow = [&](int row, const QString &label, QLabel *&valLbl, const QString &valColor = "#f8fafc", bool bold = true) {
        QLabel *l = new QLabel(label);
        l->setStyleSheet("font-size: 13px; font-weight: 500; color: #94a3b8; background: transparent;");
        valLbl = new QLabel("—");
        valLbl->setStyleSheet(QString("font-weight: %1; font-size: 13px; color: %2; background: transparent;")
                                 .arg(bold ? "bold" : "600").arg(valColor));
        grid->addWidget(l, row, 0);
        grid->addWidget(valLbl, row, 1);
    };

    addRow(0, "Name:", m_scannedNameLbl, "#38bdf8", true);            // Cyan, bold
    addRow(1, "Product ID:", m_scannedIdLbl, "#f8fafc", true);        // Crisp white
    addRow(2, "Barcode:", m_scannedBarcodeLbl, "#38bdf8", true);      // Cyan, bold
    addRow(3, "Acronym:", m_scannedAcronymLbl, "#f8fafc", true);      // Crisp white
    addRow(4, "Unit Price:", m_scannedPriceLbl, "#10b981", true);     // Emerald green
    addRow(5, "Tax / Unit:", m_scannedTaxLbl, "#f8fafc", true);
    addRow(6, "Discount / Unit:", m_scannedDiscountLbl, "#f59e0b", true); // Amber
    addRow(7, "Unit Type:", m_scannedUnitLbl, "#f8fafc", true);
    addRow(8, "In Stock:", m_scannedStockLbl, "#f8fafc", true);
    addRow(9, "Barcode Path:", m_scannedPathLbl, "#94a3b8", false);
    addRow(10, "Added This Scan:", m_scannedAddedQtyLbl, "#38bdf8", true);

    cardLay->addLayout(grid);

    QHBoxLayout *cardBtnRow = new QHBoxLayout;
    QPushButton *removeBtn = new QPushButton("Remove Product");
    removeBtn->setStyleSheet("background-color: #ef4444; color: white; border-radius: 4px; padding: 6px 12px; font-weight: bold;");
    connect(removeBtn, &QPushButton::clicked, this, &OrderPage::removeLastScannedItem);
    cardBtnRow->addWidget(removeBtn);

    QPushButton *addMoreBtn = new QPushButton("+ Add More Items");
    addMoreBtn->setObjectName("secondaryButton");
    addMoreBtn->setStyleSheet("font-weight: bold; padding: 6px 12px;");
    connect(addMoreBtn, &QPushButton::clicked, this, [this] {
        if (m_fastBarcodeInput && !m_fastBarcodeInput->text().trimmed().isEmpty()) {
            submitFastBarcodeIfPresent();
        }
        if (m_cameraWidget) m_cameraWidget->restartCamera();
        m_productLookupStatusLbl->setText("Camera restarted. Aim viewfinder at next barcode...");
        m_productLookupStatusLbl->setStyleSheet("color: #38bdf8; font-size: 12px; font-weight: 600; padding: 2px 0;");
        if (m_fastBarcodeInput) {
            m_fastBarcodeInput->setFocus();
            m_fastBarcodeInput->selectAll();
        }
    });
    cardBtnRow->addWidget(addMoreBtn, 1);

    QPushButton *nextCartBtn = new QPushButton("Next: Cart Review \u2192");
    nextCartBtn->setObjectName("primaryButton");
    nextCartBtn->setStyleSheet("font-weight: bold; padding: 6px 12px;");
    connect(nextCartBtn, &QPushButton::clicked, this, [this] {
        if (m_fastBarcodeInput && !m_fastBarcodeInput->text().trimmed().isEmpty()) {
            submitFastBarcodeIfPresent();
        }
        if (m_cart.isEmpty()) {
            emit statusMessage("Scan or add a product before opening the cart.", false);
            QMessageBox::information(this, "Cart Empty", "Please scan or enter at least one product before proceeding to the cart.");
            return;
        }
        goToStep(2);
    });
    cardBtnRow->addWidget(nextCartBtn, 1);

    cardLay->addLayout(cardBtnRow);
    leftLay->addWidget(m_lastScannedCard);
    leftLay->addStretch();

    // Right Column: Camera Widget
    QWidget *rightCol = new QWidget;
    QVBoxLayout *rightLay = new QVBoxLayout(rightCol);
    rightLay->setContentsMargins(0, 0, 0, 0);
    rightLay->setSpacing(8);

    m_cameraWidget = new CameraWidget(this);
    connect(m_cameraWidget, &CameraWidget::barcodeDetected, this, &OrderPage::onBarcodeScanned);
    rightLay->addWidget(m_cameraWidget, 1);

    mainRow->addWidget(leftCol, 1);
    mainRow->addWidget(rightCol, 1);

    return page;
}

// ─────────────────────────────────────────────────────────────
//  STEP 1 : PRODUCT SPECIFICATIONS INSPECTOR
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildDescriptionStep()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setSpacing(12);

    QHBoxLayout *topLay = new QHBoxLayout;
    QLabel *title = new QLabel("Product Specification Inspector");
    title->setObjectName("pageTitle");
    topLay->addWidget(title);
    topLay->addStretch();
    lay->addLayout(topLay);

    QHBoxLayout *selLay = new QHBoxLayout;
    QLabel *selLbl = new QLabel("Select Product:");
    m_descProductCombo = new QComboBox;
    m_descProductCombo->setMinimumHeight(38);
    connect(m_descProductCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &OrderPage::onProductSelectedInInspector);
    selLay->addWidget(selLbl);
    selLay->addWidget(m_descProductCombo, 1);
    lay->addLayout(selLay);

    m_descSpecsTable = new QTableWidget(9, 2, this);
    m_descSpecsTable->setHorizontalHeaderLabels({"Attribute", "Value"});
    m_descSpecsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_descSpecsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_descSpecsTable, 1);

    QHBoxLayout *botLay = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("\u2190 Back to Scan");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setStyleSheet(
        "QPushButton { background-color: #2563eb; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 20px; border: 1px solid #60a5fa; } "
        "QPushButton:hover { background-color: #1d4ed8; } QPushButton:pressed { background-color: #1e40af; }");
    connect(backBtn, &QPushButton::clicked, this, [this]{ goToStep(0); });
    QPushButton *cartBtn = new QPushButton("View Cart \u2192");
    cartBtn->setObjectName("primaryButton");
    cartBtn->setMinimumHeight(44);
    connect(cartBtn, &QPushButton::clicked, this, [this]{ goToStep(2); });
    botLay->addWidget(backBtn);
    botLay->addStretch();
    botLay->addWidget(cartBtn);
    lay->addLayout(botLay);

    return page;
}

// ─────────────────────────────────────────────────────────────
//  STEP 2 : CART REVIEW & QUANTITIES
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildCartStep()
{
    // Outer page widget — this is what gets added to the stack
    QWidget *page = new QWidget;
    QVBoxLayout *outerLay = new QVBoxLayout(page);
    outerLay->setContentsMargins(0, 0, 0, 0);
    outerLay->setSpacing(0);

    // Scroll area wraps all cart content so many items don't overlap the buttons
    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    QWidget *inner = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(inner);
    lay->setSpacing(12);
    lay->setContentsMargins(4, 4, 4, 4);
    scroll->setWidget(inner);
    outerLay->addWidget(scroll, 1);

    QHBoxLayout *topLay = new QHBoxLayout;
    QLabel *title = new QLabel("Shopping Cart Review");
    title->setObjectName("pageTitle");
    topLay->addWidget(title);
    topLay->addStretch();

    m_cartItemsCountLbl = new QLabel("Total Items: 0");
    m_cartItemsCountLbl->setStyleSheet("font-weight: bold; color: #38bdf8; font-size: 13px;");
    topLay->addWidget(m_cartItemsCountLbl);
    lay->addLayout(topLay);

    m_cartTable = new QTableWidget(0, 8, this);
    m_cartTable->setHorizontalHeaderLabels({"#", "Barcode", "Acronym", "Product Name", "Unit Price", "Disc/u", "Qty", "Total (PKR)"});
    m_cartTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_cartTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_cartTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_cartTable->setAlternatingRowColors(true);
    m_cartTable->verticalHeader()->setVisible(false);
    m_cartTable->setShowGrid(false);
    m_cartTable->setStyleSheet(
        "QTableWidget { background: palette(base); color: palette(text); border: 1px solid palette(mid); "
        "alternate-background-color: palette(alternate-base); selection-background-color: #2563a6; selection-color: #ffffff; }"
        "QTableWidget::item { padding: 8px 6px; border-bottom: 1px solid palette(mid); }"
        "QHeaderView::section { background: palette(alternate-base); color: palette(text); "
        "padding: 10px 6px; border: 0; border-bottom: 2px solid palette(mid); font-weight: 700; }");
    m_cartTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_cartTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_cartTable->setMinimumHeight(230);
    lay->addWidget(m_cartTable, 1);

    // Quantity Adjustment & Action Row
    QHBoxLayout *btnRow = new QHBoxLayout;
    m_increaseQtyBtn = new QPushButton("+ Increase Qty");
    m_increaseQtyBtn->setMinimumHeight(38);
    m_increaseQtyBtn->setCursor(Qt::PointingHandCursor);
    m_increaseQtyBtn->setStyleSheet(
        "QPushButton { background-color: #10b981; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #34d399; } "
        "QPushButton:hover { background-color: #059669; } QPushButton:pressed { background-color: #047857; }");
    connect(m_increaseQtyBtn, &QPushButton::clicked, this, &OrderPage::increaseSelectedItemQty);

    m_decreaseQtyBtn = new QPushButton("- Decrease Qty");
    m_decreaseQtyBtn->setMinimumHeight(38);
    m_decreaseQtyBtn->setCursor(Qt::PointingHandCursor);
    m_decreaseQtyBtn->setStyleSheet(
        "QPushButton { background-color: #0284c7; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #38bdf8; } "
        "QPushButton:hover { background-color: #0369a1; } QPushButton:pressed { background-color: #075985; }");
    connect(m_decreaseQtyBtn, &QPushButton::clicked, this, &OrderPage::decreaseSelectedItemQty);

    QPushButton *removeCartItemBtn = new QPushButton("Remove Selected");
    removeCartItemBtn->setMinimumHeight(38);
    removeCartItemBtn->setCursor(Qt::PointingHandCursor);
    removeCartItemBtn->setStyleSheet(
        "QPushButton { background-color: #ef4444; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #fca5a5; } "
        "QPushButton:hover { background-color: #dc2626; } QPushButton:pressed { background-color: #b91c1c; }");
    connect(removeCartItemBtn, &QPushButton::clicked, this, &OrderPage::removeSelectedFromCart);

    m_clearBtn = new QPushButton("Clear Entire Order");
    m_clearBtn->setMinimumHeight(38);
    m_clearBtn->setCursor(Qt::PointingHandCursor);
    m_clearBtn->setStyleSheet(
        "QPushButton { background-color: #ef4444; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #fca5a5; } "
        "QPushButton:hover { background-color: #dc2626; } QPushButton:pressed { background-color: #b91c1c; }");
    connect(m_clearBtn, &QPushButton::clicked, this, &OrderPage::clearCart);

    btnRow->addWidget(m_increaseQtyBtn);
    btnRow->addWidget(m_decreaseQtyBtn);
    btnRow->addWidget(removeCartItemBtn);
    btnRow->addWidget(m_clearBtn);
    btnRow->addStretch();
    lay->addLayout(btnRow);

    // Financial Breakdown Summary Card
    QFrame *breakdown = new QFrame;
    breakdown->setObjectName("panel");
    QGridLayout *bGrid = new QGridLayout(breakdown);
    bGrid->setContentsMargins(18, 14, 18, 14);
    bGrid->setHorizontalSpacing(16);
    bGrid->setVerticalSpacing(10);

    auto makeLbl = [](const QString &txt, QLabel *&valLbl, const QString &col = "#f1f5f9", bool bold = false) {
        QLabel *l = new QLabel(txt);
        l->setStyleSheet("font-size: 13px; font-weight: 600;");
        l->setMinimumHeight(28);
        l->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
        valLbl = new QLabel("PKR 0.00");
        valLbl->setMinimumHeight(28);
        valLbl->setAlignment(Qt::AlignVCenter | Qt::AlignRight);
        valLbl->setStyleSheet(QString("font-size: %1; font-weight: %2;")
            .arg(bold ? "17px" : "13px").arg(bold ? "bold" : "600"));
        Q_UNUSED(col);
        return l;
    };

    bGrid->addWidget(makeLbl("Gross Subtotal:", m_cartSubtotalLbl), 0, 0);
    bGrid->addWidget(m_cartSubtotalLbl, 0, 1);

    bGrid->addWidget(makeLbl("Product Discounts:", m_cartDiscountLbl, "#d97706"), 0, 2);
    bGrid->addWidget(m_cartDiscountLbl, 0, 3);

    bGrid->addWidget(makeLbl("Seasonal Discount:", m_cartSeasonalDiscLbl, "#059669"), 1, 0);
    bGrid->addWidget(m_cartSeasonalDiscLbl, 1, 1);

    bGrid->addWidget(makeLbl("Special Discount:", m_cartSpecialDiscLbl, "#059669"), 1, 2);
    bGrid->addWidget(m_cartSpecialDiscLbl, 1, 3);

    bGrid->addWidget(makeLbl("Total Tax:", m_cartTaxLbl, "#6366f1"), 2, 0);
    bGrid->addWidget(m_cartTaxLbl, 2, 1);

    bGrid->addWidget(makeLbl("TOTAL PAYABLE:", m_cartTotalPayableLbl, "#38bdf8", true), 2, 2);
    bGrid->addWidget(m_cartTotalPayableLbl, 2, 3);

    lay->addWidget(breakdown);

    // Stepper Navigation
    QHBoxLayout *navRow = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("\u2190 Add More Items");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setStyleSheet(
        "QPushButton { background-color: #2563eb; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 20px; border: 1px solid #60a5fa; } "
        "QPushButton:hover { background-color: #1d4ed8; } QPushButton:pressed { background-color: #1e40af; }");
    connect(backBtn, &QPushButton::clicked, this, [this]{
        goToStep(0);
        if (m_cameraWidget) m_cameraWidget->restartCamera();
    });

    QPushButton *nextBtn = new QPushButton("Proceed to Customer Info \u2192");
    nextBtn->setObjectName("primaryButton");
    nextBtn->setMinimumHeight(44);
    connect(nextBtn, &QPushButton::clicked, this, [this]{ goToStep(3); });

    navRow->addWidget(backBtn);
    navRow->addStretch();
    navRow->addWidget(nextBtn);
    lay->addLayout(navRow);

    return page;
}

// ─────────────────────────────────────────────────────────────
//  STEP 3 : CUSTOMER DETAILS
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildCustomerStep()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setSpacing(16);

    QLabel *title = new QLabel("Customer Information & Order Metadata");
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QFormLayout *form = new QFormLayout;
    form->setSpacing(12);

    m_previewOrderIdLbl = new QLabel("—");
    m_previewOrderIdLbl->setStyleSheet("font-weight: bold; color: #38bdf8; font-size: 14px;");
    form->addRow("Order ID:", m_previewOrderIdLbl);

    m_previewOrderDateLbl = new QLabel("—");
    m_previewOrderDateLbl->setStyleSheet("color: #94a3b8; font-size: 13px;");
    form->addRow("Date & Time:", m_previewOrderDateLbl);

    m_customerNameEdit = new QLineEdit;
    m_customerNameEdit->setPlaceholderText("Customer Name (letters and spaces only, must start with a letter)");
    m_customerNameEdit->setMinimumHeight(38);
    // Allow only letters and spaces; first character must be a letter (enforced in validateCustomerName)
    m_customerNameEdit->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^[A-Za-z][A-Za-z ]*$"), m_customerNameEdit));
    form->addRow("Customer Name *:", m_customerNameEdit);

    m_customerContactEdit = new QLineEdit;
    m_customerContactEdit->setPlaceholderText("e.g. 03001234567 or +923001234567");
    m_customerContactEdit->setMinimumHeight(38);
    m_customerContactEdit->setValidator(
        new QRegularExpressionValidator(QRegularExpression("^[+]?[0-9]{0,15}$"), m_customerContactEdit));
    form->addRow("Customer Phone Number:", m_customerContactEdit);

    lay->addLayout(form);
    lay->addStretch();

    QHBoxLayout *navRow = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("\u2190 Back to Cart");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setStyleSheet(
        "QPushButton { background-color: #2563eb; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 20px; border: 1px solid #60a5fa; } "
        "QPushButton:hover { background-color: #1d4ed8; } QPushButton:pressed { background-color: #1e40af; }");
    connect(backBtn, &QPushButton::clicked, this, [this]{ goToStep(2); });

    QPushButton *nextBtn = new QPushButton("Proceed to Payment \u2192");
    nextBtn->setObjectName("primaryButton");
    nextBtn->setMinimumHeight(44);
    connect(nextBtn, &QPushButton::clicked, this, [this]{
        if (validateCustomerName(false)) {
            goToStep(4);
        }
    });

    navRow->addWidget(backBtn);
    navRow->addStretch();
    navRow->addWidget(nextBtn);
    lay->addLayout(navRow);

    return page;
}

// ─────────────────────────────────────────────────────────────
//  STEP 4 : PAYMENT PROCESSING
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildPaymentStep()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setSpacing(16);

    QLabel *title = new QLabel("Payment Processing & Checkout");
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    m_payAmountDueLbl = new QLabel("Total Amount Due: PKR 0.00");
    m_payAmountDueLbl->setStyleSheet("font-size: 20px; font-weight: bold; color: #38bdf8; padding: 10px; background-color: #1e293b; border-radius: 8px; text-align: center;");
    lay->addWidget(m_payAmountDueLbl);

    QFormLayout *form = new QFormLayout;
    form->setSpacing(12);

    m_paymentModeCombo = new QComboBox;
    m_paymentModeCombo->addItem("cash");
    m_paymentModeCombo->addItem("card");
    m_paymentModeCombo->addItem("wallet");
    m_paymentModeCombo->setMinimumHeight(38);
    connect(m_paymentModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &OrderPage::onPaymentModeChanged);
    form->addRow("Payment Mode:", m_paymentModeCombo);

    m_merchantCombo = new QComboBox;
    m_merchantCombo->setMinimumHeight(38);
    form->addRow("Payment Merchant / Provider:", m_merchantCombo);

    m_customMerchantEdit = new QLineEdit;
    m_customMerchantEdit->setPlaceholderText("Specify custom merchant name");
    m_customMerchantEdit->setVisible(false);
    form->addRow("", m_customMerchantEdit);

    m_orderStatusCombo = new QComboBox;
    m_orderStatusCombo->addItem("paid");
    m_orderStatusCombo->addItem("in-progress");
    m_orderStatusCombo->addItem("on-hold");
    m_orderStatusCombo->setMinimumHeight(38);
    form->addRow("Order Status:", m_orderStatusCombo);

    m_specialDiscountSpin = new QDoubleSpinBox;
    m_specialDiscountSpin->setRange(0.0, 8.0);
    m_specialDiscountSpin->setDecimals(2);
    m_specialDiscountSpin->setSingleStep(0.5);
    m_specialDiscountSpin->setSuffix(" %");
    m_specialDiscountSpin->setMinimumHeight(38);
    m_specialDiscountSpin->setToolTip("Special discount cannot exceed 8.00% per store policy");
    double defaultSpecial = m_seasonMgr ? m_seasonMgr->getSpecialDiscountPercentage() : 0.0;
    if (defaultSpecial > 8.0) defaultSpecial = 8.0;
    if (defaultSpecial < 0.0) defaultSpecial = 0.0;
    m_specialDiscountSpin->setValue(defaultSpecial);
    connect(m_specialDiscountSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &OrderPage::onSpecialDiscountChanged);
    form->addRow("Special Discount (max 8%):", m_specialDiscountSpin);

    m_amountTenderedEdit = new QLineEdit;
    m_amountTenderedEdit->setPlaceholderText("Amount given by customer");
    m_amountTenderedEdit->setMinimumHeight(38);
    connect(m_amountTenderedEdit, &QLineEdit::textChanged, this, &OrderPage::onAmountTenderedChanged);
    form->addRow("Cash Received (PKR):", m_amountTenderedEdit);

    m_changeReturnLbl = new QLabel("Change to Return: PKR 0.00");
    m_changeReturnLbl->setStyleSheet("font-size: 15px; font-weight: bold; color: #10b981;");
    form->addRow("Balance Returned:", m_changeReturnLbl);

    lay->addLayout(form);
    lay->addStretch();

    onPaymentModeChanged(0);

    QHBoxLayout *navRow = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("\u2190 Back to Customer");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setStyleSheet(
        "QPushButton { background-color: #2563eb; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 20px; border: 1px solid #60a5fa; } "
        "QPushButton:hover { background-color: #1d4ed8; } QPushButton:pressed { background-color: #1e40af; }");
    connect(backBtn, &QPushButton::clicked, this, [this]{ goToStep(3); });

    QPushButton *nextBtn = new QPushButton("Review Bill Receipt \u2192");
    nextBtn->setObjectName("primaryButton");
    nextBtn->setMinimumHeight(44);
    connect(nextBtn, &QPushButton::clicked, this, [this]{
        if (validateCashPayment(true)) {
            goToStep(5);
        }
    });

    navRow->addWidget(backBtn);
    navRow->addStretch();
    navRow->addWidget(nextBtn);
    lay->addLayout(navRow);

    return page;
}

// ─────────────────────────────────────────────────────────────
//  STEP 5 : BILL REVIEW & PDF PRINTING
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildBillStep()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setSpacing(12);

    QHBoxLayout *topRow = new QHBoxLayout;
    QLabel *title = new QLabel("Bill & Receipt Review");
    title->setObjectName("pageTitle");
    topRow->addWidget(title);
    topRow->addStretch();

    m_billStatusBadge = new QLabel("PENDING CONFIRMATION");
    m_billStatusBadge->setStyleSheet("padding: 6px 12px; font-weight: bold; border-radius: 6px;");
    topRow->addWidget(m_billStatusBadge);
    lay->addLayout(topRow);

    m_billReceiptBrowser = new QTextBrowser(this);
    m_billReceiptBrowser->setStyleSheet(
        "QTextBrowser { background-color: #ffffff; color: #1e293b; border: 1px solid #cbd5e1; "
        "border-radius: 8px; padding: 12px; font-family: Arial, 'Segoe UI', sans-serif; }"
        "QTextBrowser::viewport { background-color: #ffffff; }");
    lay->addWidget(m_billReceiptBrowser, 1);

    QHBoxLayout *actRow = new QHBoxLayout;
    actRow->setSpacing(10);

    QPushButton *backBtn = new QPushButton("\u2190 Back to Payment");
    backBtn->setMinimumHeight(42);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setStyleSheet(
        "QPushButton { background-color: #2563eb; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 20px; border: 1px solid #60a5fa; } "
        "QPushButton:hover { background-color: #1d4ed8; } QPushButton:pressed { background-color: #1e40af; }");
    connect(backBtn, &QPushButton::clicked, this, [this]{ goToStep(4); });
    actRow->addWidget(backBtn);

    m_printPdfBtn = new QPushButton("Save as PDF");
    m_printPdfBtn->setMinimumHeight(42);
    m_printPdfBtn->setCursor(Qt::PointingHandCursor);
    m_printPdfBtn->setStyleSheet(
        "QPushButton { background-color: #10b981; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 20px; border: 1px solid #34d399; } "
        "QPushButton:hover { background-color: #059669; } QPushButton:pressed { background-color: #047857; }");
    connect(m_printPdfBtn, &QPushButton::clicked, this, &OrderPage::printPdfBill);
    actRow->addWidget(m_printPdfBtn);

    actRow->addStretch();

    m_newOrderBtn = new QPushButton("+ New Order");
    m_newOrderBtn->setObjectName("primaryButton");
    m_newOrderBtn->setMinimumHeight(42);
    m_newOrderBtn->setCursor(Qt::PointingHandCursor);
    m_newOrderBtn->setStyleSheet(
        "QPushButton { background-color: #0284c7; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 20px; border: 1px solid #38bdf8; } "
        "QPushButton:hover { background-color: #0369a1; } QPushButton:pressed { background-color: #075985; } "
        "QPushButton:disabled { background-color: #475569; color: #94a3b8; border: 1px solid #334155; }");
    m_newOrderBtn->setEnabled(true);
    connect(m_newOrderBtn, &QPushButton::clicked, this, &OrderPage::resetNewOrder);
    actRow->addWidget(m_newOrderBtn);

    m_completeOrderBtn = new QPushButton("Confirm & Save Order");
    m_completeOrderBtn->setObjectName("primaryButton");
    m_completeOrderBtn->setMinimumHeight(42);
    connect(m_completeOrderBtn, &QPushButton::clicked, this, &OrderPage::completeAndSaveOrder);
    actRow->addWidget(m_completeOrderBtn);

    lay->addLayout(actRow);
    return page;
}

// ─────────────────────────────────────────────────────────────
//  STEP SWITCHING & WORKFLOW NAVIGATION
// ─────────────────────────────────────────────────────────────
void OrderPage::goToStep(int index)
{
    if (index < 0 || index >= m_stack->count())
        return;

    if (m_currentStep == 0 && index != 0) {
        stopCamera();
    }

    m_currentStep = index;
    m_stack->setCurrentIndex(index);
    updateStepIndicator();

    // Show barcode bar only on Scan step (index == 0)
    if (m_fastBarFrame) m_fastBarFrame->setVisible(index == 0);

    if (index == 1) {
        if (m_productRepo->count() == 0) m_productRepo->load();
        m_descProductCombo->blockSignals(true);
        m_descProductCombo->clear();
        for (const Product &p : m_productRepo->all()) {
            m_descProductCombo->addItem(QString("%1 — %2 (Barcode: %3)").arg(p.acronym).arg(p.name).arg(p.barcode));
        }
        m_descProductCombo->blockSignals(false);
        if (m_productRepo->count() > 0)
            displayProductInInspector(m_productRepo->all().first());
    } else if (index == 2) {
        refreshCartTable();
    } else if (index == 3) {
        ensureOrderAndBillIds();
    } else if (index == 4) {
        refreshTotals();
    } else if (index == 5) {
        refreshBillPreview();
    }
}

void OrderPage::updateStepIndicator()
{
    for (int i = 0; i < m_stepButtons.size(); ++i) {
        QPushButton *btn = m_stepButtons[i];
        if (i == m_currentStep) {
            btn->setStyleSheet(
                "QPushButton { background-color: #0284c7; color: #ffffff; font-weight: 700; "
                "font-size: 12px; border-radius: 6px; padding: 0px 14px; border: 1px solid #38bdf8; }");
        } else {
            btn->setStyleSheet(
                "QPushButton { background-color: transparent; color: #94a3b8; font-weight: 600; "
                "font-size: 12px; border-radius: 6px; padding: 0px 12px; border: none; } "
                "QPushButton:hover { background-color: #1e293b; color: #f1f5f9; }");
        }
    }
}

// ─────────────────────────────────────────────────────────────
//  BARCODE SCANNING & CART LOGIC
// ─────────────────────────────────────────────────────────────
void OrderPage::onBarcodeScanned(const QString &barcode)
{
    emit statusMessage("Camera scanned: " + barcode, true);
    validateAndAddByBarcode(barcode);
}

void OrderPage::submitFastBarcodeIfPresent()
{
    if (!m_fastBarcodeInput) return;
    const QString barcode = m_fastBarcodeInput->text().trimmed();
    if (barcode.isEmpty()) return;
    validateAndAddByBarcode(barcode);
}

void OrderPage::validateAndAddByBarcode(const QString &barcode)
{
    const QString normalizedBarcode = barcode.trimmed();
    if (normalizedBarcode.isEmpty()) return;

    if (m_orderAlreadySaved) {
        resetNewOrder();
    }

    if (!m_productRepo || !m_productRepo->load()) {
        showProductUnavailable(normalizedBarcode, "Product.txt could not be read. Check the product data file and try again.");
        emit statusMessage("Could not read Product.txt.", false);
        return;
    }

    const auto optProduct = m_productRepo->findByBarcode(normalizedBarcode);
    if (!optProduct.has_value()) {
        const QString errMsg = QString("No item found for this barcode: %1").arg(normalizedBarcode);
        showProductUnavailable(normalizedBarcode, errMsg);
        emit statusMessage(errMsg, false);
        QMessageBox::warning(this, "Barcode Not Found",
                             QString("No item found for this barcode: %1\n\nThis barcode is not stored in product.txt.").arg(normalizedBarcode));
        if (m_fastBarcodeInput) {
            m_fastBarcodeInput->setText(normalizedBarcode);
            m_fastBarcodeInput->selectAll();
            m_fastBarcodeInput->setFocus();
        }
        return;
    }

    const int qty = 1;
    const Product &product = optProduct.value();

    int alreadyInCart = 0;
    for (const CartItem &ci : m_cart) {
        if (ci.product.barcode == normalizedBarcode)
            alreadyInCart += ci.quantity;
    }

    if (qty + alreadyInCart > product.availableQty) {
        updateLastScannedCard(product, 0);
        m_hasScannedProduct = false;
        m_productLookupStatusLbl->setText(QString("%1 is in Product.txt, but only %2 unit(s) are available.")
                                             .arg(product.name).arg(product.availableQty));
        m_productLookupStatusLbl->setStyleSheet("color: #f59e0b; font-size: 13px; font-weight: bold; padding: 4px 0;");
        emit statusMessage(
            QString("Stock limit: %1 available, %2 already in cart.")
                .arg(product.availableQty).arg(alreadyInCart), false);
        QMessageBox::warning(this, "Stock Limit",
                             QString("Cannot add %1. Only %2 unit(s) in stock, and %3 already in cart.")
                                 .arg(product.name).arg(product.availableQty).arg(alreadyInCart));
        if (m_fastBarcodeInput) { m_fastBarcodeInput->selectAll(); m_fastBarcodeInput->setFocus(); }
        return;
    }

    addProductToCart(product, qty);
    updateLastScannedCard(product, qty);
    m_productLookupStatusLbl->setText(QString("✔ %1 added to cart · quantity %2.").arg(product.name).arg(qty));
    m_productLookupStatusLbl->setStyleSheet("color: #10b981; font-size: 13px; font-weight: bold; padding: 4px 0;");

    if (m_fastBarcodeInput) {
        m_fastBarcodeInput->clear();
        m_fastBarcodeInput->setFocus();
    }
}

void OrderPage::addProductToCart(const Product &product, int qty)
{
    for (CartItem &ci : m_cart) {
        if (ci.product.barcode == product.barcode) {
            ci.quantity += qty;
            refreshCartTable();
            emit statusMessage(QString("Updated: %1 × %2").arg(product.name).arg(ci.quantity), true);
            return;
        }
    }

    CartItem newItem;
    newItem.product  = product;
    newItem.quantity = qty;
    m_cart.append(newItem);
    refreshCartTable();
    emit statusMessage(QString("Added: %1").arg(product.name), true);
}

void OrderPage::updateLastScannedCard(const Product &product, int qty)
{
    m_lastScannedProduct = product;
    m_hasScannedProduct = true;

    m_scannedNameLbl->setText(product.name);
    m_scannedIdLbl->setText(QString::number(product.productId));
    m_scannedBarcodeLbl->setText(product.barcode);
    m_scannedAcronymLbl->setText(product.acronym);
    m_scannedPriceLbl->setText(QString("PKR %1").arg(product.unitPrice, 0, 'f', 2));
    m_scannedTaxLbl->setText(QString("PKR %1").arg(product.tax, 0, 'f', 2));
    m_scannedDiscountLbl->setText(QString("PKR %1").arg(product.discount, 0, 'f', 2));
    m_scannedUnitLbl->setText(product.unit);
    m_scannedStockLbl->setText(QString::number(product.availableQty));
    m_scannedPathLbl->setText(product.barcodeFilePath);
    m_scannedAddedQtyLbl->setText(QString::number(qty));

    if (m_emptyPlaceholderCard) m_emptyPlaceholderCard->setVisible(false);
    if (m_lastScannedCard) m_lastScannedCard->setVisible(true);
}

void OrderPage::showProductUnavailable(const QString &barcode, const QString &message)
{
    m_hasScannedProduct = false;
    m_scannedNameLbl->setText("No item found");
    m_scannedIdLbl->setText("—");
    m_scannedBarcodeLbl->setText(barcode);
    m_scannedAcronymLbl->setText("—");
    m_scannedPriceLbl->setText("—");
    m_scannedTaxLbl->setText("—");
    m_scannedDiscountLbl->setText("—");
    m_scannedUnitLbl->setText("—");
    m_scannedStockLbl->setText("—");
    m_scannedPathLbl->setText("—");
    m_scannedAddedQtyLbl->setText("0");
    m_productLookupStatusLbl->setText(message);
    m_productLookupStatusLbl->setStyleSheet("color: #ef4444; font-size: 13px; font-weight: 700; padding: 4px 0;");
    if (m_emptyPlaceholderCard) m_emptyPlaceholderCard->setVisible(false);
    if (m_lastScannedCard) m_lastScannedCard->setVisible(true);
}

void OrderPage::clearScannedProductCard()
{
    m_hasScannedProduct = false;
    m_scannedNameLbl->setText("—");
    m_scannedIdLbl->setText("—");
    m_scannedBarcodeLbl->setText("—");
    m_scannedAcronymLbl->setText("—");
    m_scannedPriceLbl->setText("—");
    m_scannedTaxLbl->setText("—");
    m_scannedDiscountLbl->setText("—");
    m_scannedUnitLbl->setText("—");
    m_scannedStockLbl->setText("—");
    m_scannedPathLbl->setText("—");
    m_scannedAddedQtyLbl->setText("0");
    m_productLookupStatusLbl->setText("Scan or type a barcode to show product details here.");
    m_productLookupStatusLbl->setStyleSheet("font-size: 12px; color: #94a3b8; padding: 2px 0;");
    if (m_lastScannedCard) m_lastScannedCard->setVisible(false);
    if (m_emptyPlaceholderCard) m_emptyPlaceholderCard->setVisible(true);
}

void OrderPage::removeLastScannedItem()
{
    if (!m_hasScannedProduct) return;
    const QString bc = m_lastScannedProduct.barcode;
    for (int i = 0; i < m_cart.size(); ++i) {
        if (m_cart[i].product.barcode == bc) {
            m_cart.removeAt(i);
            break;
        }
    }
    clearScannedProductCard();
    refreshCartTable();
}

void OrderPage::removeSelectedFromCart()
{
    const int row = m_cartTable ? m_cartTable->currentRow() : -1;
    if (row < 0 || row >= m_cart.size()) return;
    const QString name = m_cart[row].product.name;
    m_cart.removeAt(row);
    refreshCartTable();
    emit statusMessage(QString("Removed: %1").arg(name), true);
}

void OrderPage::refreshCartTable()
{
    m_cartTable->setRowCount(0);

    QList<BillItem> billItems;
    QList<double> taxes;
    int totalItems = 0;

    for (int i = 0; i < m_cart.size(); ++i) {
        const CartItem &ci = m_cart[i];
        totalItems += ci.quantity;

        BillItem bi;
        bi.acronym   = ci.product.acronym;
        bi.unitPrice = ci.product.unitPrice;
        bi.discount  = ci.product.discount;
        bi.quantity  = ci.quantity;
        bi.lineTotal = ci.quantity * (ci.product.unitPrice - ci.product.discount);
        billItems.append(bi);
        taxes.append(ci.product.tax);

        const int row = m_cartTable->rowCount();
        m_cartTable->insertRow(row);

        auto setC = [&](int col, const QString &text, Qt::AlignmentFlag align = Qt::AlignCenter) {
            QTableWidgetItem *it = new QTableWidgetItem(text);
            it->setTextAlignment(align);
            m_cartTable->setItem(row, col, it);
        };

        setC(0, QString::number(i + 1));
        setC(1, ci.product.barcode);
        setC(2, ci.product.acronym);
        setC(3, ci.product.name, Qt::AlignLeft);
        setC(4, QString("PKR %1").arg(ci.product.unitPrice, 0, 'f', 2));
        setC(5, QString("PKR %1").arg(ci.product.discount, 0, 'f', 2));
        setC(6, QString::number(ci.quantity));
        setC(7, QString("PKR %1").arg(bi.lineTotal + (ci.product.tax * ci.quantity), 0, 'f', 2));
    }

    double seasonalPercent = m_seasonMgr ? m_seasonMgr->getActiveSeasonalDiscountPercentage() : 0.0;
    double specialPercent  = m_specialDiscountSpin ? m_specialDiscountSpin->value()
                                                   : (m_seasonMgr ? m_seasonMgr->getSpecialDiscountPercentage() : 0.0);
    specialPercent = std::clamp(specialPercent, 0.0, 8.0);

    CalculationResult calc = BillCalculator::calculate(billItems, taxes, seasonalPercent, specialPercent);

    m_cartItemsCountLbl->setText(QString("Total Items: %1").arg(totalItems));
    m_cartSubtotalLbl->setText(QString("PKR %1").arg(calc.grossSubtotal, 0, 'f', 2));
    m_cartDiscountLbl->setText(QString("PKR %1").arg(calc.totalProductDiscount, 0, 'f', 2));
    m_cartSeasonalDiscLbl->setText(QString("PKR %1 (%2%)").arg(calc.seasonalDiscount, 0, 'f', 2).arg(seasonalPercent, 0, 'f', 1));
    m_cartSpecialDiscLbl->setText(QString("PKR %1 (%2%)").arg(calc.specialDiscount, 0, 'f', 2).arg(specialPercent, 0, 'f', 1));
    m_cartTaxLbl->setText(QString("PKR %1").arg(calc.totalTax, 0, 'f', 2));
    m_cartTotalPayableLbl->setText(QString("PKR %1").arg(calc.totalPayable, 0, 'f', 2));

    if (m_cartTable->rowCount() > 0)
        m_cartTable->selectRow(0);
    else {
        m_cartTable->insertRow(0);
        m_cartTable->setSpan(0, 0, 1, m_cartTable->columnCount());
        auto *empty = new QTableWidgetItem("Your cart is empty. Scan or look up a product to get started.");
        empty->setTextAlignment(Qt::AlignCenter);
        empty->setFlags(Qt::NoItemFlags);
        m_cartTable->setItem(0, 0, empty);
        m_cartTable->setRowHeight(0, 72);
    }
}

void OrderPage::increaseSelectedItemQty()
{
    int row = m_cartTable->currentRow();
    if (row < 0 || row >= m_cart.size()) return;

    CartItem &ci = m_cart[row];
    if (ci.quantity + 1 > ci.product.availableQty) {
        QMessageBox::warning(this, "Stock Limit",
            QString("Cannot increase quantity. Maximum stock for \"%1\" is %2.").arg(ci.product.name).arg(ci.product.availableQty));
        return;
    }
    ci.quantity += 1;
    refreshCartTable();
    m_cartTable->selectRow(row);
    emit statusMessage(QString("%1 quantity increased to %2.").arg(ci.product.name).arg(ci.quantity), true);
}

void OrderPage::decreaseSelectedItemQty()
{
    int row = m_cartTable->currentRow();
    if (row < 0 || row >= m_cart.size()) return;

    CartItem &ci = m_cart[row];
    if (ci.quantity <= 1) {
        emit statusMessage("Quantity is already at minimum (1). Use Remove Selected to remove.", false);
        return;
    }
    ci.quantity -= 1;
    refreshCartTable();
    m_cartTable->selectRow(row);
    emit statusMessage(QString("%1 quantity decreased to %2.").arg(ci.product.name).arg(ci.quantity), true);
}

void OrderPage::clearCart()
{
    if (!m_cart.isEmpty()) {
        const auto r = QMessageBox::question(this, "Clear Cart", "Clear all items from this order?", QMessageBox::Yes | QMessageBox::No);
        if (r != QMessageBox::Yes) return;
    }
    resetNewOrder();
}

void OrderPage::displayProductInInspector(const Product &product)
{
    auto setR = [&](int row, const QString &attr, const QString &val) {
        QTableWidgetItem *it0 = new QTableWidgetItem(attr);
        QTableWidgetItem *it1 = new QTableWidgetItem(val);
        it0->setFont(QFont("Segoe UI", 9, QFont::Bold));
        m_descSpecsTable->setItem(row, 0, it0);
        m_descSpecsTable->setItem(row, 1, it1);
    };

    setR(0, "Product ID", QString::number(product.productId));
    setR(1, "Barcode", product.barcode);
    setR(2, "Category ID", product.categoryId);
    setR(3, "Name", product.name);
    setR(4, "Acronym", product.acronym);
    setR(5, "Measurement Unit", product.unit);
    setR(6, "Unit Price", QString("PKR %1").arg(product.unitPrice, 0, 'f', 2));
    setR(7, "Tax per Unit", QString("PKR %1").arg(product.tax, 0, 'f', 2));
    setR(8, "Available Stock", QString("%1 units").arg(product.availableQty));
}

void OrderPage::onProductSelectedInInspector(int idx)
{
    if (m_productRepo && idx >= 0 && idx < m_productRepo->count()) {
        displayProductInInspector(m_productRepo->all().at(idx));
    }
}

void OrderPage::onPaymentModeChanged(int)
{
    const QString mode = m_paymentModeCombo->currentText().toLower();
    m_merchantCombo->clear();
    if (mode == "cash") {
        m_merchantCombo->addItem("Cash Counter");
        m_amountTenderedEdit->setEnabled(true);
    } else if (mode == "card") {
        m_merchantCombo->addItems({"Visa", "Mastercard", "ABL", "HBL", "Meezan Bank", "Bank Alfalah", "Standard Chartered"});
        m_amountTenderedEdit->setEnabled(false);
    } else if (mode == "wallet") {
        m_merchantCombo->addItems({"JazzCash", "EasyPaisa", "SadaPay", "NayaPay", "UPaisa"});
        m_amountTenderedEdit->setEnabled(false);
    }
}

void OrderPage::onSpecialDiscountChanged(double value)
{
    Q_UNUSED(value);
    refreshTotals();
    refreshCartTable();
}

void OrderPage::onAmountTenderedChanged(const QString &text)
{
    bool ok = false;
    double given = text.toDouble(&ok);
    Bill b = buildBill();
    if (ok && given >= b.totalPayable) {
        m_changeReturnLbl->setText(QString("Change to Return: PKR %1").arg(given - b.totalPayable, 0, 'f', 2));
        m_changeReturnLbl->setStyleSheet("color: #10b981; font-weight: bold; font-size: 15px;");
    } else if (ok) {
        m_changeReturnLbl->setText(QString("Remaining Due: PKR %1").arg(b.totalPayable - given, 0, 'f', 2));
        m_changeReturnLbl->setStyleSheet("color: #ef4444; font-weight: bold; font-size: 15px;");
    } else {
        m_changeReturnLbl->setText("Change to Return: PKR 0.00");
    }
}

bool OrderPage::validateCashPayment(bool showMsg)
{
    if (m_paymentModeCombo->currentText() != "cash")
        return true;

    bool ok = false;
    double given = m_amountTenderedEdit->text().toDouble(&ok);
    double total = buildBill().totalPayable;

    if (ok && given >= total)
        return true;

    if (showMsg) {
        QMessageBox::warning(this, "Insufficient Cash", QString("Amount received must be at least PKR %1.").arg(total, 0, 'f', 2));
        m_amountTenderedEdit->setFocus();
    }
    return false;
}

bool OrderPage::validateCustomerName(bool)
{
    const QString name = m_customerNameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "Customer Name Required",
                             "Please enter the customer's name.\n"
                             "The name must start with a letter and contain only letters and spaces.");
        m_customerNameEdit->setFocus();
        return false;
    }
    static const QRegularExpression nameRx("^[A-Za-z][A-Za-z ]*$");
    if (!nameRx.match(name).hasMatch()) {
        QMessageBox::warning(this, "Invalid Customer Name",
                             "The customer name must:\n"
                             "• Start with a letter (not a number or space)\n"
                             "• Contain only letters (A–Z, a–z) and spaces\n\n"
                             "Example: \"Ali Hassan\" or \"Sarah\"");
        m_customerNameEdit->setFocus();
        m_customerNameEdit->selectAll();
        return false;
    }
    return true;
}

void OrderPage::ensureOrderAndBillIds()
{
    if (m_currentOrderId.isEmpty()) {
        m_currentOrderId = Order::generateId(QDate::currentDate().day());
    }
    if (m_currentBillId.isEmpty()) {
        m_currentBillId = Bill::generateId();
    }
    if (m_previewOrderIdLbl) m_previewOrderIdLbl->setText(m_currentOrderId);
    if (m_previewOrderDateLbl) {
        const QDateTime now = QDateTime::currentDateTime();
        m_previewOrderDateLbl->setText(now.toString("yyyy-MM-dd hh:mm:ss"));
    }
}

void OrderPage::refreshTotals()
{
    ensureOrderAndBillIds();
    Bill b = buildBill();
    m_payAmountDueLbl->setText(QString("Total Amount Due: PKR %1").arg(b.totalPayable, 0, 'f', 2));
    onAmountTenderedChanged(m_amountTenderedEdit->text());
}

Bill OrderPage::buildBill() const
{
    Bill b;
    b.billId       = m_currentBillId.isEmpty() ? Bill::generateId() : m_currentBillId;
    b.orderId      = m_currentOrderId.isEmpty() ? Order::generateId(QDate::currentDate().day()) : m_currentOrderId;
    b.customerName = m_customerNameEdit ? m_customerNameEdit->text().trimmed() : "Customer";
    if (b.customerName.isEmpty()) b.customerName = "Customer";

    const QDateTime now = QDateTime::currentDateTime();
    b.billDate = now.toString("yyyy-MM-dd");
    b.billTime = now.toString("hh:mm:ss");

    QList<double> taxes;
    for (const CartItem &ci : m_cart) {
        BillItem bi;
        bi.acronym   = ci.product.acronym;
        bi.unitPrice = ci.product.unitPrice;
        bi.discount  = ci.product.discount;
        bi.quantity  = ci.quantity;
        bi.lineTotal = ci.quantity * (ci.product.unitPrice - ci.product.discount);
        b.items.append(bi);
        taxes.append(ci.product.tax);
    }

    double seasonalPercent = m_seasonMgr ? m_seasonMgr->getActiveSeasonalDiscountPercentage(now.date()) : 0.0;
    double specialPercent  = m_specialDiscountSpin ? m_specialDiscountSpin->value()
                                                   : (m_seasonMgr ? m_seasonMgr->getSpecialDiscountPercentage() : 0.0);
    specialPercent = std::clamp(specialPercent, 0.0, 8.0);

    bool okGiven = false;
    double given = m_amountTenderedEdit ? m_amountTenderedEdit->text().toDouble(&okGiven) : 0.0;

    CalculationResult calc = BillCalculator::calculate(b.items, taxes, seasonalPercent, specialPercent, okGiven ? given : 0.0);

    b.totalWithoutTax  = calc.grossSubtotal;
    b.totalTax         = calc.totalTax;
    b.totalDiscount    = calc.totalProductDiscount;
    b.seasonalDiscount = calc.seasonalDiscount;
    b.specialDiscount  = calc.specialDiscount;
    b.totalPayable     = calc.totalPayable;
    b.amountReceived   = okGiven ? given : calc.totalPayable;
    b.balanceReturned  = (b.amountReceived > b.totalPayable) ? (b.amountReceived - b.totalPayable) : 0.0;
    b.paymentStatus    = m_orderStatusCombo ? m_orderStatusCombo->currentText().toLower() : "paid";

    return b;
}

Order OrderPage::buildOrder() const
{
    Order o;
    const QDateTime now = QDateTime::currentDateTime();
    o.orderId          = m_currentOrderId.isEmpty() ? Order::generateId(now.date().day()) : m_currentOrderId;
    o.orderDate        = now.toString("yyyy-MM-dd");
    o.orderTime        = now.toString("hh:mm:ss");
    o.customerName     = m_customerNameEdit ? m_customerNameEdit->text().trimmed() : "Customer";
    if (o.customerName.isEmpty()) o.customerName = "Customer";
    o.customerContact  = m_customerContactEdit ? m_customerContactEdit->text().trimmed() : "";
    o.status           = m_orderStatusCombo ? m_orderStatusCombo->currentText().toLower() : "paid";
    o.paymentMode      = m_paymentModeCombo ? m_paymentModeCombo->currentText().toLower() : "cash";
    o.paymentMerchant  = m_merchantCombo ? m_merchantCombo->currentText().trimmed() : "Cash Desk";

    Bill b = buildBill();
    o.paymentAmount    = b.totalPayable;
    return o;
}

QList<OrderDetail> OrderPage::buildOrderDetails() const
{
    const QString oid = m_currentOrderId.isEmpty() ? Order::generateId(QDate::currentDate().day()) : m_currentOrderId;
    QList<OrderDetail> list;
    for (const CartItem &ci : m_cart) {
        OrderDetail od;
        od.orderId   = oid;
        od.productId = ci.product.productId;
        od.barcode   = ci.product.barcode;
        od.quantity  = ci.quantity;
        list.append(od);
    }
    return list;
}

void OrderPage::refreshBillPreview()
{
    ensureOrderAndBillIds();
    Bill b = buildBill();
    Order o = buildOrder();

    QList<BillDetail> details;
    for (const CartItem &ci : m_cart) {
        BillDetail bd;
        bd.billId              = b.billId;
        bd.productAcronym      = ci.product.acronym;
        bd.unitPriceWithoutTax = ci.product.unitPrice;
        bd.productQuantity     = ci.quantity;
        bd.lineDiscount        = ci.product.discount * ci.quantity;
        details.append(bd);
    }

    const QString html = PDFGenerator::generateReceiptHtml(b, o.paymentMode, o.paymentMerchant, o.customerContact, details);
    m_billReceiptBrowser->setHtml(html);
}

bool OrderPage::saveCurrentOrderAndBill(bool showPrompt)
{
    if (m_cart.isEmpty()) {
        if (showPrompt) QMessageBox::warning(this, "Empty Cart", "The cart is empty. Add items first.");
        return false;
    }

    if (!validateCustomerName(true))
        return false;

    ensureOrderAndBillIds();

    Order order = buildOrder();
    QList<OrderDetail> details = buildOrderDetails();
    Bill bill = buildBill();

    // If editing an existing order, route to OrderEditor (Requirement 3)
    if (m_isEditingExistingOrder && m_orderEditor) {
        double seasonalPercent = m_seasonMgr ? m_seasonMgr->getActiveSeasonalDiscountPercentage() : 0.0;
        double specialPercent  = m_specialDiscountSpin ? m_specialDiscountSpin->value()
                                                       : (m_seasonMgr ? m_seasonMgr->getSpecialDiscountPercentage() : 0.0);
        specialPercent = std::clamp(specialPercent, 0.0, 8.0);
        QString err;

        if (m_orderEditor->commitEdits(m_editingOriginalOrderId, details, order.customerName, order.customerContact,
                                       order.paymentMode, order.paymentMerchant, bill.amountReceived,
                                       seasonalPercent, specialPercent, err)) {
            m_orderAlreadySaved = true;
            m_isEditingExistingOrder = false;
            m_billStatusBadge->setText("\u2714 ORDER UPDATED");
            m_billStatusBadge->setStyleSheet("background-color: #12301f; color: #7ee2a8; font-weight: bold; padding: 6px 12px; border-radius: 6px;");
            m_completeOrderBtn->setEnabled(false);
            m_newOrderBtn->setEnabled(true);
            emit statusMessage(QString("Order #%1 updated successfully.").arg(m_editingOriginalOrderId), true);
            QMessageBox::information(this, "Order Updated", QString("Order #%1 has been successfully updated!").arg(m_editingOriginalOrderId));
            return true;
        } else {
            QMessageBox::critical(this, "Edit Failed", err);
            return false;
        }
    }

    // New Order save
    // Check available stock
    for (const CartItem &ci : m_cart) {
        auto current = m_productRepo->findById(ci.product.productId);
        if (!current.has_value() || ci.quantity > current->availableQty) {
            if (showPrompt)
                QMessageBox::warning(this, "Insufficient Stock",
                    QString("Not enough stock for \"%1\". Available: %2.")
                        .arg(ci.product.name).arg(current.has_value() ? current->availableQty : 0));
            return false;
        }
    }

    // Save Order.txt & OrderDetail.txt
    QString orderPath  = m_dataDir + "/Order.txt";
    QString detailPath = m_dataDir + "/OrderDetail.txt";
    OrderRepository ordRepo(orderPath, detailPath);
    const bool replacingDetails = !ordRepo.loadDetailsForOrder(order.orderId).isEmpty();
    const bool detailsSaved = ordRepo.saveOrder(order) && (replacingDetails
        ? ordRepo.updateDetailsForOrder(order.orderId, details)
        : ordRepo.saveDetails(details));
    if (!detailsSaved) {
        if (showPrompt) QMessageBox::critical(this, "Save Failed", "Could not write to Order.txt or OrderDetail.txt.");
        return false;
    }

    // Save Bill.txt (Requirement 8)
    QString billPath = m_dataDir + "/Bill.txt";
    BillRepository bRepo(billPath);
    if (!bRepo.saveBill(bill)) {
        if (showPrompt) QMessageBox::critical(this, "Save Failed", "Could not write to Bill.txt.");
        return false;
    }

    // Save BillDetail.txt (Requirement 9)
    QList<BillDetail> bDetails;
    for (const CartItem &ci : m_cart) {
        BillDetail bd;
        bd.billId              = bill.billId;
        bd.productAcronym      = ci.product.acronym;
        bd.unitPriceWithoutTax = ci.product.unitPrice;
        bd.productQuantity     = ci.quantity;
        bd.lineDiscount        = ci.product.discount * ci.quantity;
        bDetails.append(bd);
    }
    QString billDetailPath = m_dataDir + "/BillDetail.txt";
    BillDetailRepository bdRepo(billDetailPath);
    bdRepo.saveDetails(bDetails);

    // Reduce stock in Product.txt (Requirement 5)
    for (const CartItem &ci : m_cart) {
        m_productRepo->reduceStock(ci.product.productId, ci.quantity);
    }
    m_productRepo->save();

    m_orderAlreadySaved = true;
    m_billStatusBadge->setText("\u2714 ORDER CONFIRMED");
    m_billStatusBadge->setStyleSheet("background-color: #12301f; color: #7ee2a8; font-weight: bold; padding: 6px 12px; border-radius: 6px;");
    m_completeOrderBtn->setEnabled(false);
    m_newOrderBtn->setEnabled(true);

    emit statusMessage("Order confirmed successfully.", true);
    return true;
}

void OrderPage::completeAndSaveOrder()
{
    if (!validateCashPayment(true)) return;
    // No confirmation dialog — single click to pay
    saveCurrentOrderAndBill(true);
}

void OrderPage::resetNewOrder()
{
    m_cart.clear();
    m_orderAlreadySaved = false;
    m_isEditingExistingOrder = false;
    m_editingOriginalOrderId.clear();

    const QDateTime now = QDateTime::currentDateTime();
    m_currentOrderId = Order::generateId(now.date().day());
    m_currentBillId  = Bill::generateId();

    if (m_customerNameEdit) m_customerNameEdit->clear();
    if (m_customerContactEdit) m_customerContactEdit->clear();
    if (m_orderStatusCombo) m_orderStatusCombo->setCurrentIndex(0);
    if (m_specialDiscountSpin) {
        double defaultSpecial = m_seasonMgr ? m_seasonMgr->getSpecialDiscountPercentage() : 0.0;
        m_specialDiscountSpin->setValue(std::clamp(defaultSpecial, 0.0, 8.0));
    }
    if (m_amountTenderedEdit) m_amountTenderedEdit->clear();
    if (m_changeReturnLbl) m_changeReturnLbl->setText("Change to Return: PKR 0.00");
    if (m_billStatusBadge) {
        m_billStatusBadge->setText("PENDING CONFIRMATION");
        m_billStatusBadge->setStyleSheet("");
    }
    if (m_completeOrderBtn) m_completeOrderBtn->setEnabled(true);
    if (m_newOrderBtn) m_newOrderBtn->setEnabled(true);

    clearScannedProductCard();
    if (m_cameraWidget) m_cameraWidget->resetView();

    refreshCartTable();
    goToStep(0);
    emit statusMessage("Ready for next customer.", true);
}

void OrderPage::generateBill()
{
    if (m_cart.isEmpty()) {
        QMessageBox::warning(this, "Empty Cart", "The cart is empty. Add items first.");
        return;
    }
    ensureOrderAndBillIds();
    Bill b = buildBill();
    QList<Product> prods;
    for (const CartItem &ci : m_cart) prods.append(ci.product);

    BillDialog dlg(b, prods, m_styleSheet, this);
    dlg.exec();
}

void OrderPage::printPdfBill()
{
    if (m_cart.isEmpty()) {
        QMessageBox::warning(this, "Empty Cart", "The cart is empty. Add items first.");
        return;
    }
    ensureOrderAndBillIds();
    Bill b = buildBill();
    Order o = buildOrder();

    QList<BillDetail> details;
    for (const CartItem &ci : m_cart) {
        BillDetail bd;
        bd.billId              = b.billId;
        bd.productAcronym      = ci.product.acronym;
        bd.unitPriceWithoutTax = ci.product.unitPrice;
        bd.productQuantity     = ci.quantity;
        bd.lineDiscount        = ci.product.discount * ci.quantity;
        details.append(bd);
    }

    BillPrintDialog dlg(b, o.paymentMode, o.paymentMerchant, o.customerContact, details, this);
    dlg.exec();
}

void OrderPage::showDescriptionForSelected()
{
    int row = m_cartTable->currentRow();
    if (row >= 0 && row < m_cart.size()) {
        ProductDescriptionDialog dlg(m_cart[row].product, m_styleSheet, this);
        dlg.exec();
    }
}
