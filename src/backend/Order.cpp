// ============================================================
// Order.cpp
// ============================================================

#include "Order.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QStringList>

// ── OrderDetail ─────────────────────────────────────────────

OrderDetail OrderDetail::fromLine(const QString &rawLine)
{
    QString line = rawLine.trimmed();
    if (line.endsWith('#'))
        line.chop(1);
    line = line.trimmed();

    const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    if (parts.size() < 4)
        return OrderDetail();

    OrderDetail d;
    bool ok = false;

    d.orderId   = parts[0];
    d.productId = parts[1].toInt(&ok); if (!ok) return OrderDetail();
    d.barcode   = parts[2];
    d.quantity  = parts[3].toInt(&ok); if (!ok) return OrderDetail();

    return d;
}

QString OrderDetail::toLine() const
{
    return QString("%1 %2 %3 %4 #")
        .arg(orderId)
        .arg(productId)
        .arg(barcode)
        .arg(quantity);
}

// ── Order ───────────────────────────────────────────────────

Order Order::fromLine(const QString &rawLine)
{
    QString line = rawLine.trimmed();
    if (!line.endsWith('#'))
        return Order();
    line.chop(1);
    line = line.trimmed();

    const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    if (parts.size() < 9)
        return Order();

    Order o;
    bool ok = false;

    o.orderId          = parts[0];
    o.orderDate        = parts[1];
    o.orderTime        = parts[2];

    const int n = parts.size();
    int statusIndex = -1;
    for (int i = 3; i + 3 < n; ++i) {
        const QString status = parts[i].toLower();
        const QString mode = parts[i + 2].toLower();
        bool amountOk = false;
        parts[i + 1].toDouble(&amountOk);
        const bool validStatus = status == "in-progress" || status == "on-hold"
                                 || status == "paid" || status == "archived";
        const bool validMode = mode == "cash" || mode == "card" || mode == "wallet";
        if (validStatus && amountOk && validMode) {
            statusIndex = i;
            break;
        }
    }
    if (statusIndex < 5)
        return Order();

    o.status = parts[statusIndex].toLower();
    o.paymentAmount = parts[statusIndex + 1].toDouble(&ok);
    if (!ok || o.paymentAmount < 0.0) return Order();
    o.paymentMode = parts[statusIndex + 2].toLower();
    o.paymentMerchant = parts.mid(statusIndex + 3).join(" ").replace('_', ' ').trimmed();
    o.customerContact = parts[statusIndex - 1] == "-" ? QString() : parts[statusIndex - 1];
    o.customerName = parts.mid(3, statusIndex - 4).join(" ").replace('_', ' ').trimmed();

    if (!o.isValid())
        return Order();

    return o;
}

QString Order::toLine() const
{
    const QString contact = customerContact.trimmed().isEmpty() ? "-" : customerContact.trimmed();
    QString name = customerName.trimmed();
    if (name.isEmpty())
        name = "Customer";
    name.replace(' ', '_');
    QString merchant = paymentMerchant.trimmed();
    merchant.replace(' ', '_');

    return QString("%1 %2 %3 %4 %5 %6 %7 %8 %9 #")
        .arg(orderId)
        .arg(orderDate)
        .arg(orderTime)
        .arg(name)
        .arg(contact)
        .arg(status.trimmed().toLower())
        .arg(paymentAmount, 0, 'f', 2)
        .arg(paymentMode.trimmed().toLower())
        .arg(merchant);
}

bool Order::isValidCustomerName(const QString &name)
{
    static const QRegularExpression pattern(QStringLiteral("^[\\p{L} ]*\\p{L}[\\p{L} ]*$"));
    return pattern.match(name).hasMatch();
}

QString Order::generateId(int dayOfMonth)
{
    // Format: 6 random digits + 2-digit day  → 8 digits total
    // Guaranteed non-zero leading digit (100000 - 999999) + 2-digit day
    const qint64 ms = QDateTime::currentMSecsSinceEpoch();
    const int prefix = 100000 + static_cast<int>((ms / 1000) % 900000);
    return QString("%1%2")
        .arg(prefix, 6, 10, QChar('0'))
        .arg(dayOfMonth, 2, 10, QChar('0'));
}
