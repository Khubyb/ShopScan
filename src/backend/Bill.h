// ============================================================
// Bill.h
// Data model for a Bill and its line-items.
//
// Responsibilities (SRP):
//   • Hold the computed bill totals and per-item rows
//   • Parse / serialise to Bill.txt format
//
// Bill.txt format (one bill per line, ends with #):
//   billId customerName orderId numItems
//   [acronym unitPrice discount qty | ...repeated per item...]
//   totalWithoutTax totalTax totalDiscount totalPayable paymentStatus #
//
// Items within a bill line are separated by '|'.
// Individual fields within each item are separated by ' '.
// ============================================================

#ifndef BILL_H
#define BILL_H

#include <QList>
#include <QString>

// ── BillItem ─────────────────────────────────────────────────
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

    // Serialise to the |-delimited section inside a Bill.txt line
    QString toField() const;
    static BillItem fromField(const QString &field);
};

// ── Bill ─────────────────────────────────────────────────────
struct Bill
{
    QString         billId;         // 9-digit unique ID
    QString         customerName;
    QString         orderId;        // links to Order.txt
    QList<BillItem> items;

    double totalWithoutTax = 0.0;
    double totalTax        = 0.0;
    double totalDiscount   = 0.0;
    double totalPayable    = 0.0;
    QString paymentStatus;          // mirrors order status

    bool isValid() const
    {
        return billId.length() == 9 &&
               orderId.length() == 8 &&
               !customerName.trimmed().isEmpty() &&
               !items.isEmpty() &&
               totalWithoutTax >= 0.0 &&
               totalTax >= 0.0 &&
               totalDiscount >= 0.0 &&
               totalPayable >= 0.0 &&
               !paymentStatus.trimmed().isEmpty();
    }

    /** Recalculates all totals from the item list (needs per-unit tax). */
    void recalculate(const QList<double> &taxPerItem);

    /** Serialise to one Bill.txt line (trailing '#' included). */
    QString toLine() const;

    /** Parse one Bill.txt line. */
    static Bill fromLine(const QString &line);

    /** Generate a unique 9-digit bill ID. */
    static QString generateId();
};

#endif // BILL_H
