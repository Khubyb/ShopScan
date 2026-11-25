#ifndef BILLDETAILREPOSITORY_H
#define BILLDETAILREPOSITORY_H

#include "BillDetail.h"

#include <QList>
#include <QString>

class BillDetailRepository
{
public:
    explicit BillDetailRepository(const QString &filePath);

    bool saveDetails(const QList<BillDetail> &details);
    bool updateDetailsForBill(const QString &billId, const QList<BillDetail> &newDetails);

    QList<BillDetail> loadAll() const;
    QList<BillDetail> loadDetailsForBill(const QString &billId) const;

    QString filePath() const { return m_filePath; }

private:
    QString m_filePath;
};

#endif // BILLDETAILREPOSITORY_H
