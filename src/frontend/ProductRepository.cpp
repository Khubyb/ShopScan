// ============================================================
// ProductRepository.cpp
// ============================================================

#include "ProductRepository.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

ProductRepository::ProductRepository(const QString &filePath)
    : m_filePath(filePath)
{}

bool ProductRepository::load()
{
    m_products.clear();

    if (!QFile::exists(m_filePath)) {
        const QStringList candidates = {
            m_filePath,
            QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../data/Product.txt"),
            QDir::cleanPath(QCoreApplication::applicationDirPath() + "/data/Product.txt"),
            QDir::cleanPath(QDir::currentPath() + "/data/Product.txt"),
            "data/Product.txt",
            "Product.txt"
        };
        for (const QString &c : candidates) {
            if (QFile::exists(c)) {
                m_filePath = c;
                break;
            }
        }
    }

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

        // Ensure unique Product ID and Barcode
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

bool ProductRepository::updateStock(int productId, int newQuantity)
{
    if (newQuantity < 0)
        return false;

    for (Product &p : m_products) {
        if (p.productId == productId) {
            p.availableQty = newQuantity;
            return save();
        }
    }
    return false;
}

bool ProductRepository::addStock(int productId, int quantityToAdd)
{
    if (quantityToAdd <= 0)
        return false;

    for (Product &p : m_products) {
        if (p.productId == productId) {
            p.availableQty += quantityToAdd;
            return save();
        }
    }
    return false;
}

bool ProductRepository::addProduct(const Product &product)
{
    if (!product.isValid())
        return false;

    if (existsBarcode(product.barcode))
        return false;

    if (findById(product.productId).has_value())
        return false;

    m_products.append(product);
    return save();
}

bool ProductRepository::updateProduct(int productId, const Product &product)
{
    if (!product.isValid())
        return false;

    for (int i = 0; i < m_products.size(); ++i) {
        if (m_products[i].productId == productId) {
            if (existsBarcode(product.barcode, productId))
                return false;

            m_products[i] = product;
            return save();
        }
    }
    return false;
}

bool ProductRepository::deleteProduct(int productId)
{
    for (int i = 0; i < m_products.size(); ++i) {
        if (m_products[i].productId == productId) {
            m_products.removeAt(i);
            return save();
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

QList<Product> ProductRepository::findByCategory(const QString &categoryId) const
{
    QList<Product> list;
    const QString cat = categoryId.trimmed();
    for (const Product &p : m_products) {
        if (p.categoryId == cat || p.barcode.startsWith(cat))
            list.append(p);
    }
    return list;
}

bool ProductRepository::existsBarcode(const QString &barcode, int excludeProductId) const
{
    for (const Product &p : m_products) {
        if (p.productId != excludeProductId && p.barcode == barcode)
            return true;
    }
    return false;
}

int ProductRepository::nextProductId() const
{
    int maxId = 100;
    for (const Product &p : m_products) {
        if (p.productId > maxId)
            maxId = p.productId;
    }
    return maxId + 1;
}
