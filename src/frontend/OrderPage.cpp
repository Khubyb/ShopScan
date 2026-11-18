// ============================================================
// OrderPage.cpp
// ============================================================

#include "OrderPage.h"

#include "BillDialog.h"
#include "BillRepository.h"
#include "CameraWidget.h"
#include "OrderRepository.h"
#include "ProductDescriptionDialog.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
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
OrderPage::OrderPage(ProductRepository *productRepo,
                     const QString     &dataDir,
                     QWidget           *parent)
    : QWidget(parent)
    , m_productRepo(productRepo)
    , m_dataDir(dataDir)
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

// ─────────────────────────────────────────────────────────────
//  UI Construction
// ─────────────────────────────────────────────────────────────
void OrderPage::buildUi()
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    // ── Top Stepper Navigation Bar ────────────────────────────
    QFrame *stepperFrame = new QFrame(this);
    stepperFrame->setObjectName("panel");
    stepperFrame->setStyleSheet(
        "QFrame#panel { background-color: #172133; border: 1px solid #26344d; border-radius: 10px; padding: 4px; }");
    QHBoxLayout *stepLay = new QHBoxLayout(stepperFrame);
    stepLay->setContentsMargins(6, 6, 6, 6);
    stepLay->setSpacing(6);

    const QStringList stepNames = {
        "1. Scan Products",
        "2. Product Specs",
        "3. Cart Review",
        "4. Customer Details",
        "5. Payment",
        "6. Bill Receipt"
    };

    for (int i = 0; i < stepNames.size(); ++i) {
        QPushButton *btn = new QPushButton(stepNames[i], stepperFrame);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setMinimumHeight(38);
        btn->setStyleSheet(
            "QPushButton { font-weight: 600; font-size: 12px; border-radius: 6px; padding: 0px 12px; }");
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

    // ── Left: Product Information Card (shown after scanning) ────────
    QWidget *leftCol = new QWidget;
    QVBoxLayout *leftLay = new QVBoxLayout(leftCol);
    leftLay->setContentsMargins(0, 0, 0, 0);
    leftLay->setSpacing(12);

    // Hidden barcode/qty inputs (still needed for functional logic)
    m_barcodeEdit = new QLineEdit;
    m_barcodeEdit->setPlaceholderText("6-digit Barcode (e.g. 100001)");
    m_barcodeEdit->setMaxLength(6);
    m_barcodeEdit->setObjectName("numberInput");
    m_barcodeEdit->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[0-9]{0,6}"), m_barcodeEdit));
    m_barcodeEdit->setVisible(false);

    m_qtyEdit = new QLineEdit("1");
    m_qtyEdit->setMaxLength(4);
    m_qtyEdit->setFixedWidth(90);
    m_qtyEdit->setObjectName("numberInput");
    m_qtyEdit->setPlaceholderText("Qty");
    m_qtyEdit->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[1-9][0-9]{0,3}"), m_qtyEdit));
    m_qtyEdit->setVisible(false);

    m_addItemBtn = new QPushButton("  Add Item");
    m_addItemBtn->setObjectName("primaryButton");
    m_addItemBtn->setMinimumHeight(44);
    m_addItemBtn->setCursor(Qt::PointingHandCursor);
    m_addItemBtn->setVisible(false);

    leftLay->addWidget(m_barcodeEdit);
    leftLay->addWidget(m_qtyEdit);
    leftLay->addWidget(m_addItemBtn);

    connect(m_addItemBtn, &QPushButton::clicked, this, &OrderPage::addItemToCart);
    connect(m_barcodeEdit, &QLineEdit::returnPressed, this, &OrderPage::addItemToCart);

    // Product Information Card – initially hidden (shown after scanning)
    m_lastScannedCard = new QFrame;
    m_lastScannedCard->setObjectName("panel");
    m_lastScannedCard->setStyleSheet(
        "QFrame#panel { background-color: #172133; border: 1px solid #26344d; border-radius: 12px; }");
    QVBoxLayout *scannedLay = new QVBoxLayout(m_lastScannedCard);
    scannedLay->setContentsMargins(18, 14, 18, 16);
    scannedLay->setSpacing(8);

    QLabel *cardTitle = new QLabel("Product Information");
    cardTitle->setObjectName("pageTitle");
    QFont tFont = cardTitle->font();
    tFont.setPointSize(15);
    tFont.setBold(true);
    cardTitle->setFont(tFont);
    scannedLay->addWidget(cardTitle);

    // Product Name (prominent display)
    m_scannedNameLbl = new QLabel("—");
    QFont fn = m_scannedNameLbl->font();
    fn.setPointSize(16);
    fn.setBold(true);
    m_scannedNameLbl->setFont(fn);
    m_scannedNameLbl->setStyleSheet("color: #38bdf8;");
    m_scannedNameLbl->setWordWrap(true);
    scannedLay->addWidget(m_scannedNameLbl);

    // Divider
    QFrame *cardDiv = new QFrame;
    cardDiv->setObjectName("divider");
    cardDiv->setFixedHeight(1);
    scannedLay->addWidget(cardDiv);

    // Grid displaying ALL information stored in Product.txt for this barcode item
    QGridLayout *infoGrid = new QGridLayout;
    infoGrid->setHorizontalSpacing(14);
    infoGrid->setVerticalSpacing(5);
    infoGrid->setContentsMargins(2, 4, 2, 4);

    auto addInfoRow = [infoGrid](int row, const QString &label, QLabel *&valLbl) {
        QLabel *lbl = new QLabel(label);
        lbl->setStyleSheet("color: #94a3b8; font-weight: 600; font-size: 12px;");
        valLbl = new QLabel("—");
        valLbl->setStyleSheet("color: #f1f5f9; font-weight: 500; font-size: 12px;");
        valLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
        infoGrid->addWidget(lbl, row, 0);
        infoGrid->addWidget(valLbl, row, 1);
    };

    addInfoRow(0, "Product ID:",        m_scannedIdLbl);
    addInfoRow(1, "Barcode:",           m_scannedBarcodeLbl);
    addInfoRow(2, "Acronym:",           m_scannedAcronymLbl);
    addInfoRow(3, "Unit Price:",        m_scannedPriceLbl);
    addInfoRow(4, "Tax Amount:",        m_scannedTaxLbl);
    addInfoRow(5, "Discount / Unit:",   m_scannedDiscountLbl);
    addInfoRow(6, "Measurement Unit:", m_scannedUnitLbl);
    addInfoRow(7, "Available Stock:",   m_scannedStockLbl);
    addInfoRow(8, "Barcode File Path:", m_scannedPathLbl);

    scannedLay->addLayout(infoGrid);

    // Blue Inspect Full Specification button
    m_inspectFromScanBtn = new QPushButton("  Inspect Full Specification  \u2192");
    m_inspectFromScanBtn->setMinimumHeight(40);
    m_inspectFromScanBtn->setCursor(Qt::PointingHandCursor);
    m_inspectFromScanBtn->setStyleSheet(
        "QPushButton { background-color: #2563eb; color: #ffffff; font-weight: 700; "
        "font-size: 13px; border-radius: 8px; padding: 8px 20px; border: none; } "
        "QPushButton:hover { background-color: #1d4ed8; } "
        "QPushButton:pressed { background-color: #1e40af; }");
    connect(m_inspectFromScanBtn, &QPushButton::clicked, this, [this] {
        if (m_hasScannedProduct) {
            goToStep(1);
            const auto &products = m_productRepo->all();
            for (int i = 0; i < products.size(); ++i) {
                if (products[i].barcode == m_lastScannedProduct.barcode) {
                    m_descProductCombo->setCurrentIndex(i);
                    break;
                }
            }
        } else {
            goToStep(1);
        }
    });
    scannedLay->addWidget(m_inspectFromScanBtn, 0, Qt::AlignLeft);

    // Initially hide the entire card (when not scanning then display empty)
    m_lastScannedCard->setVisible(false);

    leftLay->addWidget(m_lastScannedCard);
    leftLay->addStretch();

    // Next action (jumps over the specification step, so the target is named)
    QHBoxLayout *navRow = new QHBoxLayout;
    QPushButton *toCartBtn = new QPushButton("Next: Cart  \u2192");
    toCartBtn->setObjectName("primaryButton");
    toCartBtn->setMinimumHeight(44);
    toCartBtn->setCursor(Qt::PointingHandCursor);
    connect(toCartBtn, &QPushButton::clicked, this, [this] { goToStep(2); });
    navRow->addWidget(toCartBtn);
    leftLay->addLayout(navRow);

    mainRow->addWidget(leftCol, 3);

    // ── Right: Live Camera Widget ─────────────────────────────
    QWidget *rightCol = new QWidget;
    QVBoxLayout *rightLay = new QVBoxLayout(rightCol);
    rightLay->setContentsMargins(0, 0, 0, 0);
    rightLay->setSpacing(10);

    m_cameraWidget = new CameraWidget(rightCol);
    rightLay->addWidget(m_cameraWidget, 1);

    connect(m_cameraWidget, &CameraWidget::barcodeDetected,
            this, &OrderPage::onBarcodeScanned);
    connect(m_cameraWidget, &CameraWidget::cancelDetected,
            this, &OrderPage::removeLastScannedItem);
    connect(m_cameraWidget, &CameraWidget::cameraError,
            this, [this](const QString &msg) {
                emit statusMessage(msg, false);
            });

    mainRow->addWidget(rightCol, 3);
    return page;
}

