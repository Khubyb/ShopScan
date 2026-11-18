// ============================================================
// Bill.cpp
// ============================================================

#include "Bill.h"

#include <QDateTime>
#include <QStringList>

// ── BillItem ─────────────────────────────────────────────────

QString BillItem::toField() const
{
    // Single-item token: "acronym unitPrice discount qty"
    return QString("%1 %2 %3 %4")
        .arg(acronym)
        .arg(unitPrice,  0, 'f', 2)
        .arg(discount,   0, 'f', 2)
        .arg(quantity);
}

BillItem BillItem::fromField(const QString &field)
{
    const QStringList p = field.trimmed().split(' ', Qt::SkipEmptyParts);
    if (p.size() < 4)
        return BillItem();

    BillItem item;
    item.acronym   = p[0].left(8);
    bool ok1 = false, ok2 = false, ok3 = false;
    item.unitPrice = p[1].toDouble(&ok1);
    item.discount  = p[2].toDouble(&ok2);
    item.quantity  = p[3].toInt(&ok3);
    if (!ok1 || !ok2 || !ok3 || item.quantity < 1 || item.unitPrice < 0.0 || item.discount < 0.0)
        return BillItem();

    item.lineTotal = item.quantity * (item.unitPrice - item.discount);
    return item;
}

// ── Bill ─────────────────────────────────────────────────────

void Bill::recalculate(const QList<double> &taxPerItem)
{
    totalWithoutTax = 0.0;
    totalTax        = 0.0;
    totalDiscount   = 0.0;

    for (int i = 0; i < items.size(); ++i) {
        const BillItem &bi = items[i];
        const double gross = bi.unitPrice * bi.quantity;
        const double disc  = bi.discount  * bi.quantity;
        const double tax   = (i < taxPerItem.size()) ? taxPerItem[i] * bi.quantity : 0.0;

        totalWithoutTax += gross;
        totalDiscount   += disc;
        totalTax        += tax;
    }

    totalPayable = totalWithoutTax - totalDiscount + totalTax;
}

QString Bill::toLine() const
{
    // Format:
    // billId customerName orderId numItems item1|item2|...
    // totalWithoutTax totalTax totalDiscount totalPayable paymentStatus #
    QString name = customerName.trimmed();
    if (name.isEmpty())
        name = "Customer";
    name.replace(' ', '_');

    QStringList itemFields;
    for (const BillItem &bi : items)
        itemFields << bi.toField();

    return QString("%1 %2 %3 %4 %5 %6 %7 %8 %9 %10 #")
        .arg(billId)
        .arg(name)
        .arg(orderId)
        .arg(items.size())
        .arg(itemFields.join("|"))
        .arg(totalWithoutTax, 0, 'f', 2)
        .arg(totalTax,        0, 'f', 2)
        .arg(totalDiscount,   0, 'f', 2)
        .arg(totalPayable,    0, 'f', 2)
        .arg(paymentStatus.trimmed().toLower());
}

Bill Bill::fromLine(const QString &rawLine)
{
    QString line = rawLine.trimmed();
    if (!line.endsWith('#'))
        return Bill();
    line.chop(1);
    line = line.trimmed();

    const QStringList outer = line.split(' ', Qt::SkipEmptyParts);
    if (outer.size() < 7)
        return Bill();

    Bill b;
    b.billId = outer[0];

    // Find the 8-digit orderId token followed by numItems
    int orderIdIndex = -1;
    for (int i = 1; i < outer.size() - 6; ++i) {
        if (outer[i].length() == 8) {
            bool ok = false;
            int n = outer[i + 1].toInt(&ok);
            if (ok && n >= 0) {
                orderIdIndex = i;
                break;
            }
        }
    }

    if (orderIdIndex < 1)
        return Bill();

    // Customer name is all tokens between billId and orderId
    QStringList nameParts;
    for (int i = 1; i < orderIdIndex; ++i)
        nameParts << outer[i];
    b.customerName = nameParts.join(" ").replace('_', ' ').trimmed();
    b.orderId      = outer[orderIdIndex];

    int numItems = outer[orderIdIndex + 1].toInt();

    // Last 5 fields: totalWithoutTax totalTax totalDiscount totalPayable paymentStatus
    const int trailerCount = 5;
    const int trailerStart = static_cast<int>(outer.size()) - trailerCount;
    if (trailerStart <= orderIdIndex + 1)
        return Bill();

    // The items block is between (orderIdIndex + 2) and trailerStart
    QStringList itemBlock = outer.mid(orderIdIndex + 2, trailerStart - (orderIdIndex + 2));
    const QString itemStr = itemBlock.join(" ");

    const QStringList itemTokens = itemStr.split("|");
    for (const QString &tok : itemTokens) {
        BillItem bi = BillItem::fromField(tok);
        if (bi.isValid())
            b.items.append(bi);
    }

    if (b.items.isEmpty())
        return Bill();

    bool ok1 = false, ok2 = false, ok3 = false, ok4 = false;
    b.totalWithoutTax = outer[trailerStart    ].toDouble(&ok1);
    b.totalTax        = outer[trailerStart + 1].toDouble(&ok2);
    b.totalDiscount   = outer[trailerStart + 2].toDouble(&ok3);
    b.totalPayable    = outer[trailerStart + 3].toDouble(&ok4);
    b.paymentStatus   = outer[trailerStart + 4].toLower();

    if (!ok1 || !ok2 || !ok3 || !ok4 || !b.isValid())
        return Bill();

    return b;
}

QString Bill::generateId()
{
    // Strictly 9-digit unique ID (100000000 - 999999999)
    const qint64 secs = QDateTime::currentSecsSinceEpoch();
    const qint64 ms   = QDateTime::currentMSecsSinceEpoch() % 1000;
    const qint64 seed = (secs * 1000 + ms);
    const int id9 = 100000000 + static_cast<int>(seed % 900000000LL);
    return QString::number(id9);
}
