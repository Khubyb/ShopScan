// ============================================================
// BillDetail.h
// Data model for line items stored in BillDetail.txt (Requirement 9)
//
// File format (space-separated, ends with #):
//   billId productAcronym unitPriceWithoutTax productQty lineDiscount #
//
// Example:
//   100000001 MILK1L 120.00 10 50.00 #
// ============================================================

#ifndef BILLDETAIL_H
#define BILLDETAIL_H

#include <QString>

class BillDetail
{
public:
    QString billId;              // 9-digit Bill ID
    QString productAcronym;      // max 8 characters
    double  unitPriceWithoutTax = 0.0;
    int     productQuantity     = 0;
    double  lineDiscount        = 0.0; // Total discount for this product line

    bool isValid() const
    {
        return billId.length() == 9 &&
               !productAcronym.trimmed().isEmpty() &&
               unitPriceWithoutTax >= 0.0 &&
               productQuantity > 0 &&
               lineDiscount >= 0.0;
    }

    static BillDetail fromLine(const QString &rawLine);
    QString toLine() const;
};

#endif // BILLDETAIL_H
