#include "ManagerDashboard.h"
#include "CategoryManagementPage.h"
#include "InventoryPage.h"
#include "SeasonManagementPage.h"
#include "ReportsPage.h"
#include "ProductFormDialog.h"
#include "OrderSearchDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QFrame>

ManagerDashboard::ManagerDashboard(CategoryManager       *catMgr,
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
                                   QWidget               *parent)
    : QWidget(parent)
    , m_catMgr(catMgr)
    , m_catRepo(catRepo)
    , m_invMgr(invMgr)
    , m_prodRepo(prodRepo)
    , m_seasonMgr(seasonMgr)
    , m_seasonRepo(seasonRepo)
    , m_reportRepo(reportRepo)
    , m_orderRepo(orderRepo)
    , m_billRepo(billRepo)
    , m_billDetailRepo(billDetailRepo)
    , m_orderEditor(orderEditor)
    , m_dataDir(dataDir)
{
    buildUi();
}

void ManagerDashboard::buildUi()
{
    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(0);

    // Top Manager Navigation Bar
    QWidget *navBar = new QWidget;
    navBar->setStyleSheet("background-color: #0f172a; border-bottom: 1px solid #1e293b;");
    QHBoxLayout *navLay = new QHBoxLayout(navBar);
    navLay->setContentsMargins(20, 10, 20, 10);
    navLay->setSpacing(8);

    QLabel *mgrTitle = new QLabel("MANAGER CONTROL CENTER");
    mgrTitle->setStyleSheet("color: #38bdf8; font-weight: bold; font-size: 14px; letter-spacing: 1px; margin-right: 12px;");
    navLay->addWidget(mgrTitle);

    QStringList navItems = {
        "Overview",
        "Categories",
        "Inventory",
        "Seasons",
        "Reports"
    };

    for (int i = 0; i < navItems.size(); ++i) {
        QPushButton *btn = new QPushButton(navItems[i]);
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setMinimumHeight(34);
        btn->setStyleSheet(
            "QPushButton { background: transparent; color: #94a3b8; border: none; font-weight: 600; padding: 6px 14px; border-radius: 6px; } "
            "QPushButton:hover { background-color: #1e293b; color: #f8fafc; } "
            "QPushButton:checked { background-color: #0284c7; color: #ffffff; }");
        connect(btn, &QPushButton::clicked, this, [this, i]{ switchSection(i); });
        m_navButtons.append(btn);
        navLay->addWidget(btn);
    }

    navLay->addStretch();

    QPushButton *searchOrderBtn = new QPushButton("Edit Orders");
    searchOrderBtn->setMinimumHeight(34);
    searchOrderBtn->setCursor(Qt::PointingHandCursor);
    searchOrderBtn->setStyleSheet(
        "QPushButton { background-color: #0284c7; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #38bdf8; } "
        "QPushButton:hover { background-color: #0369a1; } QPushButton:pressed { background-color: #075985; }");
    connect(searchOrderBtn, &QPushButton::clicked, this, &ManagerDashboard::onSearchOrders);
    navLay->addWidget(searchOrderBtn);

    mainLay->addWidget(navBar);

    // Stacked pages
    m_stack = new QStackedWidget(this);

    m_stack->addWidget(buildOverviewSection()); // Index 0

    m_catPage = new CategoryManagementPage(m_catMgr, m_catRepo, m_prodRepo, this);
    m_stack->addWidget(m_catPage);             // Index 1

    m_invPage = new InventoryPage(m_invMgr, m_catRepo, m_prodRepo, m_dataDir, this);
    m_stack->addWidget(m_invPage);             // Index 2

    m_seasonPage = new SeasonManagementPage(m_seasonMgr, m_seasonRepo, this);
    m_stack->addWidget(m_seasonPage);          // Index 3

    m_reportPage = new ReportsPage(m_reportRepo, this);
    m_stack->addWidget(m_reportPage);          // Index 4

    mainLay->addWidget(m_stack, 1);

    switchSection(0);
}

