#include "ReportRepository.h"

#include <algorithm>
#include <map>

ReportRepository::ReportRepository(OrderRepository      *orderRepo,
                                   BillRepository       *billRepo,
                                   BillDetailRepository *billDetailRepo,
                                   ProductRepository    *productRepo,
                                   CategoryRepository   *categoryRepo)
    : m_orderRepo(orderRepo)
    , m_billRepo(billRepo)
    , m_billDetailRepo(billDetailRepo)
    , m_productRepo(productRepo)
    , m_categoryRepo(categoryRepo)
{}

QList<OrderReportItem> ReportRepository::getIncompleteOrders(double &totalSum) const
{
    QList<OrderReportItem> list;
    totalSum = 0.0;
    if (!m_orderRepo) return list;

    const QList<Order> orders = m_orderRepo->loadOrders();
    for (const Order &o : orders) {
        const QString st = o.status.toLower();
        if (st != "paid" && st != "archived") {
            OrderReportItem item;
            item.orderId      = o.orderId;
            item.customerName = o.customerName;
            item.date         = o.orderDate;
            item.time         = o.orderTime;
            item.status       = o.status;
            item.paymentMode  = o.paymentMode;
            item.totalAmount  = o.paymentAmount;

            list.append(item);
            totalSum += o.paymentAmount;
        }
    }
    return list;
}

QList<OrderReportItem> ReportRepository::getCompletedOrders(double &totalSum) const
{
    QList<OrderReportItem> list;
    totalSum = 0.0;
    if (!m_orderRepo) return list;

    const QList<Order> orders = m_orderRepo->loadOrders();
    for (const Order &o : orders) {
        const QString st = o.status.toLower();
        if (st == "paid") {
            OrderReportItem item;
            item.orderId      = o.orderId;
            item.customerName = o.customerName;
            item.date         = o.orderDate;
            item.time         = o.orderTime;
            item.status       = o.status;
            item.paymentMode  = o.paymentMode;
            item.totalAmount  = o.paymentAmount;

            list.append(item);
            totalSum += o.paymentAmount;
        }
    }
    return list;
}

QList<OrderReportItem> ReportRepository::getCashSales(CashPeriod period,
                                                      const QDate &customStart,
                                                      const QDate &customEnd,
                                                      double &totalCashSum) const
{
    QList<OrderReportItem> list;
    totalCashSum = 0.0;
    if (!m_orderRepo) return list;

    const QDate today = QDate::currentDate();
    QDate startD, endD;

    switch (period) {
    case CashPeriod::Daily:
        startD = today;
        endD   = today;
        break;
    case CashPeriod::Weekly:
        startD = today.addDays(-6);
        endD   = today;
        break;
    case CashPeriod::Monthly:
        startD = QDate(today.year(), today.month(), 1);
        endD   = today;
        break;
    case CashPeriod::Yearly:
        startD = QDate(today.year(), 1, 1);
        endD   = today;
        break;
    case CashPeriod::Custom:
        startD = customStart;
        endD   = customEnd;
        break;
    }

    const QList<Order> orders = m_orderRepo->loadOrders();
    for (const Order &o : orders) {
        if (o.status.toLower() == "paid" && o.paymentMode.toLower() == "cash") {
            const QDate oDate = QDate::fromString(o.orderDate, "yyyy-MM-dd");
            if (oDate.isValid() && oDate >= startD && oDate <= endD) {
                OrderReportItem item;
                item.orderId      = o.orderId;
                item.customerName = o.customerName;
                item.date         = o.orderDate;
                item.time         = o.orderTime;
                item.status       = o.status;
                item.paymentMode  = o.paymentMode;
                item.totalAmount  = o.paymentAmount;

                list.append(item);
                totalCashSum += o.paymentAmount;
            }
        }
    }
    return list;
}

SalesSummaryReport ReportRepository::getAllSalesSummary(const QDate &startDate, const QDate &endDate) const
{
    SalesSummaryReport rep;
    if (!m_billRepo) return rep;

    const QList<Bill> bills = m_billRepo->loadBills();
    for (const Bill &b : bills) {
        if (b.paymentStatus.toLower() == "paid") {
            const QDate bDate = QDate::fromString(b.billDate, "yyyy-MM-dd");
            bool inRange = true;
            if (startDate.isValid() && bDate.isValid() && bDate < startDate)
                inRange = false;
            if (endDate.isValid() && bDate.isValid() && bDate > endDate)
                inRange = false;

            if (inRange) {
                rep.grossSales     += b.totalWithoutTax;
                rep.totalDiscounts += (b.totalDiscount + b.seasonalDiscount + b.specialDiscount);
                rep.totalTax       += b.totalTax;
                rep.totalPayable   += b.totalPayable;
                rep.orderCount++;
            }
        }
    }
    return rep;
}

QList<ProductSalesItem> ReportRepository::getTop10MostSoldProducts() const
{
    QList<ProductSalesItem> result;
    if (!m_orderRepo || !m_productRepo) return result;

    // Build map of paid order IDs
    std::map<QString, bool> paidOrderIds;
    for (const Order &o : m_orderRepo->loadOrders()) {
        if (o.status.toLower() == "paid")
            paidOrderIds[o.orderId] = true;
    }

    // Tally quantities from OrderDetail
    std::map<int, int> soldMap;
    for (const OrderDetail &od : m_orderRepo->loadDetails()) {
        if (paidOrderIds[od.orderId]) {
            soldMap[od.productId] += od.quantity;
        }
    }

    for (const auto &pair : soldMap) {
        auto optP = m_productRepo->findById(pair.first);
        if (optP.has_value()) {
            ProductSalesItem item;
            item.name           = optP->name;
            item.acronym        = optP->acronym;
            item.quantitySold   = pair.second;
            item.remainingStock = optP->availableQty;
            result.append(item);
        }
    }

    // Also include products that have 0 sales if fewer products
    for (const Product &p : m_productRepo->all()) {
        if (soldMap.find(p.productId) == soldMap.end()) {
            ProductSalesItem item;
            item.name           = p.name;
            item.acronym        = p.acronym;
            item.quantitySold   = 0;
            item.remainingStock = p.availableQty;
            result.append(item);
        }
    }

    // Sort descending by quantitySold
    std::sort(result.begin(), result.end(), [](const ProductSalesItem &a, const ProductSalesItem &b) {
        return a.quantitySold > b.quantitySold;
    });

    if (result.size() > 10)
        result = result.mid(0, 10);

    return result;
}

QList<StockReportItem> ReportRepository::getTop10HighestRemainingStock() const
{
    QList<StockReportItem> result;
    if (!m_productRepo) return result;

    for (const Product &p : m_productRepo->all()) {
        StockReportItem item;
        item.name         = p.name;
        item.acronym      = p.acronym;
        item.availableQty = p.availableQty;

        QString catName = p.categoryId;
        if (m_categoryRepo) {
            auto optCat = m_categoryRepo->findById(p.categoryId);
            if (optCat.has_value()) {
                catName = QString("%1 (%2)").arg(optCat->name).arg(optCat->categoryId);
            }
        }
        item.category = catName;
        result.append(item);
    }

    // Sort descending by availableQty
    std::sort(result.begin(), result.end(), [](const StockReportItem &a, const StockReportItem &b) {
        return a.availableQty > b.availableQty;
    });

    if (result.size() > 10)
        result = result.mid(0, 10);

    return result;
}
