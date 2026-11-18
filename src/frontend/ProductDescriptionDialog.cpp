// ============================================================
// ProductDescriptionDialog.cpp
// ============================================================

#include "ProductDescriptionDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

// ─────────────────────────────────────────────────────────────
ProductDescriptionDialog::ProductDescriptionDialog(const Product &product,
                                                   const QString  &styleSheet,
                                                   QWidget        *parent)
    : QDialog(parent)
{
    setWindowTitle("Product Description – " + product.name);
    setMinimumWidth(480);
    setStyleSheet(styleSheet);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(16);

    // ── Title ──────────────────────────────────────────────
    QLabel *title = new QLabel(product.name);
    title->setObjectName("pageTitle");
    root->addWidget(title);

    QLabel *sub = new QLabel(QString("Barcode: %1  |  ID: %2")
                                 .arg(product.barcode)
                                 .arg(product.productId));
    sub->setObjectName("pageSubtitle");
    root->addWidget(sub);

    // ── Divider ────────────────────────────────────────────
    QFrame *div = new QFrame;
    div->setObjectName("divider");
    div->setFixedHeight(1);
    root->addWidget(div);

    // ── Details grid ───────────────────────────────────────
    QWidget     *grid = new QWidget;
    QFormLayout *form = new QFormLayout(grid);
    form->setContentsMargins(0, 0, 0, 0);
    form->setSpacing(10);
    form->setHorizontalSpacing(20);

    auto addRow = [&](const QString &label, const QString &value) {
        QLabel *lbl = new QLabel(label + ":");
        lbl->setObjectName("pageSubtitle");
        lbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        QLabel *val = new QLabel(value);
        val->setWordWrap(true);

        form->addRow(lbl, val);
    };

    addRow("Product ID",    QString::number(product.productId));
    addRow("Barcode",       product.barcode);
    addRow("Acronym",       product.acronym);
    addRow("Name",          product.name);
    addRow("Unit",          product.unit);
    addRow("Unit Price",    QString("PKR %1").arg(product.unitPrice,  0, 'f', 2));
    addRow("Tax / unit",    QString("PKR %1").arg(product.tax,        0, 'f', 2));
    addRow("Discount/unit", QString("PKR %1").arg(product.discount,   0, 'f', 2));
    addRow("Available Qty", QString::number(product.availableQty));
    addRow("Barcode File",  product.barcodeFilePath);

    root->addWidget(grid);
    root->addStretch();

    // ── Close button ───────────────────────────────────────
    QDialogButtonBox *buttons =
        new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setObjectName("primaryButton");
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
    root->addWidget(buttons);
}