// ─────────────────────────────────────────────────────────────
//  STEP 1 : PRODUCT DESCRIPTION (SPECIFICATIONS INSPECTOR)
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildDescriptionStep()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(14);

    QLabel *title = new QLabel("Product Description");
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    // Lookup row
    QFrame *searchFrame = new QFrame;
    searchFrame->setObjectName("panel");
    QHBoxLayout *searchLay = new QHBoxLayout(searchFrame);
    searchLay->setContentsMargins(14, 10, 14, 10);
    searchLay->setSpacing(10);

    QLabel *comboLbl = new QLabel("Select Product Specification:");
    comboLbl->setObjectName("pageSubtitle");
    searchLay->addWidget(comboLbl);

    m_descProductCombo = new QComboBox;
    m_descProductCombo->setMinimumHeight(38);
    searchLay->addWidget(m_descProductCombo, 1);
    lay->addWidget(searchFrame);

    connect(m_descProductCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &OrderPage::onProductSelectedInInspector);

    // Specifications Grid / Table
    m_descSpecsTable = new QTableWidget(10, 2, this);
    m_descSpecsTable->setHorizontalHeaderLabels({"Specification Field", "Specification Value"});
    m_descSpecsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_descSpecsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_descSpecsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_descSpecsTable->setAlternatingRowColors(true);
    m_descSpecsTable->verticalHeader()->setVisible(false);
    lay->addWidget(m_descSpecsTable, 1);

    // Bottom Navigation Row
    QHBoxLayout *navRow = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("\u2190 Back");
    backBtn->setObjectName("secondaryButton");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, [this] { goToStep(0); });

    QPushButton *toCartBtn = new QPushButton("Next  \u2192");
    toCartBtn->setObjectName("primaryButton");
    toCartBtn->setMinimumHeight(44);
    toCartBtn->setCursor(Qt::PointingHandCursor);
    connect(toCartBtn, &QPushButton::clicked, this, [this] { goToStep(2); });

    navRow->addWidget(backBtn);
    navRow->addStretch();
    navRow->addWidget(toCartBtn);
    lay->addLayout(navRow);

    return page;
}

void OrderPage::onProductSelectedInInspector(int comboIndex)
{
    if (comboIndex < 0 || comboIndex >= m_productRepo->count())
        return;
    const auto &products = m_productRepo->all();
    if (comboIndex < products.size())
        displayProductInInspector(products[comboIndex]);
}

void OrderPage::displayProductInInspector(const Product &p)
{
    const QStringList labels = {
        "1. Product ID",
        "2. Product Barcode",
        "3. Product Acronym (max 8 chars)",
        "4. Product Name",
        "5. Measurement Unit (count/weight)",
        "6. Unit Price (without tax)",
        "7. Tax Amount in PKR",
        "8. Discount per Unit",
        "9. Available Quantity in Stock",
        "10. Barcode Filename & Path"
    };

    const QStringList values = {
        QString::number(p.productId),
        p.barcode,
        p.acronym,
        p.name,
        p.unit,
        QString("PKR %1").arg(p.unitPrice, 0, 'f', 2),
        QString("PKR %1").arg(p.tax, 0, 'f', 2),
        QString("PKR %1").arg(p.discount, 0, 'f', 2),
        QString("%1 %2").arg(p.availableQty).arg(p.unit == "weight" ? "kg" : "units"),
        p.barcodeFilePath
    };

    for (int i = 0; i < 10; ++i) {
        QTableWidgetItem *itemL = new QTableWidgetItem(labels[i]);
        itemL->setFont(QFont("Segoe UI", 10, QFont::Bold));
        m_descSpecsTable->setItem(i, 0, itemL);

        QTableWidgetItem *itemV = new QTableWidgetItem(values[i]);
        itemV->setFont(QFont("Segoe UI", 10));
        m_descSpecsTable->setItem(i, 1, itemV);
    }
}

