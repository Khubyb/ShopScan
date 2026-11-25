#include "ProductFormDialog.h"
#include "BarcodeGenerator.h"
#include "CategoryManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QDir>
#include <QDoubleValidator>
#include <QIntValidator>
#include <QRegularExpressionValidator>
#include <QPixmap>

ProductFormDialog::ProductFormDialog(ProductRepository  *prodRepo,
                                     CategoryRepository *catRepo,
                                     const QString      &dataDir,
                                     const Product      *existing,
                                     QWidget            *parent)
    : QDialog(parent)
    , m_prodRepo(prodRepo)
    , m_catRepo(catRepo)
    , m_dataDir(dataDir)
    , m_isEdit(existing != nullptr)
{
    setWindowTitle(m_isEdit ? "Edit Product — ShopScan" : "Add New Product — ShopScan");
    resize(540, 620);

    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(14);
    mainLay->setContentsMargins(24, 20, 24, 20);

    QLabel *hdr = new QLabel(m_isEdit ? "Edit Product Specifications" : "Create New Product with Barcode");
    hdr->setStyleSheet("font-size: 16px; font-weight: bold; color: #0284c7;");
    mainLay->addWidget(hdr);

    QFormLayout *form = new QFormLayout;
    form->setSpacing(10);

    // Product ID
    m_idEdit = new QLineEdit;
    m_idEdit->setReadOnly(true);
    m_idEdit->setStyleSheet("background-color: #f1f5f9; color: #64748b; font-weight: bold;");
    form->addRow("Product ID:", m_idEdit);

    // Category combo
    m_categoryCombo = new QComboBox;
    if (m_catRepo) {
        for (const Category &c : m_catRepo->all()) {
            m_categoryCombo->addItem(QString("%1 — %2 (%3)").arg(c.categoryId).arg(c.name).arg(c.acronym), c.categoryId);
        }
    }
    connect(m_categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ProductFormDialog::onCategoryChanged);
    form->addRow("Category (2 digits):", m_categoryCombo);

    // Barcode generation row (CC + PPPP)
    QHBoxLayout *barcodeRow = new QHBoxLayout;
    m_productPartEdit = new QLineEdit;
    m_productPartEdit->setPlaceholderText("4-digit code (e.g. 0045)");
    m_productPartEdit->setMaxLength(4);
    m_productPartEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{4}"), m_productPartEdit));
    connect(m_productPartEdit, &QLineEdit::textChanged, this, &ProductFormDialog::setupBarcodePrefix);

    m_barcodeDisplay = new QLineEdit;
    m_barcodeDisplay->setReadOnly(true);
    m_barcodeDisplay->setPlaceholderText("6-digit CCPPPP");
    m_barcodeDisplay->setStyleSheet("font-weight: bold; color: #0284c7; background-color: #f1f5f9;");

    QPushButton *genBtn = new QPushButton("Generate Barcode");
    genBtn->setObjectName("primaryButton");
    connect(genBtn, &QPushButton::clicked, this, &ProductFormDialog::onGenerateBarcode);

    barcodeRow->addWidget(m_productPartEdit, 1);
    barcodeRow->addWidget(m_barcodeDisplay, 1);
    barcodeRow->addWidget(genBtn);
    form->addRow("Barcode (CCPPPP):", barcodeRow);

    // Barcode image preview
    m_barcodePreview = new QLabel("Barcode image preview will appear here");
    m_barcodePreview->setAlignment(Qt::AlignCenter);
    m_barcodePreview->setFixedHeight(70);
    m_barcodePreview->setStyleSheet("border: 1px dashed #cbd5e1; border-radius: 6px; background-color: #ffffff; color: #94a3b8;");
    form->addRow("Barcode Preview:", m_barcodePreview);

    // Product Name & Acronym
    m_nameEdit = new QLineEdit;
    m_nameEdit->setPlaceholderText("e.g. Full Cream Milk 1L");
    form->addRow("Product Name:", m_nameEdit);

    m_acronymEdit = new QLineEdit;
    m_acronymEdit->setPlaceholderText("max 8 letters (e.g. MILK1L)");
    m_acronymEdit->setMaxLength(8);
    form->addRow("Acronym:", m_acronymEdit);

    // Unit
    m_unitCombo = new QComboBox;
    m_unitCombo->addItem("count");
    m_unitCombo->addItem("weight");
    form->addRow("Measurement Unit:", m_unitCombo);

    // Pricing
    QDoubleValidator *doubleVal = new QDoubleValidator(0.0, 999999.0, 2, this);
    doubleVal->setNotation(QDoubleValidator::StandardNotation);

    m_priceEdit = new QLineEdit("0.00");
    m_priceEdit->setValidator(doubleVal);
    form->addRow("Unit Price (PKR):", m_priceEdit);

    m_taxEdit = new QLineEdit("0.00");
    m_taxEdit->setValidator(doubleVal);
    form->addRow("Tax per Unit (PKR):", m_taxEdit);

    m_discountEdit = new QLineEdit("0.00");
    m_discountEdit->setValidator(doubleVal);
    form->addRow("Discount per Unit (PKR):", m_discountEdit);

    // Quantity
    m_qtyEdit = new QLineEdit("10");
    m_qtyEdit->setValidator(new QIntValidator(0, 999999, this));
    form->addRow("Available Quantity:", m_qtyEdit);

    mainLay->addLayout(form);

    m_errorLabel = new QLabel;
    m_errorLabel->setStyleSheet("color: #ef4444; font-size: 12px; font-weight: 500;");
    m_errorLabel->setVisible(false);
    mainLay->addWidget(m_errorLabel);

    QHBoxLayout *btnLay = new QHBoxLayout;
    QPushButton *cancelBtn = new QPushButton("Cancel");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    QPushButton *saveBtn = new QPushButton(m_isEdit ? "Update Product" : "Save Product");
    saveBtn->setObjectName("primaryButton");
    connect(saveBtn, &QPushButton::clicked, this, &ProductFormDialog::onSave);

    btnLay->addWidget(cancelBtn);
    btnLay->addWidget(saveBtn);
    mainLay->addLayout(btnLay);

    // Populate data
    if (existing) {
        m_originalProductId = existing->productId;
        m_idEdit->setText(QString::number(existing->productId));

        // Category selection
        for (int i = 0; i < m_categoryCombo->count(); ++i) {
            if (m_categoryCombo->itemData(i).toString() == existing->categoryId) {
                m_categoryCombo->setCurrentIndex(i);
                break;
            }
        }
        if (existing->barcode.length() == 6) {
            m_productPartEdit->setText(existing->barcode.right(4));
            m_barcodeDisplay->setText(existing->barcode);
        }
        m_nameEdit->setText(existing->name);
        m_acronymEdit->setText(existing->acronym);
        m_unitCombo->setCurrentText(existing->unit.toLower());
        m_priceEdit->setText(QString::number(existing->unitPrice, 'f', 2));
        m_taxEdit->setText(QString::number(existing->tax, 'f', 2));
        m_discountEdit->setText(QString::number(existing->discount, 'f', 2));
        m_qtyEdit->setText(QString::number(existing->availableQty));
        m_barcodeFilePath = existing->barcodeFilePath;

        onGenerateBarcode();
    } else {
        const int nextId = m_prodRepo ? m_prodRepo->nextProductId() : 101;
        m_idEdit->setText(QString::number(nextId));
        // Default 4 digit product part
        m_productPartEdit->setText(QString("%1").arg(nextId % 10000, 4, 10, QChar('0')));
        setupBarcodePrefix();
        onGenerateBarcode();
    }
}

