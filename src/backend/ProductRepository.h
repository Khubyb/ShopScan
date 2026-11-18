// ============================================================
// ProductRepository.h
// Loads and searches the Product.txt catalogue.
//
// Responsibilities (SRP):
//   • Read Product.txt from disk on demand
//   • Find a product by barcode (used after scanning)
//   • Find a product by ID
//   • Return the full catalogue list for the product browser
//
// Design (OCP):
//   Adding a new search criterion only requires a new findByXxx()
//   method – no existing code needs to change.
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
    /**
     * Constructs the repository with the given file path.
     * Call load() before using any find* methods.
     */
    explicit ProductRepository(const QString &filePath);

    /** (Re)loads all products from disk. Returns true on success. */
    bool load();

    /** Saves all products back to Product.txt. Returns true on success. */
    bool save();

    /** Reduces available stock for a product. Returns true if stock was sufficient. */
    bool reduceStock(int productId, int quantity);

    /** Returns the path set at construction. */
    QString filePath() const { return m_filePath; }

    /** Finds the first product whose barcode matches. */
    std::optional<Product> findByBarcode(const QString &barcode) const;

    /** Finds the first product with the given ID. */
    std::optional<Product> findById(int productId) const;

    /** Returns the full list (read-only). */
    const QList<Product> &all() const { return m_products; }

    /** Returns the number of products loaded. */
    int count() const { return m_products.size(); }

private:
    QString       m_filePath;
    QList<Product> m_products;
};

#endif // PRODUCTREPOSITORY_H
