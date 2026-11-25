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
    // A held order can later be paid; replace its record instead of leaving stale status rows.
    if (findOrderById(order.orderId).has_value())
        return updateOrder(order);

    QFile file(m_orderPath);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return false;

    QTextStream out(&file);
    out << order.toLine() << "\n";
    return true;
}

bool OrderRepository::updateOrder(const Order &order)
{
    QList<Order> list = loadOrders();
    bool found = false;
    for (int i = 0; i < list.size(); ++i) {
        if (list[i].orderId == order.orderId) {
            list[i] = order;
            found = true;
            break;
        }
    }
    if (!found)
        list.append(order);

    QFile file(m_orderPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;

    QTextStream out(&file);
    for (const Order &o : list) {
        out << o.toLine() << "\n";
    }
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

bool OrderRepository::updateDetailsForOrder(const QString &orderId, const QList<OrderDetail> &details)
{
    QList<OrderDetail> all = loadDetails();
    QList<OrderDetail> filtered;
    for (const OrderDetail &d : all) {
        if (d.orderId != orderId)
            filtered.append(d);
    }
    for (const OrderDetail &d : details) {
        filtered.append(d);
    }

    QFile file(m_detailPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;

    QTextStream out(&file);
    for (const OrderDetail &d : filtered) {
        out << d.toLine() << "\n";
    }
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
        if (o.isValid()) {
            int existingIndex = -1;
            for (int i = 0; i < result.size(); ++i) {
                if (result[i].orderId == o.orderId) {
                    existingIndex = i;
                    break;
                }
            }
            if (existingIndex >= 0)
                result[existingIndex] = o;
            else
                result.append(o);
        }
    }
    return result;
}

std::optional<Order> OrderRepository::findOrderById(const QString &orderId) const
{
    for (const Order &o : loadOrders()) {
        if (o.orderId == orderId)
            return o;
    }
    return std::nullopt;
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
