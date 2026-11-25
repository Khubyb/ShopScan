// ============================================================
// BillCalculator.h
// Centralized financial calculation engine for ShopScan (Requirement 10, 15)
//
// Ensures consistent rounding, calculation order, and avoids floating point issues.
// ============================================================

#ifndef BILLCALCULATOR_H
#define BILLCALCULATOR_H

#include "Bill.h"
#include <cmath>

struct CalculationResult
{
    double grossSubtotal        = 0.0; // sum(price * qty)
    double totalProductDiscount = 0.0; // sum(unitDiscount * qty)
    double netSubtotal          = 0.0; // grossSubtotal - totalProductDiscount
    double totalTax             = 0.0; // sum(tax * qty)
    double seasonalDiscount     = 0.0; // netSubtotal * (seasonal% / 100)
    double specialDiscount      = 0.0; // netSubtotal * (special% / 100)
    double totalDiscounts       = 0.0; // product + seasonal + special
    double totalPayable         = 0.0; // gross - discounts + tax
    double amountReceived       = 0.0;
    double balanceReturned      = 0.0;
};

class BillCalculator
{
public:
    static double roundMoney(double amount)
    {
        return std::round(amount * 100.0) / 100.0;
    }

    /**
     * Calculates all bill values with the defined calculation sequence.
     */
    static CalculationResult calculate(const QList<BillItem> &items,
                                      const QList<double>   &taxPerItem,
                                      double seasonalPercent,
                                      double specialPercent,
                                      double amountReceived = 0.0);
};

#endif // BILLCALCULATOR_H
