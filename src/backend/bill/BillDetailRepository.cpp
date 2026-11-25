#include "BillDetailRepository.h"

#include <QFile>
#include <QTextStream>

BillDetailRepository::BillDetailRepository(const QString &filePath)
    : m_filePath(filePath)
{}

bool BillDetailRepository::saveDetails(const QList<BillDetail> &details)
{
    if (details.isEmpty())
        return true;

    // Check if details for this billId already exist
    const QString billId = details.first().billId;
    const QList<BillDetail> existing = loadDetailsForBill(billId);
    if (!existing.isEmpty())
        return true; // Already recorded

    QFile file(m_filePath);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return false;

    QTextStream out(&file);
    for (const BillDetail &d : details) {
        if (d.isValid())
            out << d.toLine() << "\n";
    }
    return true;
}

bool BillDetailRepository::updateDetailsForBill(const QString &billId, const QList<BillDetail> &newDetails)
{
    QList<BillDetail> all = loadAll();
    QList<BillDetail> filtered;
    for (const BillDetail &bd : all) {
        if (bd.billId != billId)
            filtered.append(bd);
    }
    for (const BillDetail &bd : newDetails) {
        if (bd.isValid())
            filtered.append(bd);
    }

    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;

    QTextStream out(&file);
    for (const BillDetail &d : filtered) {
        out << d.toLine() << "\n";
    }
    return true;
}

QList<BillDetail> BillDetailRepository::loadAll() const
{
    QList<BillDetail> result;
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return result;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        BillDetail d = BillDetail::fromLine(line);
        if (d.isValid())
            result.append(d);
    }
    return result;
}

QList<BillDetail> BillDetailRepository::loadDetailsForBill(const QString &billId) const
{
    QList<BillDetail> result;
    for (const BillDetail &d : loadAll()) {
        if (d.billId == billId)
            result.append(d);
    }
    return result;
}
