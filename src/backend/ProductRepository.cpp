// ============================================================
// ProductRepository.cpp
// ============================================================

#include "ProductRepository.h"

#include <QFile>
#include <QTextStream>

ProductRepository::ProductRepository(const QString &filePath)
    : m_filePath(filePath)
{}

bool ProductRepository::load()
{
    m_products.clear();

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty())
            continue;

        Product p = Product::fromLine(line);
        if (!p.isValid())
            continue;

        // Ensure unique Product ID and Barcode as per Increment 2 requirements
        bool duplicate = false;
        for (const Product &existing : m_products) {
            if (existing.productId == p.productId || existing.barcode == p.barcode) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate)
            m_products.append(p);
    }

    return true;
}

bool ProductRepository::save()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;

    QTextStream out(&file);
    for (const Product &p : m_products) {
        out << p.toLine() << "\n";
    }
    return true;
}

bool ProductRepository::reduceStock(int productId, int quantity)
{
    if (quantity <= 0)
        return false;

    for (Product &p : m_products) {
        if (p.productId == productId) {
            if (p.availableQty >= quantity) {
                p.availableQty -= quantity;
                return true;
            }
            return false;
        }
    }
    return false;
}

std::optional<Product> ProductRepository::findByBarcode(const QString &barcode) const
{
    for (const Product &p : m_products) {
        if (p.barcode == barcode)
            return p;
    }
    return std::nullopt;
}

std::optional<Product> ProductRepository::findById(int productId) const
{
    for (const Product &p : m_products) {
        if (p.productId == productId)
            return p;
    }
    return std::nullopt;
}
