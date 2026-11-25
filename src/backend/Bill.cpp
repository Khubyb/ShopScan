// ============================================================
// Bill.cpp
// ============================================================

#include "Bill.h"

#include <QDateTime>
#include <QStringList>

// ── BillItem ─────────────────────────────────────────────────

QString BillItem::toField() const
{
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

void Bill::recalculate(const QList<double> &taxPerItem, double seasonalAmt, double specialAmt)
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

    seasonalDiscount = seasonalAmt;
    specialDiscount  = specialAmt;

    totalPayable = totalWithoutTax - totalDiscount - seasonalDiscount - specialDiscount + totalTax;
    if (totalPayable < 0.0)
        totalPayable = 0.0;

    if (amountReceived > 0.0)
        balanceReturned = amountReceived - totalPayable;
    else
        balanceReturned = 0.0;
}

QString Bill::toLine() const
{
    // Requirement 8 Format:
    // 1. Bill ID — 9 digits
    // 2. Customer Name
    // 3. Order ID — 8 digits
    // 4. Total bill without tax
    // 5. Total tax
    // 6. Total applicable product discount
    // 7. Total payable bill
    // 8. Amount received
    // 9. Balance returned
    // 10. Bill payment status
    // 11. Seasonal discount
    // 12. Special discount
    // 13. Bill date
    // 14. Bill time
    // Ends with '#'
    QString name = customerName.trimmed();
    if (name.isEmpty())
        name = "Customer";
    name.replace(' ', '_');

    QString d = billDate.trimmed();
    QString t = billTime.trimmed();
    if (d.isEmpty() || t.isEmpty()) {
        const QDateTime now = QDateTime::currentDateTime();
        if (d.isEmpty()) d = now.toString("yyyy-MM-dd");
        if (t.isEmpty()) t = now.toString("hh:mm:ss");
    }

    return QString("%1 %2 %3 %4 %5 %6 %7 %8 %9 %10 %11 %12 %13 %14 #")
        .arg(billId)
        .arg(name)
        .arg(orderId)
        .arg(totalWithoutTax,  0, 'f', 2)
        .arg(totalTax,         0, 'f', 2)
        .arg(totalDiscount,    0, 'f', 2)
        .arg(totalPayable,     0, 'f', 2)
        .arg(amountReceived,   0, 'f', 2)
        .arg(balanceReturned,  0, 'f', 2)
        .arg(paymentStatus.trimmed().toLower())
        .arg(seasonalDiscount, 0, 'f', 2)
        .arg(specialDiscount,  0, 'f', 2)
        .arg(d)
        .arg(t);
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

    // Find the 8-digit orderId token
    int orderIdIndex = -1;
    for (int i = 1; i < outer.size(); ++i) {
        if (outer[i].length() == 8) {
            orderIdIndex = i;
            break;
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

    const int remaining = outer.size() - (orderIdIndex + 1);

    // Check if new 14-field format (remaining 11 fields after orderId):
    // totalWithoutTax totalTax totalDiscount totalPayable amountReceived balanceReturned paymentStatus seasonalDiscount specialDiscount billDate billTime
    if (remaining >= 11) {
        int idx = orderIdIndex + 1;
        bool ok = false;
        b.totalWithoutTax  = outer[idx++].toDouble(&ok);
        b.totalTax         = outer[idx++].toDouble(&ok);
        b.totalDiscount    = outer[idx++].toDouble(&ok);
        b.totalPayable     = outer[idx++].toDouble(&ok);
        b.amountReceived   = outer[idx++].toDouble(&ok);
        b.balanceReturned  = outer[idx++].toDouble(&ok);
        b.paymentStatus    = outer[idx++].toLower();
        b.seasonalDiscount = outer[idx++].toDouble(&ok);
        b.specialDiscount  = outer[idx++].toDouble(&ok);
        b.billDate         = outer[idx++];
        b.billTime         = outer[idx++];
        return b;
    }

    // Fallback: Legacy format from Increment 2 (contains numItems and item tokens separated by |)
    const int trailerCount = 5;
    const int trailerStart = static_cast<int>(outer.size()) - trailerCount;
    if (trailerStart > orderIdIndex + 1) {
        QStringList itemBlock = outer.mid(orderIdIndex + 2, trailerStart - (orderIdIndex + 2));
        const QString itemStr = itemBlock.join(" ");

        const QStringList itemTokens = itemStr.split("|");
        for (const QString &tok : itemTokens) {
            BillItem bi = BillItem::fromField(tok);
            if (bi.isValid())
                b.items.append(bi);
        }

        bool ok1 = false, ok2 = false, ok3 = false, ok4 = false;
        b.totalWithoutTax = outer[trailerStart    ].toDouble(&ok1);
        b.totalTax        = outer[trailerStart + 1].toDouble(&ok2);
        b.totalDiscount   = outer[trailerStart + 2].toDouble(&ok3);
        b.totalPayable    = outer[trailerStart + 3].toDouble(&ok4);
        b.paymentStatus   = outer[trailerStart + 4].toLower();
        b.amountReceived  = b.totalPayable;
        b.balanceReturned = 0.0;
        b.seasonalDiscount = 0.0;
        b.specialDiscount  = 0.0;
        b.billDate = QDateTime::currentDateTime().toString("yyyy-MM-dd");
        b.billTime = QDateTime::currentDateTime().toString("hh:mm:ss");
        return b;
    }

    return Bill();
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
