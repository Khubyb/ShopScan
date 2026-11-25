// ============================================================
// OrderRepository.h
// Saves, updates, and loads Orders and OrderDetails to/from disk.
// ============================================================

#ifndef ORDERREPOSITORY_H
#define ORDERREPOSITORY_H

#include "Order.h"

#include <QList>
#include <QString>
#include <optional>

class OrderRepository
{
public:
    explicit OrderRepository(const QString &orderFilePath,
                             const QString &orderDetailFilePath);

    // ── Write ────────────────────────────────────────────────
    /** Appends an order to Order.txt. Returns true on success. */
    bool saveOrder(const Order &order);

    /** Updates an existing order in Order.txt. Returns true on success. */
    bool updateOrder(const Order &order);

    /** Appends order-detail lines to OrderDetail.txt. Returns true on success. */
    bool saveDetails(const QList<OrderDetail> &details);

    /** Updates order-detail lines for an orderId. Returns true on success. */
    bool updateDetailsForOrder(const QString &orderId, const QList<OrderDetail> &details);

    // ── Read ─────────────────────────────────────────────────
    /** Loads all orders from Order.txt. */
    QList<Order> loadOrders() const;

    /** Finds an order by its 8-digit orderId. */
    std::optional<Order> findOrderById(const QString &orderId) const;

    /** Loads all order-details from OrderDetail.txt. */
    QList<OrderDetail> loadDetails() const;

    /** Loads order-details matching a specific orderId. */
    QList<OrderDetail> loadDetailsForOrder(const QString &orderId) const;

    QString orderPath() const { return m_orderPath; }
    QString detailPath() const { return m_detailPath; }

private:
    QString m_orderPath;
    QString m_detailPath;
};

#endif // ORDERREPOSITORY_H
