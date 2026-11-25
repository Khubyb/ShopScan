// ============================================================
// Product.cpp
// ============================================================

#include "Product.h"

#include <QStringList>

Product Product::fromLine(const QString &rawLine)
{
    // Must end with '#' as per specification
    QString line = rawLine.trimmed();
    if (!line.endsWith('#'))
        return Product();
    line.chop(1);
    line = line.trimmed();

    const QStringList parts = line.split(' ', Qt::SkipEmptyParts);

    // At least 10 fields required
    if (parts.size() < 10)
        return Product();

    Product p;
    bool ok = false;

    p.productId = parts[0].toInt(&ok);
    if (!ok || p.productId <= 0) return Product();

    int fieldIdx = 1;

    // Check if Increment 3 format with 11+ parts:
    // Format A: productId categoryId barcode ...
    // Format B: productId barcode categoryId ...
    // Format C (legacy Increment 2): productId barcode ...
    if (parts.size() >= 11) {
        if (parts[1].length() == 2 && parts[2].length() == 6) {
            p.categoryId = parts[1];
            p.barcode    = parts[2];
            fieldIdx = 3;
        } else if (parts[1].length() == 6 && parts[2].length() == 2) {
            p.barcode    = parts[1];
            p.categoryId = parts[2];
            fieldIdx = 3;
        } else {
            p.categoryId = parts[1].left(2);
            p.barcode    = parts[2];
            fieldIdx = 3;
        }
    } else {
        // Legacy 10 fields
        p.barcode    = parts[1];
        p.categoryId = p.barcode.left(2);
        fieldIdx = 2;
    }

    if (p.barcode.length() != 6) return Product();
    if (p.categoryId.isEmpty()) p.categoryId = p.barcode.left(2);

    if (fieldIdx + 7 >= parts.size()) return Product();

    p.acronym         = parts[fieldIdx];
    if (p.acronym.isEmpty() || p.acronym.length() > 8) return Product();

    p.name            = parts[fieldIdx + 1];
    if (p.name.isEmpty()) return Product();

    p.unit            = parts[fieldIdx + 2].toLower();
    if (p.unit != "count" && p.unit != "weight") return Product();

    p.unitPrice       = parts[fieldIdx + 3].toDouble(&ok);
    if (!ok || p.unitPrice < 0.0) return Product();

    p.tax             = parts[fieldIdx + 4].toDouble(&ok);
    if (!ok || p.tax < 0.0) return Product();

    p.discount        = parts[fieldIdx + 5].toDouble(&ok);
    if (!ok || p.discount < 0.0) return Product();

    p.availableQty    = parts[fieldIdx + 6].toInt(&ok);
    if (!ok || p.availableQty < 0) return Product();

    p.barcodeFilePath = parts[fieldIdx + 7];

    if (!p.isValid()) return Product();

    return p;
}

QString Product::toLine() const
{
    QString catId = categoryId.trimmed();
    if (catId.length() != 2)
        catId = barcode.left(2);

    return QString("%1 %2 %3 %4 %5 %6 %7 %8 %9 %10 %11 #")
        .arg(productId)
        .arg(catId)
        .arg(barcode)
        .arg(acronym.left(8))
        .arg(name)
        .arg(unit.toLower())
        .arg(unitPrice,  0, 'f', 2)
        .arg(tax,        0, 'f', 2)
        .arg(discount,   0, 'f', 2)
        .arg(availableQty)
        .arg(barcodeFilePath.isEmpty() ? QString("barcodes/barcode_%1.png").arg(barcode) : barcodeFilePath);
}
