// ============================================================
// ReportRepository.h
// Aggregates data from OrderRepository, BillRepository, and ProductRepository
// for generating accurate management reports (Requirement 11)
// ============================================================

#ifndef REPORTREPOSITORY_H
#define REPORTREPOSITORY_H

#include "OrderRepository.h"
#include "BillRepository.h"
#include "BillDetailRepository.h"
#include "ProductRepository.h"
#include "CategoryRepository.h"

#include <QDate>
#include <QList>
#include <QString>

struct OrderReportItem
{
    QString orderId;
    QString customerName;
    QString date;
    QString time;
    QString status;
    QString paymentMode;
    double  totalAmount = 0.0;
};

struct SalesSummaryReport
{
    double grossSales     = 0.0;
    double totalDiscounts = 0.0;
    double totalTax       = 0.0;
    double totalPayable   = 0.0;
    int    orderCount     = 0;
};

struct ProductSalesItem
{
    QString name;
    QString acronym;
    int     quantitySold   = 0;
    int     remainingStock = 0;
};

struct StockReportItem
{
    QString name;
    QString acronym;
    int     availableQty = 0;
    QString category;
};

class ReportRepository
{
public:
    ReportRepository(OrderRepository      *orderRepo,
                     BillRepository       *billRepo,
                     BillDetailRepository *billDetailRepo,
                     ProductRepository    *productRepo,
                     CategoryRepository   *categoryRepo);

    // Report A: Incomplete orders
    QList<OrderReportItem> getIncompleteOrders(double &totalSum) const;

    // Report B: Completed orders
    QList<OrderReportItem> getCompletedOrders(double &totalSum) const;

    // Report C: Cash sales for selected period
    enum class CashPeriod { Daily, Weekly, Monthly, Yearly, Custom };
    QList<OrderReportItem> getCashSales(CashPeriod period,
                                        const QDate &customStart,
                                        const QDate &customEnd,
                                        double &totalCashSum) const;

    // Report D: All sales with date filter
    SalesSummaryReport getAllSalesSummary(const QDate &startDate, const QDate &endDate) const;

    // Report E: Top 10 most sold products
    QList<ProductSalesItem> getTop10MostSoldProducts() const;

    // Report F: Top 10 products with highest remaining stock
    QList<StockReportItem> getTop10HighestRemainingStock() const;

private:
    OrderRepository      *m_orderRepo      = nullptr;
    BillRepository       *m_billRepo       = nullptr;
    BillDetailRepository *m_billDetailRepo = nullptr;
    ProductRepository    *m_productRepo    = nullptr;
    CategoryRepository   *m_categoryRepo   = nullptr;
};

#endif // REPORTREPOSITORY_H
