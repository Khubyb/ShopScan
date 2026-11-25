#include "InventoryPage.h"
#include "ProductFormDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QInputDialog>
#include <QMessageBox>

InventoryPage::InventoryPage(InventoryManager   *invMgr,
                             CategoryRepository *catRepo,
                             ProductRepository  *prodRepo,
                             const QString      &dataDir,
                             QWidget            *parent)
    : QWidget(parent)
    , m_invMgr(invMgr)
    , m_catRepo(catRepo)
    , m_prodRepo(prodRepo)
    , m_dataDir(dataDir)
{
    buildUi();
}

void InventoryPage::buildUi()
{
    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(14);
    mainLay->setContentsMargins(24, 24, 24, 24);

    // Title and Summary Cards
    QHBoxLayout *topLay = new QHBoxLayout;
    QLabel *title = new QLabel("Inventory");
    title->setObjectName("pageTitle");
    topLay->addWidget(title);
    topLay->addStretch();

    // Summary Badges
    m_lowStockBadge = new QLabel("0 Low Stock Items");
    m_lowStockBadge->setStyleSheet("background-color: #fee2e2; color: #b91c1c; font-weight: bold; padding: 6px 14px; border-radius: 6px; border: 1px solid #fca5a5; font-size: 13px;");
    topLay->addWidget(m_lowStockBadge);

    m_totalUnitsLbl = new QLabel("0 Units In Stock");
    m_totalUnitsLbl->setStyleSheet("background-color: #e0f2fe; color: #0369a1; font-weight: bold; padding: 6px 14px; border-radius: 6px; border: 1px solid #bae6fd; font-size: 13px;");
    topLay->addWidget(m_totalUnitsLbl);

    mainLay->addLayout(topLay);

    // Filter and Action Bar
    QHBoxLayout *actionLay = new QHBoxLayout;

    m_categoryFilter = new QComboBox;
    m_categoryFilter->setMinimumHeight(38);
    m_categoryFilter->addItem("All Categories", "");
    if (m_catRepo) {
        for (const Category &c : m_catRepo->all()) {
            m_categoryFilter->addItem(QString("%1 — %2").arg(c.categoryId).arg(c.name), c.categoryId);
        }
    }
    connect(m_categoryFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &InventoryPage::onCategoryFilterChanged);
    actionLay->addWidget(m_categoryFilter);

    m_searchEdit = new QLineEdit;
    m_searchEdit->setPlaceholderText("Search products by ID, name, acronym, or barcode...");
    m_searchEdit->setMinimumHeight(38);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &InventoryPage::onSearchChanged);
    actionLay->addWidget(m_searchEdit, 1);

    QPushButton *editProdBtn = new QPushButton("Edit Product");
    editProdBtn->setMinimumHeight(38);
    editProdBtn->setCursor(Qt::PointingHandCursor);
    editProdBtn->setStyleSheet(
        "QPushButton { background-color: #f59e0b; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #fcd34d; } "
        "QPushButton:hover { background-color: #d97706; } QPushButton:pressed { background-color: #b45309; }");
    connect(editProdBtn, &QPushButton::clicked, this, &InventoryPage::onEditSelectedProduct);
    actionLay->addWidget(editProdBtn);

    QPushButton *newProdBtn = new QPushButton("+ Add Product");
    newProdBtn->setObjectName("primaryButton");
    newProdBtn->setMinimumHeight(38);
    connect(newProdBtn, &QPushButton::clicked, this, &InventoryPage::onAddNewProduct);
    actionLay->addWidget(newProdBtn);

    mainLay->addLayout(actionLay);

    // Inventory Table (Requirement 4)
    m_table = new QTableWidget(0, 9, this);
    m_table->verticalHeader()->setVisible(false);
    m_table->setHorizontalHeaderLabels({
        "#", "Product ID", "Barcode", "Product Name", "Category",
        "Acronym", "Available Qty", "Unit Price", "Stock Status"
    });
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_table->setColumnWidth(0, 48);
    m_table->setColumnWidth(1, 90);
    m_table->setColumnWidth(2, 100);
    m_table->setColumnWidth(6, 120); // Ensure Available Qty is fully visible
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int){ onEditSelectedProduct(); });
    mainLay->addWidget(m_table, 1);

    m_countLbl = new QLabel("0 products displayed");
    m_countLbl->setStyleSheet("color: #64748b; font-size: 12px;");
    mainLay->addWidget(m_countLbl);

    refresh();
}