// ─────────────────────────────────────────────────────────────
//  STEP 2 : CART & ORDER MANAGEMENT
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildCartStep()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(12);

    QHBoxLayout *headRow = new QHBoxLayout;
    QVBoxLayout *headText = new QVBoxLayout;
    QLabel *title = new QLabel("Cart & Order Management");
    title->setObjectName("pageTitle");
    headText->addWidget(title);

    headRow->addLayout(headText);

    headRow->addStretch();
    m_cartItemsCountLbl = new QLabel("Total Items: 0");
    m_cartItemsCountLbl->setObjectName("sectionTitle");
    headRow->addWidget(m_cartItemsCountLbl);
    lay->addLayout(headRow);

    // Cart Table
    m_cartTable = new QTableWidget(0, 8, this);
    m_cartTable->setHorizontalHeaderLabels({
        "#", "Barcode", "Acronym", "Product Name", "Unit Price", "Discount/u", "Qty", "Line Total"
    });
    m_cartTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_cartTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_cartTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_cartTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_cartTable->setAlternatingRowColors(true);
    m_cartTable->verticalHeader()->setVisible(false);
    lay->addWidget(m_cartTable, 1);

    // Controls Row: Modify Cart
    QHBoxLayout *ctrlRow = new QHBoxLayout;
    ctrlRow->setSpacing(8);

    m_increaseQtyBtn = new QPushButton("  + Qty");
    m_increaseQtyBtn->setObjectName("secondaryButton");
    m_increaseQtyBtn->setMinimumHeight(40);
    m_increaseQtyBtn->setCursor(Qt::PointingHandCursor);
    connect(m_increaseQtyBtn, &QPushButton::clicked, this, &OrderPage::increaseSelectedItemQty);

    m_decreaseQtyBtn = new QPushButton("  - Qty");
    m_decreaseQtyBtn->setObjectName("secondaryButton");
    m_decreaseQtyBtn->setMinimumHeight(40);
    m_decreaseQtyBtn->setCursor(Qt::PointingHandCursor);
    connect(m_decreaseQtyBtn, &QPushButton::clicked, this, &OrderPage::decreaseSelectedItemQty);

    m_cartInspectBtn = new QPushButton("  View Description");
    m_cartInspectBtn->setObjectName("secondaryButton");
    m_cartInspectBtn->setMinimumHeight(40);
    m_cartInspectBtn->setCursor(Qt::PointingHandCursor);
    connect(m_cartInspectBtn, &QPushButton::clicked, this, &OrderPage::showDescriptionForSelected);

    m_clearBtn = new QPushButton("  Clear Order");
    m_clearBtn->setObjectName("dangerButton");
    m_clearBtn->setMinimumHeight(40);
    m_clearBtn->setCursor(Qt::PointingHandCursor);
    connect(m_clearBtn, &QPushButton::clicked, this, &OrderPage::clearCart);

    ctrlRow->addWidget(m_increaseQtyBtn);
    ctrlRow->addWidget(m_decreaseQtyBtn);
    ctrlRow->addWidget(m_cartInspectBtn);
    ctrlRow->addStretch();
    ctrlRow->addWidget(m_clearBtn);
    lay->addLayout(ctrlRow);

    // Financial Totals Summary Panel
    QFrame *totFrame = new QFrame;
    totFrame->setObjectName("panel");
    QGridLayout *g = new QGridLayout(totFrame);
    g->setContentsMargins(18, 12, 18, 12);
    g->setHorizontalSpacing(24);
    g->setVerticalSpacing(6);

    auto makeTotLbl = [](const QString &txt) {
        QLabel *l = new QLabel(txt);
        l->setObjectName("pageSubtitle");
        return l;
    };

    m_cartSubtotalLbl = new QLabel("PKR 0.00");
    m_cartSubtotalLbl->setObjectName("sectionTitle");

    m_cartDiscountLbl = new QLabel("PKR 0.00");
    m_cartDiscountLbl->setObjectName("sectionTitle");

    m_cartTaxLbl = new QLabel("PKR 0.00");
    m_cartTaxLbl->setObjectName("sectionTitle");

    m_cartTotalPayableLbl = new QLabel("PKR 0.00");
    m_cartTotalPayableLbl->setObjectName("sectionTitle");
    QFont tf = m_cartTotalPayableLbl->font();
    tf.setPointSize(16);
    tf.setBold(true);
    m_cartTotalPayableLbl->setFont(tf);
    m_cartTotalPayableLbl->setStyleSheet("color: #38bdf8;");

    g->addWidget(makeTotLbl("Subtotal (without tax):"), 0, 0);
    g->addWidget(m_cartSubtotalLbl, 0, 1);
    g->addWidget(makeTotLbl("Total Tax:"), 0, 2);
    g->addWidget(m_cartTaxLbl, 0, 3);

    g->addWidget(makeTotLbl("Total Discount:"), 1, 0);
    g->addWidget(m_cartDiscountLbl, 1, 1);
    g->addWidget(makeTotLbl("NET TOTAL PAYABLE:"), 1, 2);
    g->addWidget(m_cartTotalPayableLbl, 1, 3);

    lay->addWidget(totFrame);

    // Bottom Navigation
    QHBoxLayout *navRow = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("\u2190 Back: Scanning");
    backBtn->setObjectName("secondaryButton");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, [this] { goToStep(0); });

    QPushButton *nextBtn = new QPushButton("Next  \u2192");
    nextBtn->setObjectName("primaryButton");
    nextBtn->setMinimumHeight(44);
    nextBtn->setCursor(Qt::PointingHandCursor);
    connect(nextBtn, &QPushButton::clicked, this, [this] {
        if (m_cart.isEmpty()) {
            QMessageBox::warning(this, "Empty Cart", "Please add at least one product to the order first.");
            return;
        }
        goToStep(3);
    });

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
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(16);

    QLabel *title = new QLabel("Customer Information");
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QFrame *formFrame = new QFrame;
    formFrame->setObjectName("panel");
    QFormLayout *form = new QFormLayout(formFrame);
    form->setContentsMargins(36, 34, 36, 34);
    form->setSpacing(24);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_customerNameEdit = new QLineEdit;
    m_customerNameEdit->setPlaceholderText("Enter customer name");
    m_customerNameEdit->setObjectName("compactInput");
    m_customerNameEdit->setStyleSheet("font-size: 16px; padding: 10px 14px;");
    m_customerNameEdit->setMinimumHeight(72);
    m_customerNameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    m_customerContactEdit = new QLineEdit;
    m_customerContactEdit->setPlaceholderText("Enter phone number (optional)");
    m_customerContactEdit->setObjectName("compactInput");
    m_customerContactEdit->setStyleSheet("font-size: 16px; padding: 10px 14px;");
    m_customerContactEdit->setMinimumHeight(72);
    m_customerContactEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_customerContactEdit->setMaxLength(11);
    m_customerContactEdit->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[0-9]{0,11}"), m_customerContactEdit));

    m_previewOrderIdLbl = new QLabel("—");
    m_previewOrderIdLbl->setObjectName("sectionTitle");

    m_previewOrderDateLbl = new QLabel("—");
    m_previewOrderDateLbl->setObjectName("pageSubtitle");

    QLabel *l1 = new QLabel("Customer Name *:");
    l1->setObjectName("sectionTitle");
    QLabel *l2 = new QLabel("Phone Number (optional):");
    l2->setObjectName("pageSubtitle");
    QLabel *l4 = new QLabel("8-digit Order ID:");
    l4->setObjectName("pageSubtitle");
    QLabel *l5 = new QLabel("Order Date & Time:");
    l5->setObjectName("pageSubtitle");

    form->addRow(l1, m_customerNameEdit);
    form->addRow(l2, m_customerContactEdit);
    form->addRow(l4, m_previewOrderIdLbl);
    form->addRow(l5, m_previewOrderDateLbl);

    lay->addWidget(formFrame);

    // Keep the customer form spacious without displaying the extra guide panel.
    lay->addStretch();

    // Navigation
    QHBoxLayout *navRow = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("\u2190 Back");
    backBtn->setObjectName("secondaryButton");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, [this] { goToStep(2); });

    QPushButton *nextBtn = new QPushButton("Next  \u2192");
    nextBtn->setObjectName("primaryButton");
    nextBtn->setMinimumHeight(44);
    nextBtn->setCursor(Qt::PointingHandCursor);
    connect(nextBtn, &QPushButton::clicked, this, [this] {
        if (!validateCustomerName())
            return;
        goToStep(4);
    });

    navRow->addWidget(backBtn);
    navRow->addStretch();
    navRow->addWidget(nextBtn);
    lay->addLayout(navRow);

    return page;
}

