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
