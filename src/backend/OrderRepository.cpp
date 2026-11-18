// ============================================================
// OrderRepository.cpp
// ============================================================

#include "OrderRepository.h"

#include <QFile>
#include <QTextStream>

OrderRepository::OrderRepository(const QString &orderFilePath,
                                 const QString &orderDetailFilePath)
    : m_orderPath(orderFilePath)
    , m_detailPath(orderDetailFilePath)
{}

bool OrderRepository::saveOrder(const Order &order)
{
    // Avoid writing duplicate entries for the same orderId
    const QList<Order> existing = loadOrders();
    for (const Order &o : existing) {
        if (o.orderId == order.orderId)
            return true;
    }

    QFile file(m_orderPath);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return false;

    QTextStream out(&file);
    out << order.toLine() << "\n";
    return true;
}

bool OrderRepository::saveDetails(const QList<OrderDetail> &details)
{
    if (details.isEmpty())
        return true;

    // Check if details for this orderId already exist
    const QString orderId = details.first().orderId;
    const QList<OrderDetail> existing = loadDetailsForOrder(orderId);
    if (!existing.isEmpty())
        return true;

    QFile file(m_detailPath);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return false;

    QTextStream out(&file);
    for (const OrderDetail &d : details)
        out << d.toLine() << "\n";

    return true;
}

QList<Order> OrderRepository::loadOrders() const
{
    QList<Order> result;

    QFile file(m_orderPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return result;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        Order o = Order::fromLine(line);
        if (o.isValid())
            result.append(o);
    }
    return result;
}

QList<OrderDetail> OrderRepository::loadDetails() const
{
    QList<OrderDetail> result;

    QFile file(m_detailPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return result;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        OrderDetail d = OrderDetail::fromLine(line);
        if (d.isValid())
            result.append(d);
    }
    return result;
}

QList<OrderDetail> OrderRepository::loadDetailsForOrder(const QString &orderId) const
{
    QList<OrderDetail> result;
    for (const OrderDetail &d : loadDetails()) {
        if (d.orderId == orderId)
            result.append(d);
    }
    return result;
}
