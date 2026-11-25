#include "OrderEditor.h"

#include <QDateTime>
#include <map>

namespace {
QDate paymentDateFor(const Order &order, const BillRepository *billRepo)
{
    if (billRepo) {
        const auto bill = billRepo->findByOrderId(order.orderId);
        if (bill.has_value()) {
            const QDate paymentDate = QDate::fromString(bill->billDate.trimmed(), "yyyy-MM-dd");
            if (paymentDate.isValid()) return paymentDate;
        }
    }
    return QDate::fromString(order.orderDate.trimmed(), "yyyy-MM-dd");
}
}

OrderEditor::OrderEditor(OrderRepository      *orderRepo,
                         ProductRepository    *productRepo,
                         BillRepository       *billRepo,
                         BillDetailRepository *billDetailRepo)
    : m_orderRepo(orderRepo)
    , m_productRepo(productRepo)
    , m_billRepo(billRepo)
    , m_billDetailRepo(billDetailRepo)
{}

bool OrderEditor::isPaidWithin7Days(const Order &order) const
{
    if (order.status.toLower() != "paid")
        return false;

    const QDate orderD = paymentDateFor(order, m_billRepo);
    if (!orderD.isValid())
        return false;

    const qint64 days = orderD.daysTo(QDate::currentDate());
    return (days >= 0 && days <= 7);
}

bool OrderEditor::canEditOrder(const Order &order, bool managerApproved, QString &reason) const
{
    const QString status = order.status.toLower();

    if (status == "archived") {
        reason = "Archived orders cannot be modified.";
        return false;
    }

    if (status == "paid") {
        const QDate orderD = paymentDateFor(order, m_billRepo);
        if (!orderD.isValid()) {
            reason = "Invalid payment date.";
            return false;
        }

        const qint64 days = orderD.daysTo(QDate::currentDate());
        if (days < 0 || days > 7) {
            reason = QString("Payment was made %1 days ago. Paid orders can only be edited within 7 days of payment.")
                        .arg(days);
            return false;
        }

        if (!managerApproved) {
            reason = "Manager approval is required to edit a paid order.";
            return false;
        }
    }

    return true;
}