bool OrderPage::validateCustomerName(bool goToCustomerStep)
{
    const QString raw = m_customerNameEdit->text();

    QString error;
    if (raw.isEmpty())
        error = "Customer name is required.";
    else if (raw.trimmed().isEmpty())
        error = "Customer name cannot contain only spaces.";
    else if (!Order::isValidCustomerName(raw))
        error = "Customer name can contain only letters and spaces.\n"
                "Numbers and special symbols are not allowed.";

    const QString phone = m_customerContactEdit->text().trimmed();
    if (error.isEmpty() && !phone.isEmpty() &&
        (phone.length() != 11 || !QRegularExpression("^[0-9]{11}$").match(phone).hasMatch()))
        error = "Phone number must contain exactly 11 digits, or leave it empty.";

    if (error.isEmpty())
        return true;

    if (goToCustomerStep)
        goToStep(3);
    QMessageBox::warning(this, "Invalid Customer Name", error);
    m_customerNameEdit->setFocus();
    return false;
}

// ─────────────────────────────────────────────────────────────
//  STEP 4 : PAYMENT PROCESSING
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildPaymentStep()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(16);

    QLabel *title = new QLabel("Payment Processing");
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    // Total Due Banner
    QFrame *dueBanner = new QFrame;
    dueBanner->setObjectName("panel");
    QVBoxLayout *dueLay = new QVBoxLayout(dueBanner);
    dueLay->setContentsMargins(18, 14, 18, 14);

    QLabel *dueTitle = new QLabel("TOTAL AMOUNT PAYABLE");
    dueTitle->setObjectName("pageSubtitle");
    dueLay->addWidget(dueTitle);

    m_payAmountDueLbl = new QLabel("PKR 0.00");
    m_payAmountDueLbl->setObjectName("bigNumber");
    m_payAmountDueLbl->setAlignment(Qt::AlignCenter);
    dueLay->addWidget(m_payAmountDueLbl);
    lay->addWidget(dueBanner);

    // Payment Form
    QFrame *payFrame = new QFrame;
    payFrame->setObjectName("panel");
    QFormLayout *form = new QFormLayout(payFrame);
    form->setContentsMargins(20, 20, 20, 20);
    form->setSpacing(14);

    m_paymentModeCombo = new QComboBox;
    m_paymentModeCombo->addItems({"cash", "card", "wallet"});
    m_paymentModeCombo->setMinimumHeight(40);

    m_merchantCombo = new QComboBox;
    m_merchantCombo->setMinimumHeight(40);

    m_customMerchantEdit = new QLineEdit;
    m_customMerchantEdit->setPlaceholderText("Enter custom merchant name");
    m_customMerchantEdit->setMinimumHeight(40);
    m_customMerchantEdit->setVisible(false);

    m_amountTenderedEdit = new QLineEdit;
    m_amountTenderedEdit->setPlaceholderText("Enter amount paid by customer");
    m_amountTenderedEdit->setMinimumHeight(40);
    m_amountTenderedEdit->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[0-9]*\\.?[0-9]{0,2}"), m_amountTenderedEdit));

    m_changeReturnLbl = new QLabel("Change to Return: PKR 0.00");
    m_changeReturnLbl->setObjectName("sectionTitle");
    m_changeReturnLbl->setStyleSheet("color: #10b981; font-weight: bold;");

    m_orderStatusCombo = new QComboBox;
    m_orderStatusCombo->addItems({"paid", "in-progress", "on-hold", "archived"});
    m_orderStatusCombo->setMinimumHeight(40);

    QLabel *m1 = new QLabel("Payment Mode *:");
    m1->setObjectName("sectionTitle");
    QLabel *m2 = new QLabel("Payment Merchant *:");
    m2->setObjectName("sectionTitle");
    QLabel *m3 = new QLabel("Cash Tendered (optional):");
    m3->setObjectName("pageSubtitle");
    QLabel *m4 = new QLabel("Change Calculation:");
    m4->setObjectName("pageSubtitle");
    QLabel *m5 = new QLabel("Order Status *:");
    m5->setObjectName("sectionTitle");

    form->addRow(m1, m_paymentModeCombo);
    form->addRow(m2, m_merchantCombo);
    form->addRow("", m_customMerchantEdit);
    form->addRow(m3, m_amountTenderedEdit);
    form->addRow(m4, m_changeReturnLbl);
    form->addRow(m5, m_orderStatusCombo);

    lay->addWidget(payFrame);
    lay->addStretch();

    connect(m_paymentModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &OrderPage::onPaymentModeChanged);
    connect(m_amountTenderedEdit, &QLineEdit::textChanged,
            this, &OrderPage::onAmountTenderedChanged);

    onPaymentModeChanged(0); // Initialize as cash

    // Navigation
    QHBoxLayout *navRow = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("\u2190 Back");
    backBtn->setObjectName("secondaryButton");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, [this] { goToStep(3); });

    QPushButton *nextBtn = new QPushButton("Next  \u2192");
    nextBtn->setObjectName("primaryButton");
    nextBtn->setMinimumHeight(44);
    nextBtn->setCursor(Qt::PointingHandCursor);
    connect(nextBtn, &QPushButton::clicked, this, [this] {
        if (!validateCashPayment(true))
            return;
        goToStep(5);
    });

    navRow->addWidget(backBtn);
    navRow->addStretch();
    navRow->addWidget(nextBtn);
    lay->addLayout(navRow);

    return page;
}

void OrderPage::onPaymentModeChanged(int modeIndex)
{
    m_merchantCombo->clear();
    const QString mode = m_paymentModeCombo->currentText();

    if (mode == "cash") {
        m_merchantCombo->addItem("-");
        m_merchantCombo->setEnabled(false);
        m_customMerchantEdit->setVisible(false);
        m_amountTenderedEdit->setEnabled(true);
    } else if (mode == "card") {
        m_merchantCombo->setEnabled(true);
        m_merchantCombo->addItems({"Visa", "Mastercard", "ABL", "HBL", "Meezan Bank", "Bank Alfalah", "Standard Chartered", "Other"});
        m_customMerchantEdit->setVisible(false);
        m_amountTenderedEdit->setEnabled(false);
    } else if (mode == "wallet") {
        m_merchantCombo->setEnabled(true);
        m_merchantCombo->addItems({"JazzCash", "EasyPaisa", "SadaPay", "NayaPay", "UPaisa", "Other"});
        m_customMerchantEdit->setVisible(false);
        m_amountTenderedEdit->setEnabled(false);
    }
}

void OrderPage::onAmountTenderedChanged(const QString &text)
{
    bool ok = false;
    double given = text.toDouble(&ok);
    Bill b = buildBill();
    if (text.trimmed().isEmpty()) {
        m_changeReturnLbl->setText("Change to Return: PKR 0.00");
        m_changeReturnLbl->setStyleSheet("color: #10b981; font-weight: bold;");
    } else if (ok && given >= b.totalPayable) {
        const double change = given - b.totalPayable;
        m_changeReturnLbl->setText(QString("Change to Return: PKR %1").arg(change, 0, 'f', 2));
        m_changeReturnLbl->setStyleSheet("color: #10b981; font-weight: bold;");
    } else if (ok) {
        const double remaining = b.totalPayable - given;
        m_changeReturnLbl->setText(QString("Amount Remaining: PKR %1").arg(remaining, 0, 'f', 2));
        m_changeReturnLbl->setStyleSheet("color: #ef4444; font-weight: bold;");
    } else {
        m_changeReturnLbl->setText("Enter a valid cash amount.");
        m_changeReturnLbl->setStyleSheet("color: #ef4444; font-weight: bold;");
    }
}

