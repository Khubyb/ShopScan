#ifndef CASHIERDASHBOARD_H
#define CASHIERDASHBOARD_H

#include "OrderPage.h"
#include "OrderRepository.h"
#include "BillRepository.h"
#include "BillDetailRepository.h"
#include "ProductRepository.h"
#include "OrderEditor.h"

#include <QWidget>

class QPushButton;
class QLabel;

class CashierDashboard : public QWidget
{
    Q_OBJECT

public:
    explicit CashierDashboard(OrderPage            *orderPage,
                              OrderRepository      *orderRepo,
                              BillRepository       *billRepo,
                              BillDetailRepository *billDetailRepo,
                              ProductRepository    *productRepo,
                              OrderEditor          *orderEditor,
                              QWidget              *parent = nullptr);

    OrderPage *orderPage() const { return m_orderPage; }

signals:
    void editOrderRequested(const QString &orderId);

private slots:
    void onSearchAndEditOrders();

private:
    void buildUi();

    OrderPage            *m_orderPage      = nullptr;
    OrderRepository      *m_orderRepo      = nullptr;
    BillRepository       *m_billRepo       = nullptr;
    BillDetailRepository *m_billDetailRepo = nullptr;
    ProductRepository    *m_productRepo    = nullptr;
    OrderEditor          *m_orderEditor    = nullptr;
};

#endif // CASHIERDASHBOARD_H
