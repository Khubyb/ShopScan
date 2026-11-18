// ============================================================
// BillDialog.h
// Read-only dialog that displays a formatted bill.
//
// Responsibilities (SRP):
//   • Show a complete bill in a readable receipt-style layout
//   • Nothing else: saving the order and the bill is done by the
//     "Complete Order" action of the order page.
// ============================================================

#ifndef BILLDIALOG_H
#define BILLDIALOG_H

#include "Bill.h"
#include "Product.h"

#include <QDialog>
#include <QList>

class BillDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @param bill        The computed bill to display.
     * @param products    The products in the bill (same order as bill.items).
     * @param styleSheet  Current app stylesheet for consistent look.
     * @param parent      Parent widget.
     */
    explicit BillDialog(const Bill           &bill,
                        const QList<Product> &products,
                        const QString        &styleSheet,
                        QWidget              *parent = nullptr);

private:
    void buildUi(const Bill &bill, const QList<Product> &products);
};

#endif // BILLDIALOG_H
