// ============================================================
// BillRepository.h
// Saves, updates, and loads Bills to/from Bill.txt.
// ============================================================

#ifndef BILLREPOSITORY_H
#define BILLREPOSITORY_H

#include "Bill.h"

#include <QList>
#include <QString>
#include <optional>

class BillRepository
{
public:
    explicit BillRepository(const QString &filePath);

    /** Appends a bill to Bill.txt. Returns true on success. */
    bool saveBill(const Bill &bill);

    /** Updates an existing bill by billId. Returns true on success. */
    bool updateBill(const Bill &bill);

    /** Loads all bills from Bill.txt. */
    QList<Bill> loadBills() const;

    /** Finds a bill by Bill ID. */
    std::optional<Bill> findByBillId(const QString &billId) const;

    /** Finds a bill by Order ID. */
    std::optional<Bill> findByOrderId(const QString &orderId) const;

    QString filePath() const { return m_filePath; }

private:
    QString m_filePath;
};

#endif // BILLREPOSITORY_H