bool OrderPage::validateCashPayment(bool showMessage)
{
    if (m_paymentModeCombo->currentText() != "cash" ||
        m_amountTenderedEdit->text().trimmed().isEmpty())
        return true;

    bool ok = false;
    const double given = m_amountTenderedEdit->text().toDouble(&ok);
    const double total = buildBill().totalPayable;

    if (ok && given >= 0.0 && given >= total)
        return true;

    if (showMessage) {
        QMessageBox::warning(this, "Insufficient Cash",
            QString("Cash received must be at least PKR %1.").arg(total, 0, 'f', 2));
        m_amountTenderedEdit->setFocus();
    }
    return false;
}

// ─────────────────────────────────────────────────────────────
//  STEP 5 : BILL PREVIEW & RECEIPT GENERATION
// ─────────────────────────────────────────────────────────────
QWidget *OrderPage::buildBillStep()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(12);

    QHBoxLayout *topRow = new QHBoxLayout;
    QVBoxLayout *tLay = new QVBoxLayout;
    QLabel *title = new QLabel("Bill Review");
    title->setObjectName("pageTitle");
    tLay->addWidget(title);
    topRow->addLayout(tLay);

    topRow->addStretch();
    m_billStatusBadge = new QLabel("PENDING CONFIRMATION");
    m_billStatusBadge->setObjectName("status");
    topRow->addWidget(m_billStatusBadge);
    lay->addLayout(topRow);

    // Receipt Browser Display
    m_billReceiptBrowser = new QTextBrowser(this);
    m_billReceiptBrowser->setOpenExternalLinks(false);
    m_billReceiptBrowser->setStyleSheet(
        "QTextBrowser { background-color: #111827; border: 1px solid #1e293b; border-radius: 10px; padding: 14px; font-family: 'Segoe UI', sans-serif; }");
    lay->addWidget(m_billReceiptBrowser, 1);

    // Actions & Navigation
    QHBoxLayout *actRow = new QHBoxLayout;
    actRow->setSpacing(10);

    QPushButton *backBtn = new QPushButton("\u2190 Back");
    backBtn->setObjectName("secondaryButton");
    backBtn->setMinimumHeight(44);
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, [this] { goToStep(4); });

    QPushButton *dialogBtn = new QPushButton("View In Modal Receipt Dialog");
    dialogBtn->setObjectName("secondaryButton");
    dialogBtn->setMinimumHeight(44);
    dialogBtn->setCursor(Qt::PointingHandCursor);
    connect(dialogBtn, &QPushButton::clicked, this, &OrderPage::generateBill);

    m_completeOrderBtn = new QPushButton("Confirm Order");
    m_completeOrderBtn->setObjectName("primaryButton");
    m_completeOrderBtn->setMinimumHeight(44);
    m_completeOrderBtn->setCursor(Qt::PointingHandCursor);
    connect(m_completeOrderBtn, &QPushButton::clicked, this, &OrderPage::completeAndSaveOrder);

    m_newOrderBtn = new QPushButton("+ Start New Order");
    m_newOrderBtn->setObjectName("secondaryButton");
    m_newOrderBtn->setMinimumHeight(44);
    m_newOrderBtn->setCursor(Qt::PointingHandCursor);
    m_newOrderBtn->setEnabled(false);
    connect(m_newOrderBtn, &QPushButton::clicked, this, &OrderPage::resetNewOrder);

    actRow->addWidget(backBtn);
    actRow->addWidget(dialogBtn);
    actRow->addStretch();
    actRow->addWidget(m_newOrderBtn);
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

    // Leaving step 0 (scanning): stop camera to free resources
    if (m_currentStep == 0 && index != 0) {
        stopCamera();
    }

    m_currentStep = index;
    m_stack->setCurrentIndex(index);
    updateStepIndicator();

    if (index == 1) {
        // Refresh product combo in specs inspector
        if (m_productRepo->count() == 0)
            m_productRepo->load();
        m_descProductCombo->blockSignals(true);
        m_descProductCombo->clear();
        for (const Product &p : m_productRepo->all()) {
            m_descProductCombo->addItem(QString("%1 — %2 (Barcode: %3)")
                                            .arg(p.acronym).arg(p.name).arg(p.barcode));
        }
        m_descProductCombo->blockSignals(false);

        // If a product was scanned, pre-select it; otherwise show the first
        if (m_hasScannedProduct) {
            const auto &products = m_productRepo->all();
            bool found = false;
            for (int i = 0; i < products.size(); ++i) {
                if (products[i].barcode == m_lastScannedProduct.barcode) {
                    m_descProductCombo->setCurrentIndex(i);
                    displayProductInInspector(products[i]);
                    found = true;
                    break;
                }
            }
            if (!found && m_productRepo->count() > 0)
                displayProductInInspector(m_productRepo->all().first());
        } else if (m_productRepo->count() > 0) {
            displayProductInInspector(m_productRepo->all().first());
        }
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
                "QPushButton { background-color: #2463b5; color: #ffffff; font-weight: 700; "
                "font-size: 12px; border-radius: 6px; padding: 0px 14px; border: 1px solid #60a5fa; }");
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
    m_barcodeEdit->setText(barcode);
    emit statusMessage("Barcode scanned: " + barcode, true);
    validateAndAddByBarcode(barcode);
}

void OrderPage::addItemToCart()
{
    const QString barcode = m_barcodeEdit->text().trimmed();
    if (barcode.isEmpty()) {
        emit statusMessage("Please enter or scan a barcode first.", false);
        return;
    }
    validateAndAddByBarcode(barcode);
}

void OrderPage::validateAndAddByBarcode(const QString &barcode)
{
    // If the previous order was already finalized/saved, start a fresh order automatically
    if (m_orderAlreadySaved) {
        resetNewOrder();
    }

    if (m_productRepo->count() == 0)
        m_productRepo->load();

    const auto optProduct = m_productRepo->findByBarcode(barcode);
    if (!optProduct.has_value()) {
        emit statusMessage("Product not found for barcode: " + barcode, false);
        QMessageBox::warning(this, "Product Not Found",
            "No product matches barcode \"" + barcode + "\".\nCheck Product.txt or try another barcode.");
        return;
    }

    bool ok = false;
    int qty = m_qtyEdit->text().toInt(&ok);
    if (!ok || qty < 1) {
        emit statusMessage("Quantity must be at least 1.", false);
        QMessageBox::warning(this, "Invalid Quantity", "Please enter a valid quantity (minimum 1).");
        m_qtyEdit->setFocus();
        return;
    }

    const Product &product = optProduct.value();

    // Check available stock
    int alreadyInCart = 0;
    for (const CartItem &ci : m_cart) {
        if (ci.product.barcode == barcode)
            alreadyInCart += ci.quantity;
    }

    if (qty + alreadyInCart > product.availableQty) {
        const int remaining = product.availableQty - alreadyInCart;
        const QString msg =
            QString("Not enough stock for \"%1\".\nAvailable: %2 | In Cart: %3 | Maximum you can add: %4")
            .arg(product.name).arg(product.availableQty).arg(alreadyInCart).arg(remaining > 0 ? remaining : 0);
        emit statusMessage("Insufficient stock for " + product.name, false);
        QMessageBox::warning(this, "Insufficient Stock", msg);
        return;
    }

    addProductToCart(product, qty);
    updateLastScannedCard(product, qty);
    m_barcodeEdit->clear();
    m_qtyEdit->setText("1");
    m_barcodeEdit->setFocus();
}

