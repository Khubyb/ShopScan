#ifndef INVENTORYMANAGER_H
#define INVENTORYMANAGER_H

#include "Product.h"
#include "ProductRepository.h"

#include <QList>
#include <QString>

struct InventoryItemView
{
    int productId = 0;
    QString barcode;
    QString name;
    QString categoryId;
    QString categoryName;
    QString acronym;
    int availableQty = 0;
    double unitPrice = 0.0;
    QString stockStatus; // "In Stock", "Low Stock", "Out of Stock"
};

class InventoryManager
{
public:
    explicit InventoryManager(ProductRepository *repo);

    static const int LOW_STOCK_THRESHOLD = 15;

    ProductRepository *repository() const { return m_repo; }

    QList<InventoryItemView> getAllItemsView(const QString &categoryFilter = QString(),
                                             const QString &searchQuery = QString()) const;

    int getLowStockCount() const;
    int getTotalProductCount() const;
    int getTotalInventoryUnits() const;

    bool adjustStock(int productId, int newQuantity, QString &errorMsg);
    bool addStock(int productId, int quantityToAdd, QString &errorMsg);

    static QString determineStockStatus(int quantity);

private:
    ProductRepository *m_repo = nullptr;
};

#endif // INVENTORYMANAGER_H
