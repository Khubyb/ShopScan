#include "InventoryManager.h"

InventoryManager::InventoryManager(ProductRepository *repo)
    : m_repo(repo)
{}

QString InventoryManager::determineStockStatus(int quantity)
{
    if (quantity <= 0)
        return "Out of Stock";
    if (quantity <= LOW_STOCK_THRESHOLD)
        return "Low Stock";
    return "In Stock";
}

QList<InventoryItemView> InventoryManager::getAllItemsView(const QString &categoryFilter,
                                                          const QString &searchQuery) const
{
    QList<InventoryItemView> views;
    if (!m_repo)
        return views;

    const QString catFilter = categoryFilter.trimmed();
    const QString query = searchQuery.trimmed().toLower();

    for (const Product &p : m_repo->all()) {
        // Category filtering
        if (!catFilter.isEmpty() && catFilter != "All Categories") {
            if (p.categoryId != catFilter && !catFilter.startsWith(p.categoryId))
                continue;
        }

        // Search query filtering
        if (!query.isEmpty()) {
            bool matches = QString::number(p.productId).contains(query) ||
                            p.barcode.toLower().contains(query) ||
                            p.name.toLower().contains(query) ||
                            p.acronym.toLower().contains(query);
            if (!matches)
                continue;
        }

        InventoryItemView view;
        view.productId = p.productId;
        view.barcode = p.barcode;
        view.name = p.name;
        view.categoryId = p.categoryId;
        view.acronym = p.acronym;
        view.availableQty = p.availableQty;
        view.unitPrice = p.unitPrice;
        view.stockStatus = determineStockStatus(p.availableQty);

        views.append(view);
    }

    return views;
}

int InventoryManager::getLowStockCount() const
{
    if (!m_repo) return 0;
    int count = 0;
    for (const Product &p : m_repo->all()) {
        if (p.availableQty <= LOW_STOCK_THRESHOLD)
            count++;
    }
    return count;
}

int InventoryManager::getTotalProductCount() const
{
    return m_repo ? m_repo->count() : 0;
}

int InventoryManager::getTotalInventoryUnits() const
{
    if (!m_repo) return 0;
    int total = 0;
    for (const Product &p : m_repo->all()) {
        total += p.availableQty;
    }
    return total;
}

bool InventoryManager::adjustStock(int productId, int newQuantity, QString &errorMsg)
{
    if (!m_repo) {
        errorMsg = "Repository unavailable.";
        return false;
    }
    if (newQuantity < 0) {
        errorMsg = "Stock quantity cannot be negative.";
        return false;
    }
    if (!m_repo->updateStock(productId, newQuantity)) {
        errorMsg = "Product not found or failed to update file.";
        return false;
    }
    return true;
}

bool InventoryManager::addStock(int productId, int quantityToAdd, QString &errorMsg)
{
    if (!m_repo) {
        errorMsg = "Repository unavailable.";
        return false;
    }
    if (quantityToAdd <= 0) {
        errorMsg = "Restock quantity must be greater than zero.";
        return false;
    }
    if (!m_repo->addStock(productId, quantityToAdd)) {
        errorMsg = "Product not found or failed to update file.";
        return false;
    }
    return true;
}
