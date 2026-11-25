#include "ProductLookupDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QIntValidator>

ProductLookupDialog::ProductLookupDialog(ProductRepository *repo, QWidget *parent)
    : QDialog(parent)
    , m_repo(repo)
{
    setWindowTitle("Product Lookup & Search — ShopScan POS");
    resize(700, 420);

    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(12);
    mainLay->setContentsMargins(18, 18, 18, 18);

    QHBoxLayout *topLay = new QHBoxLayout;
    m_searchEdit = new QLineEdit;
    m_searchEdit->setPlaceholderText("Search product by name, acronym, or barcode...");
    m_searchEdit->setMinimumHeight(38);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &ProductLookupDialog::onSearchChanged);
    topLay->addWidget(m_searchEdit, 1);

    QLabel *qtyLbl = new QLabel("Qty:");
    m_qtyEdit = new QLineEdit("1");
    m_qtyEdit->setFixedWidth(60);
    m_qtyEdit->setMinimumHeight(38);
    m_qtyEdit->setValidator(new QIntValidator(1, 9999, this));
    topLay->addWidget(qtyLbl);
    topLay->addWidget(m_qtyEdit);

    mainLay->addLayout(topLay);

    m_table = new QTableWidget(0, 6, this);
    m_table->setHorizontalHeaderLabels({"Barcode", "Acronym", "Product Name", "Price (PKR)", "Tax", "In Stock"});
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { onProductSelected(); });
    mainLay->addWidget(m_table, 1);

    QHBoxLayout *btnLay = new QHBoxLayout;
    QPushButton *cancelBtn = new QPushButton("Cancel");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    QPushButton *addBtn = new QPushButton("Add to Cart");
    addBtn->setObjectName("primaryButton");
    connect(addBtn, &QPushButton::clicked, this, &ProductLookupDialog::onProductSelected);

    btnLay->addWidget(cancelBtn);
    btnLay->addStretch();
    btnLay->addWidget(addBtn);
    mainLay->addLayout(btnLay);

    populateTable();
    m_searchEdit->setFocus();
}

void ProductLookupDialog::populateTable(const QString &filter)
{
    m_table->setRowCount(0);
    m_filteredProducts.clear();
    if (!m_repo) return;

    const QString q = filter.trimmed().toLower();

    for (const Product &p : m_repo->all()) {
        if (!q.isEmpty()) {
            bool matches = p.barcode.contains(q) ||
                           p.acronym.toLower().contains(q) ||
                           p.name.toLower().contains(q);
            if (!matches) continue;
        }

        m_filteredProducts.append(p);
        const int row = m_table->rowCount();
        m_table->insertRow(row);

        QTableWidgetItem *item0 = new QTableWidgetItem(p.barcode);
        item0->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item1 = new QTableWidgetItem(p.acronym);
        QTableWidgetItem *item2 = new QTableWidgetItem(p.name);
        QTableWidgetItem *item3 = new QTableWidgetItem(QString::number(p.unitPrice, 'f', 2));
        item3->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QTableWidgetItem *item4 = new QTableWidgetItem(QString::number(p.tax, 'f', 2));
        item4->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QTableWidgetItem *item5 = new QTableWidgetItem(QString::number(p.availableQty));
        item5->setTextAlignment(Qt::AlignCenter);

        m_table->setItem(row, 0, item0);
        m_table->setItem(row, 1, item1);
        m_table->setItem(row, 2, item2);
        m_table->setItem(row, 3, item3);
        m_table->setItem(row, 4, item4);
        m_table->setItem(row, 5, item5);
    }

    if (m_table->rowCount() > 0)
        m_table->selectRow(0);
}

void ProductLookupDialog::onSearchChanged(const QString &text)
{
    populateTable(text);
}

void ProductLookupDialog::onProductSelected()
{
    const int row = m_table->currentRow();
    if (row >= 0 && row < m_filteredProducts.size()) {
        m_selectedProduct = m_filteredProducts[row];
        accept();
    }
}

std::optional<Product> ProductLookupDialog::getSelectedProduct() const
{
    return m_selectedProduct;
}

int ProductLookupDialog::getSelectedQuantity() const
{
    bool ok = false;
    int q = m_qtyEdit->text().toInt(&ok);
    return (ok && q > 0) ? q : 1;
}