QWidget *ManagerDashboard::buildOverviewSection()
{
    QWidget *sec = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(sec);
    lay->setSpacing(20);
    lay->setContentsMargins(28, 28, 28, 28);

    QLabel *hdr = new QLabel("Overview");
    hdr->setObjectName("pageTitle");
    lay->addWidget(hdr);

    // 4 KPI Summary Cards — fixed to show full text with word wrap
    QGridLayout *kpiGrid = new QGridLayout;
    kpiGrid->setSpacing(16);

    auto makeKpi = [](const QString &title, QLabel *&valLbl, const QString &color) -> QWidget* {
        QWidget *card = new QWidget;
        card->setStyleSheet(QString("background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; padding: 16px;"));
        card->setMinimumWidth(160);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        card->setMinimumHeight(100);
        QVBoxLayout *cl = new QVBoxLayout(card);
        cl->setSpacing(4);
        cl->setContentsMargins(12, 12, 12, 12);
        QLabel *tl = new QLabel(title);
        tl->setStyleSheet("color: #64748b; font-size: 12px; font-weight: 600;");
        tl->setWordWrap(true);
        tl->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        valLbl = new QLabel("0");
        valLbl->setStyleSheet(QString("color: %1; font-size: 22px; font-weight: bold;").arg(color));
        valLbl->setWordWrap(true);
        valLbl->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        cl->addWidget(tl);
        cl->addWidget(valLbl);
        return card;
    };

    kpiGrid->addWidget(makeKpi("Active Products", m_kpiProducts, "#0284c7"), 0, 0);
    kpiGrid->addWidget(makeKpi("Low Stock", m_kpiLowStock, "#dc2626"), 0, 1);
    kpiGrid->addWidget(makeKpi("Revenue", m_kpiSales, "#16a34a"), 0, 2);
    kpiGrid->addWidget(makeKpi("Pending Orders", m_kpiIncomplete, "#d97706"), 0, 3);

    lay->addLayout(kpiGrid);

    // Keep the dashboard shortcut limited to the common product action.
    QPushButton *newProdBtn = new QPushButton("+ Add New Product");
    newProdBtn->setObjectName("primaryButton");
    newProdBtn->setMinimumHeight(44);
    connect(newProdBtn, &QPushButton::clicked, this, &ManagerDashboard::onAddNewProduct);
    lay->addWidget(newProdBtn, 0, Qt::AlignLeft);

    // Season notice
    m_kpiActiveSeason = new QLabel;
    m_kpiActiveSeason->setStyleSheet("background-color: #f0fdf4; color: #15803d; border: 1px solid #bbf7d0; border-radius: 8px; padding: 12px; font-weight: 500; font-size: 13px; margin-top: 10px;");
    lay->addWidget(m_kpiActiveSeason);

    lay->addStretch();
    return sec;
}

void ManagerDashboard::switchSection(int index)
{
    if (index < 0 || index >= m_stack->count()) return;
    m_stack->setCurrentIndex(index);

    for (int i = 0; i < m_navButtons.size(); ++i) {
        m_navButtons[i]->setChecked(i == index);
    }

    refreshAll();
}

void ManagerDashboard::refreshAll()
{
    if (m_prodRepo) m_prodRepo->load();
    if (m_catRepo) m_catRepo->load();
    if (m_seasonRepo) m_seasonRepo->load();

    // Update KPIs
    if (m_invMgr) {
        m_kpiProducts->setText(QString::number(m_invMgr->getTotalProductCount()));
        m_kpiLowStock->setText(QString::number(m_invMgr->getLowStockCount()));
    }

    if (m_reportRepo) {
        double compSum = 0.0;
        auto compOrders = m_reportRepo->getCompletedOrders(compSum);
        m_kpiSales->setText(QString("PKR %1").arg(compSum, 0, 'f', 2));

        double incompSum = 0.0;
        auto incompOrders = m_reportRepo->getIncompleteOrders(incompSum);
        m_kpiIncomplete->setText(QString("%1").arg(incompOrders.size()));
    }

    if (m_seasonMgr) {
        const double disc = m_seasonMgr->getActiveSeasonalDiscountPercentage();
        if (disc > 0.0) {
            m_kpiActiveSeason->setText(QString("Seasonal Campaign Active: <b>%1% discount</b> automatically applies to all new bills today.").arg(disc, 0, 'f', 1));
        } else {
            m_kpiActiveSeason->setText("No seasonal discount is active for today. You can activate one under 'Discounts & Seasons'.");
        }
    }

    // Refresh active page
    const int cur = m_stack->currentIndex();
    if (cur == 1 && m_catPage) m_catPage->refresh();
    else if (cur == 2 && m_invPage) m_invPage->refresh();
    else if (cur == 3 && m_seasonPage) m_seasonPage->refresh();
    else if (cur == 4 && m_reportPage) m_reportPage->refresh();
}

void ManagerDashboard::onSearchOrders()
{
    OrderSearchDialog dlg(m_orderRepo, m_billRepo, m_billDetailRepo, m_prodRepo, m_orderEditor, this);
    if (dlg.exec() == QDialog::Accepted && dlg.shouldEditSelected()) {
        emit editOrderRequested(dlg.selectedOrderIdForEdit());
    }
}

void ManagerDashboard::onAddNewProduct()
{
    ProductFormDialog dlg(m_prodRepo, m_catRepo, m_dataDir, nullptr, this);
    if (dlg.exec() == QDialog::Accepted) {
        refreshAll();
    }
}
