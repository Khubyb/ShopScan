// ============================================================
// BillRepository.cpp
// ============================================================

#include "BillRepository.h"

#include <QFile>
#include <QTextStream>

BillRepository::BillRepository(const QString &filePath)
    : m_filePath(filePath)
{}

bool BillRepository::saveBill(const Bill &bill)
{
    // Avoid writing duplicate entries for the same billId
    const QList<Bill> existing = loadBills();
    for (const Bill &b : existing) {
        if (b.billId == bill.billId)
            return true;
    }

    QFile file(m_filePath);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return false;

    QTextStream out(&file);
    out << bill.toLine() << "\n";
    return true;
}

bool BillRepository::updateBill(const Bill &bill)
{
    QList<Bill> list = loadBills();
    bool found = false;
    for (int i = 0; i < list.size(); ++i) {
        if (list[i].billId == bill.billId) {
            list[i] = bill;
            found = true;
            break;
        }
    }
    if (!found) {
        list.append(bill);
    }

    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;

    QTextStream out(&file);
    for (const Bill &b : list) {
        out << b.toLine() << "\n";
    }
    return true;
}

QList<Bill> BillRepository::loadBills() const
{
    QList<Bill> result;

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return result;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        Bill b = Bill::fromLine(line);
        if (b.isValid())
            result.append(b);
    }
    return result;
}

std::optional<Bill> BillRepository::findByBillId(const QString &billId) const
{
    for (const Bill &b : loadBills()) {
        if (b.billId == billId)
            return b;
    }
    return std::nullopt;
}

std::optional<Bill> BillRepository::findByOrderId(const QString &orderId) const
{
    for (const Bill &b : loadBills()) {
        if (b.orderId == orderId)
            return b;
    }
    return std::nullopt;
}
