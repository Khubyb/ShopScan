#include "SalesReport.h"

#include <QStringList>

QString SalesReport::exportOrdersToCsv(const QList<OrderReportItem> &orders, double total)
{
    QString csv = "Order ID,Customer Name,Date,Time,Status,Payment Mode,Total Amount (PKR)\n";
    for (const auto &o : orders) {
        csv += QString("\"%1\",\"%2\",\"%3\",\"%4\",\"%5\",\"%6\",%7\n")
            .arg(o.orderId)
            .arg(o.customerName)
            .arg(o.date)
            .arg(o.time)
            .arg(o.status)
            .arg(o.paymentMode)
            .arg(o.totalAmount, 0, 'f', 2);
    }
    csv += QString(",,,,,Total:,%1\n").arg(total, 0, 'f', 2);
    return csv;
}

QString SalesReport::exportProductSalesToCsv(const QList<ProductSalesItem> &items)
{
    QString csv = "Rank,Product Name,Acronym,Quantity Sold,Remaining Stock\n";
    for (int i = 0; i < items.size(); ++i) {
        const auto &it = items[i];
        csv += QString("%1,\"%2\",\"%3\",%4,%5\n")
            .arg(i + 1)
            .arg(it.name)
            .arg(it.acronym)
            .arg(it.quantitySold)
            .arg(it.remainingStock);
    }
    return csv;
}

QString SalesReport::exportStockReportToCsv(const QList<StockReportItem> &items)
{
    QString csv = "Rank,Product Name,Acronym,Available Quantity,Category\n";
    for (int i = 0; i < items.size(); ++i) {
        const auto &it = items[i];
        csv += QString("%1,\"%2\",\"%3\",%4,\"%5\"\n")
            .arg(i + 1)
            .arg(it.name)
            .arg(it.acronym)
            .arg(it.availableQty)
            .arg(it.category);
    }
    return csv;
}

QString SalesReport::exportSummaryToCsv(const SalesSummaryReport &summary, const QString &dateRange)
{
    QString csv = "Sales Summary Report (" + dateRange + ")\n";
    csv += QString("Number of Completed Orders,%1\n").arg(summary.orderCount);
    csv += QString("Gross Sales (PKR),%1\n").arg(summary.grossSales, 0, 'f', 2);
    csv += QString("Total Discounts (PKR),%1\n").arg(summary.totalDiscounts, 0, 'f', 2);
    csv += QString("Total Tax (PKR),%1\n").arg(summary.totalTax, 0, 'f', 2);
    csv += QString("Total Net Payable (PKR),%1\n").arg(summary.totalPayable, 0, 'f', 2);
    return csv;
}
