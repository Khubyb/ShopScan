// ============================================================
// BillRepository.h
// Saves and loads Bills to/from Bill.txt.
//
// Responsibilities (SRP):
//   • Append a Bill record to Bill.txt
//   • Load all Bills from Bill.txt
// ============================================================

#ifndef BILLREPOSITORY_H
#define BILLREPOSITORY_H

#include "Bill.h"

#include <QList>
#include <QString>

class BillRepository
{
public:
    explicit BillRepository(const QString &filePath);

    /** Appends a bill to Bill.txt. Returns true on success. */
    bool saveBill(const Bill &bill);

    /** Loads all bills from Bill.txt. */
    QList<Bill> loadBills() const;

private:
    QString m_filePath;
};

#endif // BILLREPOSITORY_H