void InventoryPage::refresh()
{
    m_table->setRowCount(0);
    if (!m_invMgr || !m_prodRepo) return;

    m_prodRepo->load();

    // Update Category filter options if new categories were added
    if (m_catRepo) {
        m_catRepo->load();
        const QString curCat = m_categoryFilter->currentData().toString();
        m_categoryFilter->blockSignals(true);
        m_categoryFilter->clear();
        m_categoryFilter->addItem("All Categories", "");
        for (const Category &c : m_catRepo->all()) {
            m_categoryFilter->addItem(QString("%1 — %2").arg(c.categoryId).arg(c.name), c.categoryId);
        }
        for (int i = 0; i < m_categoryFilter->count(); ++i) {
            if (m_categoryFilter->itemData(i).toString() == curCat) {
                m_categoryFilter->setCurrentIndex(i);
                break;
            }
        }
        m_categoryFilter->blockSignals(false);
    }

    const QString catId = m_categoryFilter->currentData().toString();
    const QString query = m_searchEdit->text();

    const QList<InventoryItemView> items = m_invMgr->getAllItemsView(catId, query);

    for (int i = 0; i < items.size(); ++i) {
        const auto &it = items[i];
        m_table->insertRow(i);

        QTableWidgetItem *itemNum = new QTableWidgetItem(QString::number(i + 1));
        itemNum->setTextAlignment(Qt::AlignCenter);
        itemNum->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *item0 = new QTableWidgetItem(QString::number(it.productId));
        item0->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *item1 = new QTableWidgetItem(it.barcode);
        item1->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *item2 = new QTableWidgetItem(it.name);

        QString catDisplay = it.categoryId;
        if (m_catRepo) {
            auto optC = m_catRepo->findById(it.categoryId);
            if (optC.has_value())
                catDisplay = QString("%1 (%2)").arg(optC->name).arg(optC->categoryId);
        }
        QTableWidgetItem *item3 = new QTableWidgetItem(catDisplay);
        item3->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *item4 = new QTableWidgetItem(it.acronym);
        item4->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *item5 = new QTableWidgetItem(QString::number(it.availableQty));
        item5->setTextAlignment(Qt::AlignCenter);
        item5->setFont(QFont("Segoe UI", 10, QFont::Bold));

        QTableWidgetItem *item6 = new QTableWidgetItem(QString("PKR %1").arg(it.unitPrice, 0, 'f', 2));
        item6->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        QTableWidgetItem *item7 = new QTableWidgetItem(it.stockStatus);
        item7->setTextAlignment(Qt::AlignCenter);
        if (it.stockStatus == "Out of Stock") {
            item7->setForeground(QBrush(QColor("#dc2626")));
            item7->setBackground(QBrush(QColor("#fee2e2")));
        } else if (it.stockStatus == "Low Stock") {
            item7->setForeground(QBrush(QColor("#d97706")));
            item7->setBackground(QBrush(QColor("#fef3c7")));
        } else {
            item7->setForeground(QBrush(QColor("#16a34a")));
            item7->setBackground(QBrush(QColor("#dcfce7")));
        }

        m_table->setItem(i, 0, itemNum);
        m_table->setItem(i, 1, item0);
        m_table->setItem(i, 2, item1);
        m_table->setItem(i, 3, item2);
        m_table->setItem(i, 4, item3);
        m_table->setItem(i, 5, item4);
        m_table->setItem(i, 6, item5);
        m_table->setItem(i, 7, item6);
        m_table->setItem(i, 8, item7);
    }

    const int lowCount = m_invMgr->getLowStockCount();
    m_lowStockBadge->setText(QString("%1 Low Stock Items").arg(lowCount));
    m_totalUnitsLbl->setText(QString("%1 Total Units in Stock").arg(m_invMgr->getTotalInventoryUnits()));
    m_countLbl->setText(QString("%1 products listed").arg(items.size()));

    if (m_table->rowCount() > 0)
        m_table->selectRow(0);
}

void InventoryPage::onCategoryFilterChanged(int)
{
    refresh();
}

void InventoryPage::onSearchChanged(const QString &)
{
    refresh();
}

void InventoryPage::onAddStock()
{
    const int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Select Product", "Please select a product to restock.");
        return;
    }

    const int prodId = m_table->item(row, 0)->text().toInt();
    const QString prodName = m_table->item(row, 2)->text();

    bool ok = false;
    const int addQty = QInputDialog::getInt(this, "Restock Product",
        QString("Enter quantity to add to \"%1\":").arg(prodName), 10, 1, 99999, 1, &ok);

    if (ok && addQty > 0) {
        QString err;
        if (m_invMgr->addStock(prodId, addQty, err)) {
            refresh();
            QMessageBox::information(this, "Stock Updated",
                QString("Successfully added %1 units to \"%2\".").arg(addQty).arg(prodName));
        } else {
            QMessageBox::critical(this, "Error", err);
        }
    }
}

void InventoryPage::onCorrectStock()
{
    const int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Select Product", "Please select a product to correct.");
        return;
    }

    const int prodId = m_table->item(row, 0)->text().toInt();
    const QString prodName = m_table->item(row, 2)->text();
    const int currentQty = m_table->item(row, 5)->text().toInt();

    bool ok = false;
    const int newQty = QInputDialog::getInt(this, "Correct Stock Quantity",
        QString("Set exact available stock for \"%1\":").arg(prodName), currentQty, 0, 999999, 1, &ok);

    if (ok) {
        QString err;
        if (m_invMgr->adjustStock(prodId, newQty, err)) {
            refresh();
            QMessageBox::information(this, "Stock Updated",
                QString("Available stock for \"%1\" updated to %2.").arg(prodName).arg(newQty));
        } else {
            QMessageBox::critical(this, "Error", err);
        }
    }
}

void InventoryPage::onAddNewProduct()
{
    ProductFormDialog dlg(m_prodRepo, m_catRepo, m_dataDir, nullptr, this);
    if (dlg.exec() == QDialog::Accepted) {
        refresh();
        QMessageBox::information(this, "Product Added", "New product created and saved successfully!");
    }
}

void InventoryPage::onEditSelectedProduct()
{
    const int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Select Product", "Please select a product to edit.");
        return;
    }

    const int prodId = m_table->item(row, 1)->text().toInt();
    auto optP = m_prodRepo->findById(prodId);
    if (!optP.has_value()) return;

    Product p = optP.value();
    ProductFormDialog dlg(m_prodRepo, m_catRepo, m_dataDir, &p, this);
    if (dlg.exec() == QDialog::Accepted) {
        refresh();
        QMessageBox::information(this, "Product Updated", "Product specifications updated successfully!");
    }
}