bool OrderEditor::commitEdits(const QString            &orderId,
                              const QList<OrderDetail> &newDetails,
                              const QString            &customerName,
                              const QString            &customerContact,
                              const QString            &paymentMode,
                              const QString            &paymentMerchant,
                              double                    amountReceived,
                              double                    seasonalPercent,
                              double                    specialPercent,
                              QString                  &errorMsg)
{
    if (!m_orderRepo || !m_productRepo || !m_billRepo) {
        errorMsg = "Repositories are not initialized.";
        return false;
    }

    auto optOrder = m_orderRepo->findOrderById(orderId);
    if (!optOrder.has_value()) {
        errorMsg = QString("Order %1 not found.").arg(orderId);
        return false;
    }

    Order existingOrder = optOrder.value();

    if (newDetails.isEmpty()) {
        errorMsg = "Cannot save an order with 0 items.";
        return false;
    }

    // 1. Calculate quantity differences (delta) for inventory
    // old items:
    const QList<OrderDetail> oldDetails = m_orderRepo->loadDetailsForOrder(orderId);
    std::map<int, int> oldQtyMap;
    for (const OrderDetail &od : oldDetails) {
        oldQtyMap[od.productId] += od.quantity;
    }

    std::map<int, int> newQtyMap;
    for (const OrderDetail &nd : newDetails) {
        newQtyMap[nd.productId] += nd.quantity;
    }

    // Check inventory sufficiency for any product whose quantity increased
    for (const auto &pair : newQtyMap) {
        const int prodId = pair.first;
        const int newQty = pair.second;
        const int oldQty = oldQtyMap[prodId];
        const int delta  = newQty - oldQty;

        if (delta > 0) {
            auto optProd = m_productRepo->findById(prodId);
            if (!optProd.has_value()) {
                errorMsg = QString("Product ID %1 no longer exists.").arg(prodId);
                return false;
            }
            if (optProd->availableQty < delta) {
                errorMsg = QString("Insufficient stock for '%1'. Available: %2, required additional: %3.")
                               .arg(optProd->name).arg(optProd->availableQty).arg(delta);
                return false;
            }
        }
    }

    // 2. Adjust inventory according to deltas
    // Union of product IDs
    std::map<int, int> allProds;
    for (const auto &p : oldQtyMap) allProds[p.first] = 0;
    for (const auto &p : newQtyMap) allProds[p.first] = 0;

    for (const auto &pair : allProds) {
        const int prodId = pair.first;
        const int oldQty = oldQtyMap[prodId];
        const int newQty = newQtyMap[prodId];
        const int delta  = newQty - oldQty;

        if (delta > 0) {
            m_productRepo->reduceStock(prodId, delta);
        } else if (delta < 0) {
            m_productRepo->addStock(prodId, -delta);
        }
    }
    m_productRepo->save();

    // 3. Build BillItems and calculate totals
    QList<BillItem> billItems;
    QList<double>   taxList;
    QList<BillDetail> billDetailList;

    auto optExistingBill = m_billRepo->findByOrderId(orderId);
    QString billId = optExistingBill.has_value() ? optExistingBill->billId : Bill::generateId();

    for (const OrderDetail &nd : newDetails) {
        auto optProd = m_productRepo->findById(nd.productId);
        if (!optProd.has_value()) continue;

        const Product &p = optProd.value();
        BillItem bi;
        bi.acronym   = p.acronym;
        bi.unitPrice = p.unitPrice;
        bi.discount  = p.discount;
        bi.quantity  = nd.quantity;
        bi.lineTotal = bi.quantity * (bi.unitPrice - bi.discount);
        billItems.append(bi);

        taxList.append(p.tax);

        BillDetail bd;
        bd.billId              = billId;
        bd.productAcronym      = p.acronym;
        bd.unitPriceWithoutTax = p.unitPrice;
        bd.productQuantity     = nd.quantity;
        bd.lineDiscount        = p.discount * nd.quantity; // total discount on this product line
        billDetailList.append(bd);
    }

    CalculationResult calc = BillCalculator::calculate(billItems, taxList, seasonalPercent, specialPercent, amountReceived);

    // 4. Update Order
    existingOrder.customerName    = customerName.trimmed();
    existingOrder.customerContact = customerContact.trimmed();
    existingOrder.paymentMode     = paymentMode.trimmed().toLower();
    existingOrder.paymentMerchant = paymentMerchant.trimmed();
    existingOrder.paymentAmount   = calc.totalPayable;

    m_orderRepo->updateOrder(existingOrder);
    m_orderRepo->updateDetailsForOrder(orderId, newDetails);

    // 5. Update Bill
    Bill updatedBill;
    updatedBill.billId           = billId;
    updatedBill.customerName     = customerName.trimmed();
    updatedBill.orderId          = orderId;
    updatedBill.items            = billItems;
    updatedBill.totalWithoutTax  = calc.grossSubtotal;
    updatedBill.totalTax         = calc.totalTax;
    updatedBill.totalDiscount    = calc.totalProductDiscount;
    updatedBill.totalPayable     = calc.totalPayable;
    updatedBill.amountReceived   = calc.amountReceived;
    updatedBill.balanceReturned  = calc.balanceReturned;
    updatedBill.paymentStatus    = existingOrder.status;
    updatedBill.seasonalDiscount = calc.seasonalDiscount;
    updatedBill.specialDiscount  = calc.specialDiscount;

    if (optExistingBill.has_value() && !optExistingBill->billDate.isEmpty()) {
        updatedBill.billDate = optExistingBill->billDate;
        updatedBill.billTime = optExistingBill->billTime;
    } else {
        const QDateTime now = QDateTime::currentDateTime();
        updatedBill.billDate = now.toString("yyyy-MM-dd");
        updatedBill.billTime = now.toString("hh:mm:ss");
    }

    m_billRepo->updateBill(updatedBill);

    // 6. Update BillDetail
    if (m_billDetailRepo) {
        m_billDetailRepo->updateDetailsForBill(billId, billDetailList);
    }

    return true;
}