void OrderPage::updateLastScannedCard(const Product &product, int qty)
{
    // Store the last scanned product so the Inspect button can pre-select it
    m_lastScannedProduct = product;
    m_hasScannedProduct = true;

    // Display ALL information stored in Product.txt for this barcode item
    m_scannedNameLbl->setText(product.name);
    m_scannedIdLbl->setText(QString::number(product.productId));
    m_scannedBarcodeLbl->setText(product.barcode);
    m_scannedAcronymLbl->setText(product.acronym);
    m_scannedPriceLbl->setText(QString("PKR %1").arg(product.unitPrice, 0, 'f', 2));
    m_scannedTaxLbl->setText(QString("PKR %1").arg(product.tax, 0, 'f', 2));
    m_scannedDiscountLbl->setText(QString("PKR %1").arg(product.discount, 0, 'f', 2));
    m_scannedUnitLbl->setText(product.unit);
    m_scannedStockLbl->setText(QString("%1 %2").arg(product.availableQty).arg(product.unit == "weight" ? "kg" : "units"));
    m_scannedPathLbl->setText(product.barcodeFilePath);

    // Make the product information card visible
    m_lastScannedCard->setVisible(true);
}

void OrderPage::clearScannedProductCard()
{
    m_hasScannedProduct = false;
    m_lastScannedProduct = Product();
    m_lastScannedCard->setVisible(false);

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
}

void OrderPage::removeLastScannedItem()
{
    if (!m_hasScannedProduct)
        return;

    const QString barcode = m_lastScannedProduct.barcode;
    const QString name    = m_lastScannedProduct.name;

    // Remove this product from the cart
    for (int i = 0; i < m_cart.size(); ++i) {
        if (m_cart[i].product.barcode == barcode) {
            m_cart.removeAt(i);
            break;
        }
    }

    clearScannedProductCard();

    if (m_cameraWidget)
        m_cameraWidget->resetView();

    refreshCartTable();
    emit statusMessage("Removed \"" + name + "\" from order.", true);
}

void OrderPage::addProductToCart(const Product &product, int qty)
{
    for (CartItem &ci : m_cart) {
        if (ci.product.barcode == product.barcode) {
            ci.quantity += qty;
            refreshCartTable();
            emit statusMessage(QString("Updated \"%1\" quantity to %2.").arg(product.name).arg(ci.quantity), true);
            return;
        }
    }

    CartItem newItem;
    newItem.product  = product;
    newItem.quantity = qty;
    m_cart.append(newItem);
    refreshCartTable();
    emit statusMessage(QString("Added \"%1\" × %2 to cart.").arg(product.name).arg(qty), true);
}

void OrderPage::refreshCartTable()
{
    m_cartTable->setRowCount(0);
    double totalGross = 0.0;
    double totalDiscount = 0.0;
    double totalTax = 0.0;
    int totalItemsCount = 0;

    for (int i = 0; i < m_cart.size(); ++i) {
        const CartItem &ci = m_cart[i];
        const double lineNet = ci.quantity * (ci.product.unitPrice - ci.product.discount);
        const double lineTax = ci.quantity * ci.product.tax;
        const double lineTotal = lineNet + lineTax;

        totalGross    += ci.quantity * ci.product.unitPrice;
        totalDiscount += ci.quantity * ci.product.discount;
        totalTax      += lineTax;
        totalItemsCount += ci.quantity;

        const int row = m_cartTable->rowCount();
        m_cartTable->insertRow(row);

        auto setCell = [&](int col, const QString &text, Qt::AlignmentFlag align = Qt::AlignCenter) {
            QTableWidgetItem *item = new QTableWidgetItem(text);
            item->setTextAlignment(align);
            m_cartTable->setItem(row, col, item);
        };

        setCell(0, QString::number(i + 1));
        setCell(1, ci.product.barcode);
        setCell(2, ci.product.acronym);
        setCell(3, ci.product.name, Qt::AlignLeft);
        setCell(4, QString("PKR %1").arg(ci.product.unitPrice, 0, 'f', 2));
        setCell(5, QString("PKR %1").arg(ci.product.discount, 0, 'f', 2));
        setCell(6, QString::number(ci.quantity));
        setCell(7, QString("PKR %1").arg(lineTotal, 0, 'f', 2));
    }

    const double totalPayable = totalGross - totalDiscount + totalTax;

    m_cartItemsCountLbl->setText(QString("Total Items: %1").arg(totalItemsCount));
    m_cartSubtotalLbl->setText(QString("PKR %1").arg(totalGross, 0, 'f', 2));
    m_cartDiscountLbl->setText(QString("PKR %1").arg(totalDiscount, 0, 'f', 2));
    m_cartTaxLbl->setText(QString("PKR %1").arg(totalTax, 0, 'f', 2));
    m_cartTotalPayableLbl->setText(QString("PKR %1").arg(totalPayable, 0, 'f', 2));

    // Automatically select the active scanned item, or keep row selection, or select row 0
    if (m_cartTable->rowCount() > 0) {
        int selectRow = -1;
        if (m_hasScannedProduct) {
            for (int i = 0; i < m_cart.size(); ++i) {
                if (m_cart[i].product.barcode == m_lastScannedProduct.barcode) {
                    selectRow = i;
                    break;
                }
            }
        }
        if (selectRow < 0)
            selectRow = 0;

        m_cartTable->selectRow(selectRow);
        m_cartTable->setCurrentCell(selectRow, 0);
    }
}

void OrderPage::increaseSelectedItemQty()
{
    int row = m_cartTable->currentRow();
    if (row < 0 || row >= m_cart.size()) {
        if (m_hasScannedProduct) {
            for (int i = 0; i < m_cart.size(); ++i) {
                if (m_cart[i].product.barcode == m_lastScannedProduct.barcode) {
                    row = i;
                    break;
                }
            }
        }
        if ((row < 0 || row >= m_cart.size()) && !m_cart.isEmpty())
            row = 0;
    }

    if (row < 0 || row >= m_cart.size()) {
        emit statusMessage("Cart is empty. Scan a barcode to add an item.", false);
        return;
    }

    CartItem &ci = m_cart[row];
    if (ci.quantity + 1 > ci.product.availableQty) {
        QMessageBox::warning(this, "Stock Limit",
            QString("Cannot increase quantity. Maximum available stock for \"%1\" is %2.")
                .arg(ci.product.name).arg(ci.product.availableQty));
        return;
    }

    ci.quantity += 1;
    refreshCartTable();
    m_cartTable->selectRow(row);
}

void OrderPage::decreaseSelectedItemQty()
{
    int row = m_cartTable->currentRow();
    if (row < 0 || row >= m_cart.size()) {
        if (m_hasScannedProduct) {
            for (int i = 0; i < m_cart.size(); ++i) {
                if (m_cart[i].product.barcode == m_lastScannedProduct.barcode) {
                    row = i;
                    break;
                }
            }
        }
        if ((row < 0 || row >= m_cart.size()) && !m_cart.isEmpty())
            row = 0;
    }

    if (row < 0 || row >= m_cart.size()) {
        emit statusMessage("Cart is empty.", false);
        return;
    }

    CartItem &ci = m_cart[row];
    if (ci.quantity <= 1) {
        // The minimum quantity is 1; an item is never removed by "- Qty".
        emit statusMessage("Quantity cannot be less than 1.", false);
        return;
    }

    ci.quantity -= 1;
    refreshCartTable();
    m_cartTable->selectRow(row);
}

