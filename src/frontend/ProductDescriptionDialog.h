// ============================================================
// ProductDescriptionDialog.h
// Modal dialog that shows full product details.
//
// Responsibilities (SRP):
//   • Receive a Product and display all its attributes in a
//     well-formatted, read-only view.
//   • No file I/O, no order logic.
// ============================================================

#ifndef PRODUCTDESCRIPTIONDIALOG_H
#define PRODUCTDESCRIPTIONDIALOG_H

#include "Product.h"

#include <QDialog>

class QLabel;

class ProductDescriptionDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * Shows the description for the given product.
     * Pass the current theme stylesheet so the dialog inherits the app look.
     */
    explicit ProductDescriptionDialog(const Product &product,
                                      const QString  &styleSheet,
                                      QWidget        *parent = nullptr);

private:
    static QLabel *makeRow(const QString &labelText, const QString &value,
                           QWidget *parent);
};

#endif // PRODUCTDESCRIPTIONDIALOG_H
