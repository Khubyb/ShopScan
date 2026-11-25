// ============================================================
// OrderEditor.h
// Logic for inspecting, validating and editing existing orders (Requirement 3)
// ============================================================

#ifndef ORDEREDITOR_H
#define ORDEREDITOR_H

#include "Order.h"
#include "OrderRepository.h"
#include "ProductRepository.h"
#include "BillRepository.h"
#include "BillDetailRepository.h"
#include "BillCalculator.h"

#include <QDate>
#include <QList>
#include <QString>
#include <optional>

class OrderEditor
{
public:
    OrderEditor(OrderRepository      *orderRepo,
                ProductRepository    *productRepo,
                BillRepository       *billRepo,
                BillDetailRepository *billDetailRepo);

    /**
     * Checks whether an order is eligible for editing.
     * Paid orders are only editable within 7 days and require manager approval.
     */
    bool canEditOrder(const Order &order, bool managerApproved, QString &reason) const;

    /**
     * Returns true if the order is paid and placed within 7 days.
     */
    bool isPaidWithin7Days(const Order &order) const;

    /**
     * Commits edits to an existing order:
     * - Adjusts inventory by the difference (new_qty - old_qty)
     * - Updates Order.txt
     * - Updates OrderDetail.txt
     * - Updates Bill.txt (recalculating totals)
     * - Updates BillDetail.txt
     */
    bool commitEdits(const QString            &orderId,
                     const QList<OrderDetail> &newDetails,
                     const QString            &customerName,
                     const QString            &customerContact,
                     const QString            &paymentMode,
                     const QString            &paymentMerchant,
                     double                    amountReceived,
                     double                    seasonalPercent,
                     double                    specialPercent,
                     QString                  &errorMsg);

private:
    OrderRepository      *m_orderRepo      = nullptr;
    ProductRepository    *m_productRepo    = nullptr;
    BillRepository       *m_billRepo       = nullptr;
    BillDetailRepository *m_billDetailRepo = nullptr;
};

#endif // ORDEREDITOR_H