void OrderPage::clearCart()
{
    if (!m_cart.isEmpty()) {
        const auto reply = QMessageBox::question(
            this, "Clear Order", "Are you sure you want to clear the entire order?",
            QMessageBox::Yes | QMessageBox::No);
        if (reply != QMessageBox::Yes)
            return;
    }

    // Remove every item, the scanned-product card and the camera picture.
    m_cart.clear();
    m_currentOrderId.clear();
    m_currentBillId.clear();
    m_barcodeEdit->clear();
    m_qtyEdit->setText("1");
    clearScannedProductCard();
    if (m_cameraWidget)
        m_cameraWidget->resetView();

    refreshCartTable();
    emit statusMessage("Order cleared.", true);
}

void OrderPage::showDescriptionForSelected()
{
    int row = m_cartTable->currentRow();
    if (row < 0 || row >= m_cart.size()) {
        if (m_hasScannedProduct) {
            for (int i = 0; i < m_cart.size(); ++i) {
                if (m_cart[i].product.barcode == m_lastScannedProduct.barcode) {
                    row = i;
                    break;
                }
            }
        }
        if ((row < 0 || row >= m_cart.size()) && !m_cart.isEmpty())
            row = 0;
    }

    if (row >= 0 && row < m_cart.size()) {
        ProductDescriptionDialog dlg(m_cart[row].product, m_styleSheet, this);
        dlg.exec();
        return;
    }

    if (m_hasScannedProduct) {
        ProductDescriptionDialog dlg(m_lastScannedProduct, m_styleSheet, this);
        dlg.exec();
        return;
    }

    const QString barcode = m_barcodeEdit->text().trimmed();
    if (!barcode.isEmpty()) {
        const auto opt = m_productRepo->findByBarcode(barcode);
        if (opt.has_value()) {
            ProductDescriptionDialog dlg(opt.value(), m_styleSheet, this);
            dlg.exec();
            return;
        }
    }

    if (m_productRepo->count() > 0) {
        ProductDescriptionDialog dlg(m_productRepo->all().first(), m_styleSheet, this);
        dlg.exec();
        return;
    }

    QMessageBox::information(this, "Description", "No product available to view description.");
}

void OrderPage::refreshTotals()
{
    Bill b = buildBill();
    m_payAmountDueLbl->setText(QString("PKR %1").arg(b.totalPayable, 0, 'f', 2));
    onAmountTenderedChanged(m_amountTenderedEdit->text());
}

void OrderPage::ensureOrderAndBillIds()
{
    const QDateTime now = QDateTime::currentDateTime();
    if (m_currentOrderId.isEmpty())
        m_currentOrderId = Order::generateId(now.date().day());
    if (m_currentBillId.isEmpty())
        m_currentBillId = Bill::generateId();

    if (m_previewOrderIdLbl)
        m_previewOrderIdLbl->setText(m_currentOrderId);
    if (m_previewOrderDateLbl)
        m_previewOrderDateLbl->setText(now.toString("yyyy-MM-dd HH:mm:ss"));
}

// ─────────────────────────────────────────────────────────────
//  BILL & ORDER CREATION & RECEIPT PREVIEW
// ─────────────────────────────────────────────────────────────
Bill OrderPage::buildBill() const
{
    const QDateTime now = QDateTime::currentDateTime();
    Bill bill;
    bill.billId = m_currentBillId.isEmpty() ? Bill::generateId() : m_currentBillId;
    QString name = m_customerNameEdit->text().trimmed();
    if (name.isEmpty())
        name = "Customer";
    bill.customerName = name;
    bill.orderId = m_currentOrderId.isEmpty() ? Order::generateId(now.date().day()) : m_currentOrderId;
    bill.paymentStatus = m_orderStatusCombo->currentText();

    QList<double> taxList;
    for (const CartItem &ci : m_cart) {
        BillItem bi;
        bi.acronym   = ci.product.acronym;
        bi.unitPrice = ci.product.unitPrice;
        bi.discount  = ci.product.discount;
        bi.quantity  = ci.quantity;
        bi.lineTotal = ci.quantity * (ci.product.unitPrice - ci.product.discount);
        bill.items.append(bi);
        taxList.append(ci.product.tax);
    }

    bill.recalculate(taxList);
    return bill;
}

Order OrderPage::buildOrder() const
{
    const QDateTime now = QDateTime::currentDateTime();
    Order o;
    o.orderId         = m_currentOrderId.isEmpty() ? Order::generateId(now.date().day()) : m_currentOrderId;
    o.orderDate       = now.date().toString("yyyy-MM-dd");
    o.orderTime       = now.time().toString("HH:mm:ss");
    QString name      = m_customerNameEdit->text().trimmed();
    if (name.isEmpty())
        name = "Customer";
    o.customerName    = name;
    o.customerContact = m_customerContactEdit->text().trimmed().isEmpty() ? "-" : m_customerContactEdit->text().trimmed();
    o.status          = m_orderStatusCombo->currentText();
    o.paymentMode     = m_paymentModeCombo->currentText();

    if (o.paymentMode == "cash") {
        o.paymentMerchant = "-";
    } else {
        const QString m = m_merchantCombo->currentText();
        if (m == "Other" && !m_customMerchantEdit->text().trimmed().isEmpty())
            o.paymentMerchant = m_customMerchantEdit->text().trimmed();
        else
            o.paymentMerchant = m;
    }

    Bill b = buildBill();
    o.paymentAmount = b.totalPayable;
    return o;
}

QList<OrderDetail> OrderPage::buildOrderDetails() const
{
    const QDateTime now = QDateTime::currentDateTime();
    const QString orderId = m_currentOrderId.isEmpty() ? Order::generateId(now.date().day()) : m_currentOrderId;
    QList<OrderDetail> list;
    for (const CartItem &ci : m_cart) {
        OrderDetail d;
        d.orderId   = orderId;
        d.productId = ci.product.productId;
        d.barcode   = ci.product.barcode;
        d.quantity  = ci.quantity;
        list.append(d);
    }
    return list;
}

void OrderPage::refreshBillPreview()
{
    ensureOrderAndBillIds();

    Order order = buildOrder();
    Bill bill = buildBill();

    QString html;
    html += "<div style='font-family: Segoe UI, sans-serif; color: #e2e8f0; line-height: 1.5;'>";
    html += "<h2 style='text-align: center; color: #38bdf8; margin-bottom: 2px;'>ShopScan Point of Sale</h2>";
    html += "<h4 style='text-align: center; color: #94a3b8; margin-top: 0px;'>SALES RECEIPT / TAX INVOICE</h4>";
    html += "<hr style='border: 1px solid #334155;'>";

    html += "<table width='100%' style='margin-bottom: 12px; font-size: 13px;'>";
    html += QString("<tr><td><b>Bill ID:</b> %1</td><td align='right'><b>Order ID:</b> %2</td></tr>").arg(bill.billId).arg(order.orderId);
    html += QString("<tr><td><b>Date:</b> %1 %2</td><td align='right'><b>Order Status:</b> %3</td></tr>").arg(order.orderDate).arg(order.orderTime).arg(order.status);
    html += QString("<tr><td><b>Customer:</b> %1</td><td align='right'><b>Contact:</b> %2</td></tr>").arg(order.customerName).arg(order.customerContact.isEmpty() ? "-" : order.customerContact);
    html += QString("<tr><td><b>Payment Mode:</b> %1</td><td align='right'><b>Merchant:</b> %2</td></tr>").arg(order.paymentMode).arg(order.paymentMerchant);
    html += "</table>";

    html += "<table width='100%' border='1' cellspacing='0' cellpadding='6' style='border-collapse: collapse; border: 1px solid #334155; font-size: 13px;'>";
    html += "<tr style='background-color: #1e293b; color: #f1f5f9; font-weight: bold;'>";
    html += "<th>Acronym</th><th>Unit Price</th><th>Disc/u</th><th>Qty</th><th>Line Total</th></tr>";

    for (const BillItem &bi : bill.items) {
        html += QString("<tr align='center'><td>%1</td><td>PKR %2</td><td>PKR %3</td><td>%4</td><td>PKR %5</td></tr>")
                    .arg(bi.acronym)
                    .arg(bi.unitPrice, 0, 'f', 2)
                    .arg(bi.discount, 0, 'f', 2)
                    .arg(bi.quantity)
                    .arg(bi.lineTotal, 0, 'f', 2);
    }
    html += "</table>";

    html += "<div style='margin-top: 14px; text-align: right; font-size: 14px;'>";
    html += QString("<p>Subtotal (without tax): <b>PKR %1</b></p>").arg(bill.totalWithoutTax, 0, 'f', 2);
    html += QString("<p>Total Tax: <b>PKR %1</b></p>").arg(bill.totalTax, 0, 'f', 2);
    html += QString("<p>Total Discount: <b>PKR %1</b></p>").arg(bill.totalDiscount, 0, 'f', 2);
    html += QString("<h3 style='color: #38bdf8;'>TOTAL PAYABLE: PKR %1</h3>").arg(bill.totalPayable, 0, 'f', 2);
    html += "</div>";

    html += "<hr style='border: 1px solid #334155;'>";
    html += "<p style='text-align: center; color: #94a3b8; font-size: 11px;'>Thank you for shopping at ShopScan! Please retain this receipt.</p>";
    html += "</div>";

    m_billReceiptBrowser->setHtml(html);
}

