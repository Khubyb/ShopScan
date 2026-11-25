#ifndef MANAGERDASHBOARD_H
#define MANAGERDASHBOARD_H

#include "CategoryManager.h"
#include "CategoryRepository.h"
#include "InventoryManager.h"
#include "ProductRepository.h"
#include "SeasonManager.h"
#include "SeasonRepository.h"
#include "ReportRepository.h"
#include "OrderRepository.h"
#include "BillRepository.h"
#include "BillDetailRepository.h"
#include "OrderEditor.h"

#include <QWidget>

class QStackedWidget;
class QPushButton;
class CategoryManagementPage;
class InventoryPage;
class SeasonManagementPage;
class ReportsPage;
class QLabel;

class ManagerDashboard : public QWidget
{
    Q_OBJECT

public:
    explicit ManagerDashboard(CategoryManager       *catMgr,
                              CategoryRepository    *catRepo,
                              InventoryManager      *invMgr,
                              ProductRepository     *prodRepo,
                              SeasonManager         *seasonMgr,
                              SeasonRepository      *seasonRepo,
                              ReportRepository      *reportRepo,
                              OrderRepository       *orderRepo,
                              BillRepository        *billRepo,
                              BillDetailRepository  *billDetailRepo,
                              OrderEditor           *orderEditor,
                              const QString         &dataDir,
                              QWidget               *parent = nullptr);

    void refreshAll();

signals:
    void editOrderRequested(const QString &orderId);

public slots:
    void switchSection(int index);

private slots:
    void onSearchOrders();
    void onAddNewProduct();

private:
    void buildUi();
    QWidget *buildOverviewSection();

    CategoryManager       *m_catMgr        = nullptr;
    CategoryRepository    *m_catRepo       = nullptr;
    InventoryManager      *m_invMgr        = nullptr;
    ProductRepository     *m_prodRepo      = nullptr;
    SeasonManager         *m_seasonMgr     = nullptr;
    SeasonRepository      *m_seasonRepo    = nullptr;
    ReportRepository      *m_reportRepo    = nullptr;
    OrderRepository       *m_orderRepo     = nullptr;
    BillRepository        *m_billRepo      = nullptr;
    BillDetailRepository  *m_billDetailRepo= nullptr;
    OrderEditor           *m_orderEditor   = nullptr;
    QString                m_dataDir;

    // Sub-pages
    CategoryManagementPage *m_catPage    = nullptr;
    InventoryPage          *m_invPage    = nullptr;
    SeasonManagementPage   *m_seasonPage = nullptr;
    ReportsPage            *m_reportPage = nullptr;

    QStackedWidget        *m_stack       = nullptr;
    QList<QPushButton*>    m_navButtons;

    // KPI labels
    QLabel *m_kpiProducts    = nullptr;
    QLabel *m_kpiLowStock    = nullptr;
    QLabel *m_kpiSales       = nullptr;
    QLabel *m_kpiIncomplete  = nullptr;
    QLabel *m_kpiActiveSeason= nullptr;
};

#endif // MANAGERDASHBOARD_H
