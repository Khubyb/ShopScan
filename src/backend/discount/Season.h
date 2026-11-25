// ============================================================
// Season.h
// Data model for seasonal discounts stored in Seasons.txt (Requirement 13)
//
// File format (space-separated, ends with #):
//   startDate endDate discountPercentage isActive #
//
// Example:
//   2026-11-01 2026-11-30 10 true #
// ============================================================

#ifndef SEASON_H
#define SEASON_H

#include <QDate>
#include <QString>

class Season
{
public:
    QDate   startDate;
    QDate   endDate;
    double  discountPercentage = 0.0;
    bool    isActive           = false;

    bool isValid() const
    {
        return startDate.isValid() &&
               endDate.isValid() &&
               startDate <= endDate &&
               discountPercentage >= 0.0 &&
               discountPercentage <= 100.0;
    }

    bool isCurrentDateWithin(const QDate &date) const
    {
        return isActive && date >= startDate && date <= endDate;
    }

    static Season fromLine(const QString &rawLine);
    QString toLine() const;
};

#endif // SEASON_H