// ─────────────────────────────────────────────────────────────
//  COMPLETE & SAVE ORDER (INCREMENT 2 REQUIREMENT)
// ─────────────────────────────────────────────────────────────
bool OrderPage::saveCurrentOrderAndBill(bool showPrompt)
{
    if (m_cart.isEmpty()) {
        if (showPrompt)
            QMessageBox::warning(this, "Empty Cart", "The cart is empty. Add items first.");
        return false;
    }

    if (!validateCustomerName(true))
        return false;

    // Stock is only reduced when the order is completed, so re-check it now.
    for (const CartItem &ci : m_cart) {
        const auto current = m_productRepo->findById(ci.product.productId);
        if (!current.has_value() || ci.quantity > current->availableQty) {
            if (showPrompt)
                QMessageBox::warning(this, "Insufficient Stock",
                    QString("Not enough stock for \"%1\". Available: %2.")
                        .arg(ci.product.name)
                        .arg(current.has_value() ? current->availableQty : 0));
            return false;
        }
    }

    ensureOrderAndBillIds();

    Order order = buildOrder();
    QList<OrderDetail> details = buildOrderDetails();
    Bill bill = buildBill();

    if (!order.isValid() || !bill.isValid()) {
        if (showPrompt)
            QMessageBox::warning(this, "Validation Error", "Order or Bill data is invalid. Please verify all fields.");
        return false;
    }

    // Collect distinct canonical target directories
    QStringList targetDirs;
    const QString canonicalData = QDir(m_dataDir).canonicalPath();
    if (!canonicalData.isEmpty())
        targetDirs << canonicalData;
    else
        targetDirs << QDir::cleanPath(m_dataDir);

    const QString altDevDir   = QDir(QCoreApplication::applicationDirPath() + "/../data").canonicalPath();
    const QString altBuildDir = QDir(QCoreApplication::applicationDirPath() + "/data").canonicalPath();
    for (const QString &d : {altDevDir, altBuildDir}) {
        if (!d.isEmpty() && QDir(d).exists() && !targetDirs.contains(d))
            targetDirs << d;
    }

    bool anyOrderSaved = false;
    bool anyBillSaved  = false;

    for (const QString &dir : targetDirs) {
        const QString orderPath  = dir + "/Order.txt";
        const QString detailPath = dir + "/OrderDetail.txt";
        const QString billPath   = dir + "/Bill.txt";

        OrderRepository orderRepo(orderPath, detailPath);
        if (orderRepo.saveOrder(order) && orderRepo.saveDetails(details))
            anyOrderSaved = true;

        BillRepository billRepo(billPath);
        if (billRepo.saveBill(bill))
            anyBillSaved = true;
    }

    if (!anyOrderSaved || !anyBillSaved) {
        if (showPrompt)
            QMessageBox::critical(this, "Save Failed", "Could not write to Order.txt, OrderDetail.txt, or Bill.txt.");
        return false;
    }

    // Reduce available quantity in shared Product catalogue once
    for (const CartItem &ci : m_cart) {
        m_productRepo->reduceStock(ci.product.productId, ci.quantity);
    }
    m_productRepo->save();

    // Sync any secondary distinct data directory
    for (const QString &dir : targetDirs) {
        const QString prodPath = dir + "/Product.txt";
        if (QDir(dir).canonicalPath() != canonicalData && QFileInfo::exists(prodPath)) {
            ProductRepository altRepo(prodPath);
            if (altRepo.load()) {
                for (const CartItem &ci : m_cart)
                    altRepo.reduceStock(ci.product.productId, ci.quantity);
                altRepo.save();
            }
        }
    }

    m_orderAlreadySaved = true;
    m_billStatusBadge->setText("\u2714 ORDER CONFIRMED");
    m_billStatusBadge->setStyleSheet("background-color: #12301f; color: #7ee2a8; border: 1px solid #1f4d33; padding: 6px 12px; border-radius: 6px; font-weight: bold;");
    m_completeOrderBtn->setEnabled(false);
    m_newOrderBtn->setEnabled(true);

    emit statusMessage("Order confirmed successfully.", true);
    return true;
}

void OrderPage::completeAndSaveOrder()
{
    if (!validateCashPayment(true))
        return;

    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, "Confirm Order",
        "Do you want to confirm this order?",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (answer != QMessageBox::Yes)
        return;

    // File updates are handled internally; the cashier only confirms the order.
    saveCurrentOrderAndBill(false);
}

void OrderPage::resetNewOrder()
{
    m_cart.clear();
    m_orderAlreadySaved = false;
    const QDateTime now = QDateTime::currentDateTime();
    m_currentOrderId = Order::generateId(now.date().day());
    m_currentBillId = Bill::generateId();
    m_customerNameEdit->clear();
    m_customerContactEdit->clear();
    m_amountTenderedEdit->clear();
    m_changeReturnLbl->setText("Change to Return: PKR 0.00");
    m_billStatusBadge->setText("PENDING CONFIRMATION");
    m_billStatusBadge->setStyleSheet("");
    m_completeOrderBtn->setEnabled(true);
    m_newOrderBtn->setEnabled(false);

    // Reset the product information card to hidden state
    clearScannedProductCard();

    if (m_cameraWidget)
        m_cameraWidget->resetView();

    refreshCartTable();
    // Navigate to Step 0 (Scanning) so the cashier can immediately scan the next product
    goToStep(0);
    emit statusMessage("Ready for next customer — scan a product barcode.", true);
}

void OrderPage::generateBill()
{
    if (m_cart.isEmpty()) {
        QMessageBox::warning(this, "Empty Cart", "The cart is empty. Add items first.");
        return;
    }

    if (!validateCustomerName(true))
        return;

    ensureOrderAndBillIds();

    Bill bill = buildBill();
    QList<Product> products;
    for (const CartItem &ci : m_cart)
        products.append(ci.product);

    BillDialog dlg(bill, products, m_styleSheet, this);
    dlg.exec();
}
