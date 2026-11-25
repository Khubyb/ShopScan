#ifndef ORDERSEARCHDIALOG_H
#define ORDERSEARCHDIALOG_H

#include "Order.h"
#include "OrderRepository.h"
#include "BillRepository.h"
#include "BillDetailRepository.h"
#include "ProductRepository.h"
#include "OrderEditor.h"

#include <QDialog>
#include <QList>

class QLineEdit;
class QTableWidget;
class QLabel;

class OrderSearchDialog : public QDialog
{
    Q_OBJECT

public:
    explicit OrderSearchDialog(OrderRepository      *orderRepo,
                               BillRepository       *billRepo,
                               BillDetailRepository *billDetailRepo,
                               ProductRepository    *productRepo,
                               OrderEditor          *editor,
                               QWidget              *parent = nullptr);

    QString selectedOrderIdForEdit() const { return m_editOrderId; }
    bool shouldEditSelected() const { return m_shouldEdit; }

private slots:
    void onSearchChanged(const QString &text);
    void onEditClicked();
    void onViewBillClicked();

private:
    void populateTable(const QString &filter = QString());

    OrderRepository      *m_orderRepo      = nullptr;
    BillRepository       *m_billRepo       = nullptr;
    BillDetailRepository *m_billDetailRepo = nullptr;
    ProductRepository    *m_productRepo    = nullptr;
    OrderEditor          *m_editor         = nullptr;

    QLineEdit    *m_searchEdit = nullptr;
    QTableWidget *m_table      = nullptr;
    QLabel       *m_statusMsg  = nullptr;

    QList<Order>  m_filteredOrders;
    QString       m_editOrderId;
    bool          m_shouldEdit = false;
};

#endif // ORDERSEARCHDIALOG_H
