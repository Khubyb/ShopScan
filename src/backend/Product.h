// ============================================================
// Product.h
// Data model for a single product loaded from Product.txt
//
// Responsibilities (SRP):
//   • Hold all product attributes as defined in the spec
//   • Provide a static factory method to parse one line of Product.txt
//   • Provide a method to serialise back to the file format
//
// File format (space-separated, ends with #):
//   productId barcode acronym name unit unitPrice tax discount availableQty barcodeFilePath #
// ============================================================

#ifndef PRODUCT_H
#define PRODUCT_H

#include <QString>

class Product
{
public:
    // ── Attributes ──────────────────────────────────────────
    int     productId       = 0;
    QString categoryId;         // 2-digit category ID (Increment 3)
    QString barcode;            // the 6-digit barcode string (CCPPPP)
    QString acronym;            // max 8 characters
    QString name;
    QString unit;               // "count" or "weight"
    double  unitPrice       = 0.0;
    double  tax             = 0.0;   // amount in PKR per unit
    double  discount        = 0.0;   // per unit
    int     availableQty    = 0;
    QString barcodeFilePath;

    // ── Validity ────────────────────────────────────────────
    bool isValid() const
    {
        return productId > 0 &&
               !barcode.isEmpty() && barcode.length() == 6 &&
               !name.trimmed().isEmpty() &&
               !acronym.trimmed().isEmpty() && acronym.length() <= 8 &&
               (unit.trimmed().toLower() == "count" || unit.trimmed().toLower() == "weight") &&
               unitPrice >= 0.0 &&
               tax >= 0.0 &&
               discount >= 0.0 &&
               availableQty >= 0;
    }

    // ── Serialisation ───────────────────────────────────────
    /**
     * Parse one line from Product.txt.
     * Returns an invalid Product (isValid() == false) on parse failure.
     * The trailing '#' is stripped before parsing.
     */
    static Product fromLine(const QString &line);

    /**
     * Serialise to one Product.txt line (trailing '#' included).
     */
    QString toLine() const;
};

#endif // PRODUCT_H
