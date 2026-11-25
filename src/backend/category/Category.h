// ============================================================
// Category.h
// Data model for product category loaded from PCategory.txt
//
// File format (space-separated, ends with #):
//   categoryId categoryName categoryAcronym #
//
// Example:
//   10 Electronics ELEC #
//   20 Grocery GROC #
//
// Category ID rules: exactly 2 digits, range 10-99
//   First digit: 1-9 (never 0)
//   Second digit: 0-9
// ============================================================

#ifndef CATEGORY_H
#define CATEGORY_H

#include <QString>

class Category
{
public:
    QString categoryId;      // Exactly 2 digits, range 10-99 e.g. "10", "20"
    QString name;            // e.g. "Electronics"
    QString acronym;         // e.g. "ELEC"

    bool isValid() const
    {
        if (categoryId.length() != 2)
            return false;
        if (!categoryId.at(0).isDigit() || !categoryId.at(1).isDigit())
            return false;
        const int idVal = categoryId.toInt();
        if (idVal < 10 || idVal > 99)
            return false;
        return !name.trimmed().isEmpty() && !acronym.trimmed().isEmpty();
    }

    static Category fromLine(const QString &rawLine);
    QString toLine() const;
};

#endif // CATEGORY_H
