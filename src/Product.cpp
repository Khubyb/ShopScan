// ============================================================
// Product.cpp
// ============================================================

#include "Product.h"

#include <QStringList>

Product Product::fromLine(const QString &rawLine)
{
    // Must end with '#' as per Increment 2 specification (Requirement 4)
    QString line = rawLine.trimmed();
    if (!line.endsWith('#'))
        return Product();
    line.chop(1);
    line = line.trimmed();

    // Fields are separated by spaces:
    // productId barcode acronym name unit unitPrice tax discount availableQty barcodeFilePath #
    const QStringList parts = line.split(' ', Qt::SkipEmptyParts);

    // Exactly 10 fields required
    if (parts.size() < 10)
        return Product();

    Product p;
    bool ok = false;

    p.productId       = parts[0].toInt(&ok);
    if (!ok || p.productId <= 0) return Product();

    p.barcode         = parts[1];
    if (p.barcode.length() != 6) return Product();

    p.acronym         = parts[2];
    if (p.acronym.isEmpty() || p.acronym.length() > 8) return Product();

    p.name            = parts[3];
    if (p.name.isEmpty()) return Product();

    p.unit            = parts[4].toLower();
    if (p.unit != "count" && p.unit != "weight") return Product();

    p.unitPrice       = parts[5].toDouble(&ok);
    if (!ok || p.unitPrice < 0.0) return Product();

    p.tax             = parts[6].toDouble(&ok);
    if (!ok || p.tax < 0.0) return Product();

    p.discount        = parts[7].toDouble(&ok);
    if (!ok || p.discount < 0.0) return Product();

    p.availableQty    = parts[8].toInt(&ok);
    if (!ok || p.availableQty < 0) return Product();

    p.barcodeFilePath = parts[9];

    if (!p.isValid()) return Product();

    return p;
}

QString Product::toLine() const
{
    return QString("%1 %2 %3 %4 %5 %6 %7 %8 %9 %10 #")
        .arg(productId)
        .arg(barcode)
        .arg(acronym.left(8))
        .arg(name)
        .arg(unit.toLower())
        .arg(unitPrice,  0, 'f', 2)
        .arg(tax,        0, 'f', 2)
        .arg(discount,   0, 'f', 2)
        .arg(availableQty)
        .arg(barcodeFilePath);
}
