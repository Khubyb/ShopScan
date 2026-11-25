#ifndef SALESREPORT_H
#define SALESREPORT_H

#include "ReportRepository.h"
#include <QString>

class SalesReport
{
public:
    static QString exportOrdersToCsv(const QList<OrderReportItem> &orders, double total);
    static QString exportProductSalesToCsv(const QList<ProductSalesItem> &items);
    static QString exportStockReportToCsv(const QList<StockReportItem> &items);
    static QString exportSummaryToCsv(const SalesSummaryReport &summary, const QString &dateRange);
};

#endif // SALESREPORT_H
