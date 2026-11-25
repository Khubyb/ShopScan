#include "BillDetail.h"

#include <QStringList>

BillDetail BillDetail::fromLine(const QString &rawLine)
{
    QString line = rawLine.trimmed();
    if (!line.endsWith('#'))
        return BillDetail();
    line.chop(1);
    line = line.trimmed();

    const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    if (parts.size() < 5)
        return BillDetail();

    BillDetail bd;
    bd.billId = parts[0].trimmed();
    bd.productAcronym = parts[1].trimmed().left(8);

    bool ok1 = false, ok2 = false, ok3 = false;
    bd.unitPriceWithoutTax = parts[2].toDouble(&ok1);
    bd.productQuantity     = parts[3].toInt(&ok2);
    bd.lineDiscount        = parts[4].toDouble(&ok3);

    if (!ok1 || !ok2 || !ok3 || !bd.isValid())
        return BillDetail();

    return bd;
}

QString BillDetail::toLine() const
{
    return QString("%1 %2 %3 %4 %5 #")
        .arg(billId.trimmed())
        .arg(productAcronym.trimmed().left(8))
        .arg(unitPriceWithoutTax, 0, 'f', 2)
        .arg(productQuantity)
        .arg(lineDiscount, 0, 'f', 2);
}
