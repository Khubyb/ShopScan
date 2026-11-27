// ============================================================
// BillDialog.cpp
// ============================================================

#include "BillDialog.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

// ─────────────────────────────────────────────────────────────
BillDialog::BillDialog(const Bill           &bill,
                       const QList<Product> &products,
                       const QString        &styleSheet,
                       QWidget              *parent)
    : QDialog(parent)
{
    setWindowTitle("Bill – " + bill.billId);
    setMinimumSize(640, 540);
    setStyleSheet(styleSheet);
    buildUi(bill, products);
}

// ─────────────────────────────────────────────────────────────
void BillDialog::buildUi(const Bill &bill, const QList<Product> &products)
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // ── Header ─────────────────────────────────────────────
    QLabel *shopName = new QLabel("ShopScan POS");
    shopName->setObjectName("brand");
    shopName->setAlignment(Qt::AlignCenter);

    QLabel *titleLbl = new QLabel("SALES BILL / RECEIPT");
    titleLbl->setObjectName("pageTitle");
    titleLbl->setAlignment(Qt::AlignCenter);

    root->addWidget(shopName);
    root->addWidget(titleLbl);

    // ── Info row ───────────────────────────────────────────
    QHBoxLayout *infoRow = new QHBoxLayout;

    auto makeMeta = [](const QString &label, const QString &value) -> QLabel* {
        QLabel *l = new QLabel(label + ": <b>" + value + "</b>");
        l->setObjectName("pageSubtitle");
        return l;
    };

    infoRow->addWidget(makeMeta("Bill ID",   bill.billId));
    infoRow->addStretch();
    infoRow->addWidget(makeMeta("Order",     bill.orderId));
    infoRow->addStretch();
    infoRow->addWidget(makeMeta("Customer",  bill.customerName));
    root->addLayout(infoRow);

    QFrame *div = new QFrame;
    div->setObjectName("divider");
    div->setFixedHeight(1);
    root->addWidget(div);

    // ── Items table ────────────────────────────────────────
    QTableWidget *table = new QTableWidget(0, 7, this);
    table->setHorizontalHeaderLabels({
        "Acronym", "Product", "Unit Price", "Discount", "Qty", "Tax/u", "Line Total"
    });
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);

    for (int i = 0; i < bill.items.size(); ++i) {
        const BillItem &bi = bill.items[i];

        const QString productName  = (i < products.size()) ? products[i].name  : bi.acronym;
        const double  taxPerUnit   = (i < products.size()) ? products[i].tax   : 0.0;
        const double  lineTotal    = bi.quantity * (bi.unitPrice - bi.discount);

        const int row = table->rowCount();
        table->insertRow(row);

        auto cell = [&](int col, const QString &text) {
            QTableWidgetItem *item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            table->setItem(row, col, item);
        };

        cell(0, bi.acronym);
        cell(1, productName);
        cell(2, QString("PKR %1").arg(bi.unitPrice, 0, 'f', 2));
        cell(3, QString("PKR %1").arg(bi.discount,  0, 'f', 2));
        cell(4, QString::number(bi.quantity));
        cell(5, QString("PKR %1").arg(taxPerUnit,   0, 'f', 2));
        cell(6, QString("PKR %1").arg(lineTotal,    0, 'f', 2));
    }

    root->addWidget(table, 1);

    // ── Totals ─────────────────────────────────────────────
    QFrame *totalsFrame = new QFrame;
    totalsFrame->setObjectName("panel");
    QFormLayout *totals = new QFormLayout(totalsFrame);
    totals->setContentsMargins(16, 12, 16, 12);
    totals->setSpacing(8);

    auto addTotal = [&](const QString &label, const QString &value,
                        bool bold = false) {
        QLabel *lbl = new QLabel(label);
        lbl->setObjectName("pageSubtitle");

        QLabel *val = new QLabel(value);
        if (bold) {
            QFont f = val->font();
            f.setBold(true);
            f.setPointSize(f.pointSize() + 2);
            val->setFont(f);
        }
        totals->addRow(lbl, val);
    };

    addTotal("Subtotal (without tax):",
             QString("PKR %1").arg(bill.totalWithoutTax, 0, 'f', 2));
    addTotal("Total Tax:",
             QString("PKR %1").arg(bill.totalTax,        0, 'f', 2));
    addTotal("Product Discounts:",
             QString("PKR %1").arg(bill.totalDiscount,   0, 'f', 2));
    if (bill.seasonalDiscount > 0.0) {
        addTotal("Seasonal Discount:",
                 QString("- PKR %1").arg(bill.seasonalDiscount, 0, 'f', 2));
    }
    if (bill.specialDiscount > 0.0) {
        addTotal("Special Discount (max 8%):",
                 QString("- PKR %1").arg(bill.specialDiscount, 0, 'f', 2));
    }
    addTotal("TOTAL PAYABLE:",
             QString("PKR %1").arg(bill.totalPayable,    0, 'f', 2), true);
    addTotal("Payment Status:", bill.paymentStatus);

    root->addWidget(totalsFrame);
}
