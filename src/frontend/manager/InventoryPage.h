#ifndef INVENTORYPAGE_H
#define INVENTORYPAGE_H

#include "InventoryManager.h"
#include "CategoryRepository.h"
#include "ProductRepository.h"

#include <QWidget>

class QTableWidget;
class QComboBox;
class QLineEdit;
class QLabel;

class InventoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit InventoryPage(InventoryManager   *invMgr,
                           CategoryRepository *catRepo,
                           ProductRepository  *prodRepo,
                           const QString      &dataDir,
                           QWidget            *parent = nullptr);

    void refresh();

private slots:
    void onCategoryFilterChanged(int index);
    void onSearchChanged(const QString &text);
    void onAddStock();
    void onCorrectStock();
    void onAddNewProduct();
    void onEditSelectedProduct();

private:
    void buildUi();

    InventoryManager   *m_invMgr   = nullptr;
    CategoryRepository *m_catRepo  = nullptr;
    ProductRepository  *m_prodRepo = nullptr;
    QString             m_dataDir;

    QComboBox    *m_categoryFilter = nullptr;
    QLineEdit    *m_searchEdit     = nullptr;
    QTableWidget *m_table          = nullptr;

    QLabel       *m_lowStockBadge  = nullptr;
    QLabel       *m_totalUnitsLbl  = nullptr;
    QLabel       *m_countLbl       = nullptr;
};

#endif // INVENTORYPAGE_H
