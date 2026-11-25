#include "CashierDashboard.h"
#include "OrderSearchDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>

CashierDashboard::CashierDashboard(OrderPage            *orderPage,
                                   OrderRepository      *orderRepo,
                                   BillRepository       *billRepo,
                                   BillDetailRepository *billDetailRepo,
                                   ProductRepository    *productRepo,
                                   OrderEditor          *orderEditor,
                                   QWidget              *parent)
    : QWidget(parent)
    , m_orderPage(orderPage)
    , m_orderRepo(orderRepo)
    , m_billRepo(billRepo)
    , m_billDetailRepo(billDetailRepo)
    , m_productRepo(productRepo)
    , m_orderEditor(orderEditor)
{
    buildUi();
}

void CashierDashboard::buildUi()
{
    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(0);

    // Cashier Top Header
    QWidget *header = new QWidget;
    header->setStyleSheet("background-color: #0f172a; border-bottom: 1px solid #1e293b;");
    QHBoxLayout *hLay = new QHBoxLayout(header);
    hLay->setContentsMargins(20, 8, 20, 8);
    hLay->setSpacing(12);

    QLabel *tag = new QLabel("CASHIER POS TERMINAL");
    tag->setStyleSheet("color: #10b981; font-weight: bold; font-size: 13px; letter-spacing: 1px;");
    hLay->addWidget(tag);

    hLay->addStretch();

    QPushButton *searchOrderBtn = new QPushButton("Edit Orders");
    searchOrderBtn->setObjectName("primaryButton");
    searchOrderBtn->setMinimumHeight(34);
    searchOrderBtn->setMinimumWidth(120);
    searchOrderBtn->setCursor(Qt::PointingHandCursor);
    searchOrderBtn->setStyleSheet(
        "QPushButton { background-color: #0284c7; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 6px 16px; border: 1px solid #38bdf8; } "
        "QPushButton:hover { background-color: #0369a1; } QPushButton:pressed { background-color: #075985; }");
    connect(searchOrderBtn, &QPushButton::clicked, this, &CashierDashboard::onSearchAndEditOrders);
    hLay->addWidget(searchOrderBtn);

    mainLay->addWidget(header);

    if (m_orderPage) {
        mainLay->addWidget(m_orderPage, 1);
    }
}

void CashierDashboard::onSearchAndEditOrders()
{
    OrderSearchDialog dlg(m_orderRepo, m_billRepo, m_billDetailRepo, m_productRepo, m_orderEditor, this);
    if (dlg.exec() == QDialog::Accepted && dlg.shouldEditSelected()) {
        const QString orderId = dlg.selectedOrderIdForEdit();
        if (!orderId.isEmpty()) emit editOrderRequested(orderId);
    }
}

