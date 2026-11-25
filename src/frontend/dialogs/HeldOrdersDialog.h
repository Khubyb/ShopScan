#ifndef HELDORDERSDIALOG_H
#define HELDORDERSDIALOG_H

#include "Order.h"
#include "OrderRepository.h"

#include <QDialog>
#include <QList>

class QTableWidget;
class QLabel;

class HeldOrdersDialog : public QDialog
{
    Q_OBJECT

public:
    explicit HeldOrdersDialog(OrderRepository *orderRepo, QWidget *parent = nullptr);

    QString selectedOrderId() const { return m_selectedOrderId; }

private slots:
    void onResumeClicked();
    void onTableDoubleClicked(int row, int col);

private:
    void loadHeldOrders();

    OrderRepository *m_orderRepo = nullptr;
    QTableWidget    *m_table     = nullptr;
    QLabel          *m_emptyLbl  = nullptr;
    QString          m_selectedOrderId;
    QList<Order>     m_heldOrders;
};

#endif // HELDORDERSDIALOG_H
