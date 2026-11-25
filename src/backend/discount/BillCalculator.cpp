#include "BillCalculator.h"

#include <algorithm>

CalculationResult BillCalculator::calculate(const QList<BillItem> &items,
                                            const QList<double>   &taxPerItem,
                                            double seasonalPercent,
                                            double specialPercent,
                                            double amountReceived)
{
    CalculationResult res;

    // 1. Calculate Gross subtotal, Product discounts, and Tax
    for (int i = 0; i < items.size(); ++i) {
        const BillItem &bi = items[i];
        const double lineGross = bi.unitPrice * bi.quantity;
        const double lineDisc  = bi.discount  * bi.quantity;
        const double lineTax   = (i < taxPerItem.size()) ? (taxPerItem[i] * bi.quantity) : 0.0;

        res.grossSubtotal        += lineGross;
        res.totalProductDiscount += lineDisc;
        res.totalTax             += lineTax;
    }

    res.grossSubtotal        = roundMoney(res.grossSubtotal);
    res.totalProductDiscount = roundMoney(res.totalProductDiscount);
    res.totalTax             = roundMoney(res.totalTax);

    // 2. Net subtotal after product-level discounts
    res.netSubtotal = roundMoney(std::max(0.0, res.grossSubtotal - res.totalProductDiscount));

    // 3. Seasonal discount (calculated from net subtotal)
    if (seasonalPercent > 0.0) {
        res.seasonalDiscount = roundMoney(res.netSubtotal * (seasonalPercent / 100.0));
    }

    // 4. Special discount (calculated from net subtotal, max 8%)
    specialPercent = std::clamp(specialPercent, 0.0, 8.0);
    if (specialPercent > 0.0) {
        res.specialDiscount = roundMoney(res.netSubtotal * (specialPercent / 100.0));
    }

    // 5. Total discounts
    res.totalDiscounts = roundMoney(res.totalProductDiscount + res.seasonalDiscount + res.specialDiscount);

    // 6. Total payable = gross - totalDiscounts + totalTax
    res.totalPayable = roundMoney(std::max(0.0, res.grossSubtotal - res.totalDiscounts + res.totalTax));

    // 7. Amount received and balance returned
    res.amountReceived = roundMoney(amountReceived);
    if (res.amountReceived > 0.0) {
        res.balanceReturned = roundMoney(res.amountReceived - res.totalPayable);
    } else {
        res.balanceReturned = 0.0;
    }

    return res;
}
