// ============================================================
// Order.h
// Data models for Order, OrderDetail, and their line-items.
//
// Responsibilities (SRP):
//   • Hold Order and OrderDetail attribute sets
//   • Parse / serialise to Order.txt and OrderDetail.txt formats
//
// Order.txt line format (space-separated, ends with #):
//   orderId orderDate orderTime customerName customerContact
//   status paymentAmount paymentMode paymentMerchant #
//
// OrderDetail.txt line format (space-separated, ends with #):
//   orderId productId barcode quantity #
//
// Note: customerContact is optional. We store it as an empty string
//       when absent and write it as "-" in the file so the column
//       count stays constant and parsing is unambiguous.
// ============================================================

#ifndef ORDER_H
#define ORDER_H

#include <QList>
#include <QString>

// ── OrderDetail ─────────────────────────────────────────────
struct OrderDetail
{
    QString orderId;
    int     productId   = 0;
    QString barcode;
    int     quantity    = 0;

    bool isValid() const
    {
        return orderId.length() == 8 && productId > 0 && !barcode.isEmpty() && quantity > 0;
    }

    static OrderDetail fromLine(const QString &line);
    QString            toLine()  const;
};

// ── Order ───────────────────────────────────────────────────
struct Order
{
    // 8-digit ID; last two digits = day of month
    QString orderId;
    QString orderDate;          // e.g. "2026-11-16"
    QString orderTime;          // e.g. "14:32:00"
    QString customerName;
    QString customerContact;    // optional; stored as "-" when empty
    QString status;             // in-progress | on-hold | paid | archived
    double  paymentAmount = 0.0;
    QString paymentMode;        // cash | card | wallet
    QString paymentMerchant;    // e.g. "ABL", "JazzCash"

    bool isValid() const
    {
        const QString s = status.trimmed().toLower();
        const QString m = paymentMode.trimmed().toLower();
        const bool validStatus = (s == "in-progress" || s == "on-hold" || s == "paid" || s == "archived");
        const bool validMode   = (m == "cash" || m == "card" || m == "wallet");

        return orderId.length() == 8 &&
               !customerName.trimmed().isEmpty() &&
               validStatus &&
               validMode &&
               paymentAmount >= 0.0 &&
               !paymentMerchant.trimmed().isEmpty();
    }

    static Order fromLine(const QString &line);
    QString      toLine()  const;

    // A customer name may contain only letters and spaces, and at least one
    // letter (a name made of spaces only, or with digits / symbols, is rejected).
    static bool isValidCustomerName(const QString &name);

    // Helper: generate a new unique 8-digit order ID.
    // The last two digits encode the current day of month (DD).
    static QString generateId(int dayOfMonth);
};

#endif // ORDER_H
