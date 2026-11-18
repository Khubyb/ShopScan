// ============================================================
// OrderRepository.h
// Saves and loads Orders and OrderDetails to/from disk.
//
// Responsibilities (SRP):
//   • Append a new Order record to Order.txt
//   • Append new OrderDetail records to OrderDetail.txt
//   • Load all Orders and all OrderDetails when needed
//
// Design (OCP):
//   New search or filter criteria can be added without changing
//   existing save/load methods.
// ============================================================

#ifndef ORDERREPOSITORY_H
#define ORDERREPOSITORY_H

#include "Order.h"

#include <QList>
#include <QString>

class OrderRepository
{
public:
    /**
     * Constructs the repository with paths to Order.txt and OrderDetail.txt.
     */
    explicit OrderRepository(const QString &orderFilePath,
                             const QString &orderDetailFilePath);

    // ── Write ────────────────────────────────────────────────
    /** Appends an order to Order.txt. Returns true on success. */
    bool saveOrder(const Order &order);

    /** Appends order-detail lines to OrderDetail.txt. Returns true on success. */
    bool saveDetails(const QList<OrderDetail> &details);

    // ── Read ─────────────────────────────────────────────────
    /** Loads all orders from Order.txt. */
    QList<Order> loadOrders() const;

    /** Loads all order-details from OrderDetail.txt. */
    QList<OrderDetail> loadDetails() const;

    /** Loads order-details matching a specific orderId. */
    QList<OrderDetail> loadDetailsForOrder(const QString &orderId) const;

private:
    QString m_orderPath;
    QString m_detailPath;
};

#endif // ORDERREPOSITORY_H
