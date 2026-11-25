// ============================================================
// ProductRepository.h
// Loads, searches, and updates the Product.txt catalogue.
// ============================================================

#ifndef PRODUCTREPOSITORY_H
#define PRODUCTREPOSITORY_H

#include "Product.h"

#include <QList>
#include <QString>
#include <optional>

class ProductRepository
{
public:
    explicit ProductRepository(const QString &filePath);

    /** (Re)loads all products from disk. Returns true on success. */
    bool load();

    /** Saves all products back to Product.txt. Returns true on success. */
    bool save();

    /** Reduces available stock for a product. Returns true if stock was sufficient. */
    bool reduceStock(int productId, int quantity);

    /** Updates available stock directly to newQuantity. Returns true on success. */
    bool updateStock(int productId, int newQuantity);

    /** Adds stock quantity (restock). Returns true on success. */
    bool addStock(int productId, int quantityToAdd);

    /** Adds a new product. Returns true on success, false if duplicate ID or barcode. */
    bool addProduct(const Product &product);

    /** Updates an existing product. */
    bool updateProduct(int productId, const Product &product);

    /** Removes a product by ID. */
    bool deleteProduct(int productId);

    /** Returns the path set at construction. */
    QString filePath() const { return m_filePath; }

    /** Finds the first product whose barcode matches. */
    std::optional<Product> findByBarcode(const QString &barcode) const;

    /** Finds the first product with the given ID. */
    std::optional<Product> findById(int productId) const;

    /** Finds products by category ID. */
    QList<Product> findByCategory(const QString &categoryId) const;

    /** Checks whether a barcode already exists. */
    bool existsBarcode(const QString &barcode, int excludeProductId = 0) const;

    /** Generates the next available product ID. */
    int nextProductId() const;

    /** Returns the full list (read-only). */
    const QList<Product> &all() const { return m_products; }

    /** Returns the number of products loaded. */
    int count() const { return m_products.size(); }

private:
    QString        m_filePath;
    QList<Product> m_products;
};

#endif // PRODUCTREPOSITORY_H
