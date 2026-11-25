// ============================================================
// Bill.h
// Data model for a Bill (Requirement 8)
//
// File format (14 space-separated fields, ends with #):
//   1. Bill ID (9 digits)
//   2. Customer Name (spaces stored as '_')
//   3. Order ID (8 digits)
//   4. Total without tax
//   5. Total tax
//   6. Total applicable product discount
//   7. Total payable bill
//   8. Amount received
//   9. Balance returned
//   10. Payment status
//   11. Seasonal discount
//   12. Special discount
//   13. Bill date (YYYY-MM-DD)
//   14. Bill time (HH:MM:SS)
// ============================================================

#ifndef BILL_H
#define BILL_H

#include <QList>
#include <QString>

// ── BillItem (used for in-memory invoice generation and calculation) ─────
struct BillItem
{
    QString acronym;
    double  unitPrice   = 0.0;   // without tax
    double  discount    = 0.0;   // per unit
    int     quantity    = 0;
    double  lineTotal   = 0.0;   // quantity * (unitPrice - discount)

    bool isValid() const
    {
        return !acronym.trimmed().isEmpty() &&
               acronym.length() <= 8 &&
               unitPrice >= 0.0 &&
               discount >= 0.0 &&
               quantity >= 1;
    }

    QString toField() const;
    static BillItem fromField(const QString &field);
};

// ── Bill ─────────────────────────────────────────────────────
struct Bill
{
    QString         billId;           // 9-digit unique ID
    QString         customerName;
    QString         orderId;          // 8-digit links to Order.txt
    QList<BillItem> items;            // line items

    double totalWithoutTax  = 0.0;
    double totalTax         = 0.0;
    double totalDiscount    = 0.0;    // total product-level discount
    double totalPayable     = 0.0;
    double amountReceived   = 0.0;
    double balanceReturned  = 0.0;
    QString paymentStatus;            // paid | on-hold | in-progress | archived

    double seasonalDiscount = 0.0;
    double specialDiscount  = 0.0;

    QString billDate;                 // YYYY-MM-DD
    QString billTime;                 // HH:MM:SS

    bool isValid() const
    {
        return billId.length() == 9 &&
               orderId.length() == 8 &&
               !customerName.trimmed().isEmpty() &&
               totalWithoutTax >= 0.0 &&
               totalTax >= 0.0 &&
               totalDiscount >= 0.0 &&
               totalPayable >= 0.0 &&
               !paymentStatus.trimmed().isEmpty();
    }

    /** Recalculates totals from items and discounts. */
    void recalculate(const QList<double> &taxPerItem, double seasonalAmt = 0.0, double specialAmt = 0.0);

    /** Serialise to one Bill.txt line (14 fields, trailing '#' included). */
    QString toLine() const;

    /** Parse one Bill.txt line (supports both 14-field format and legacy). */
    static Bill fromLine(const QString &line);

    /** Generate a unique 9-digit bill ID. */
    static QString generateId();
};

#endif // BILL_H