void ProductFormDialog::onCategoryChanged()
{
    setupBarcodePrefix();
}

void ProductFormDialog::setupBarcodePrefix()
{
    const QString catId = m_categoryCombo->currentData().toString();
    QString prodPart = m_productPartEdit->text().trimmed();
    while (prodPart.length() < 4)
        prodPart = "0" + prodPart;

    const QString fullBarcode = CategoryManager::buildBarcode(catId, prodPart);
    m_barcodeDisplay->setText(fullBarcode);
}

void ProductFormDialog::onGenerateBarcode()
{
    m_generatedBarcodeImg = QImage();
    setupBarcodePrefix();
    const QString code = m_barcodeDisplay->text().trimmed();
    if (!BarcodeGenerator::isValidNumber(code)) {
        m_errorLabel->setText("Barcode must be 6 digits and start with 1–9.");
        m_errorLabel->setVisible(true);
        return;
    }

    m_generatedBarcodeImg = BarcodeGenerator::generate(code);
    if (m_generatedBarcodeImg.isNull()) {
        m_errorLabel->setText("Failed to generate Code 39 barcode image.");
        m_errorLabel->setVisible(true);
        return;
    }

    m_errorLabel->setVisible(false);
    QPixmap pixmap = QPixmap::fromImage(m_generatedBarcodeImg);
    m_barcodePreview->setPixmap(pixmap.scaled(m_barcodePreview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void ProductFormDialog::onSave()
{
    onGenerateBarcode();
    if (m_generatedBarcodeImg.isNull()) return;

    const QString barcode = m_barcodeDisplay->text().trimmed();
    const QString name    = m_nameEdit->text().trimmed();
    const QString acronym = m_acronymEdit->text().trimmed().toUpper();
    const QString unit    = m_unitCombo->currentText().trimmed().toLower();

    bool okPrice = false, okTax = false, okDisc = false, okQty = false;
    const double price = m_priceEdit->text().toDouble(&okPrice);
    const double tax   = m_taxEdit->text().toDouble(&okTax);
    const double disc  = m_discountEdit->text().toDouble(&okDisc);
    const int    qty   = m_qtyEdit->text().toInt(&okQty);

    if (name.isEmpty()) {
        m_errorLabel->setText("Product name cannot be empty.");
        m_errorLabel->setVisible(true);
        return;
    }

    if (acronym.isEmpty() || acronym.length() > 8) {
        m_errorLabel->setText("Acronym must be 1 to 8 characters.");
        m_errorLabel->setVisible(true);
        return;
    }

    if (!okPrice || price < 0.0) {
        m_errorLabel->setText("Please enter a valid price (>= 0).");
        m_errorLabel->setVisible(true);
        return;
    }

    if (!okTax || tax < 0.0) {
        m_errorLabel->setText("Please enter a valid tax amount (>= 0).");
        m_errorLabel->setVisible(true);
        return;
    }

    if (!okDisc || disc < 0.0) {
        m_errorLabel->setText("Please enter a valid discount amount (>= 0).");
        m_errorLabel->setVisible(true);
        return;
    }

    if (!okQty || qty < 0) {
        m_errorLabel->setText("Please enter a valid available quantity (>= 0).");
        m_errorLabel->setVisible(true);
        return;
    }

    // Check duplicate barcode
    if (m_prodRepo) {
        const int excludeId = m_isEdit ? m_originalProductId : 0;
        if (m_prodRepo->existsBarcode(barcode, excludeId)) {
            m_errorLabel->setText(QString("Barcode '%1' is already in use by another product.").arg(barcode));
            m_errorLabel->setVisible(true);
            return;
        }
    }

    // Save barcode image to barcodes folder
    QString barcodeDir = m_dataDir + "/barcodes";
    QDir().mkpath(barcodeDir);
    m_barcodeFilePath = QString("barcodes/barcode_%1.png").arg(barcode);
    const QString fullImgPath = barcodeDir + QString("/barcode_%1.png").arg(barcode);
    if (!m_generatedBarcodeImg.isNull()) {
        BarcodeGenerator::savePng(m_generatedBarcodeImg, fullImgPath);
    }

    Product p = getProduct();

    if (m_isEdit) {
        if (!m_prodRepo->updateProduct(m_originalProductId, p)) {
            m_errorLabel->setText("Failed to update product in Product.txt.");
            m_errorLabel->setVisible(true);
            return;
        }
    } else {
        if (!m_prodRepo->addProduct(p)) {
            m_errorLabel->setText("Failed to add product to Product.txt.");
            m_errorLabel->setVisible(true);
            return;
        }
    }

    accept();
}

Product ProductFormDialog::getProduct() const
{
    Product p;
    p.productId       = m_idEdit->text().toInt();
    p.categoryId      = m_categoryCombo->currentData().toString();
    p.barcode         = m_barcodeDisplay->text().trimmed();
    p.name            = m_nameEdit->text().trimmed();
    p.acronym         = m_acronymEdit->text().trimmed().toUpper();
    p.unit            = m_unitCombo->currentText().trimmed().toLower();
    p.unitPrice       = m_priceEdit->text().toDouble();
    p.tax             = m_taxEdit->text().toDouble();
    p.discount        = m_discountEdit->text().toDouble();
    p.availableQty    = m_qtyEdit->text().toInt();
    p.barcodeFilePath = m_barcodeFilePath.isEmpty() ? QString("barcodes/barcode_%1.png").arg(p.barcode) : m_barcodeFilePath;
    return p;
}
