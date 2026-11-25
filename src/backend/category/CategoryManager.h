#ifndef CATEGORYMANAGER_H
#define CATEGORYMANAGER_H

#include "CategoryRepository.h"
#include <QString>
#include <QList>

class CategoryManager
{
public:
    explicit CategoryManager(CategoryRepository *repo);

    CategoryRepository *repository() const { return m_repo; }

    bool validateCategory(const QString &id, const QString &name, const QString &acronym, QString &errorMsg) const;
    bool createCategory(const QString &id, const QString &name, const QString &acronym, QString &errorMsg);
    bool updateCategory(const QString &oldId, const QString &newId, const QString &name, const QString &acronym, QString &errorMsg);

    // Generates a 6-digit barcode given a 2-digit category ID and 4-digit product identifier
    static QString buildBarcode(const QString &categoryId, const QString &productPart);

    // Checks if a barcode matches a category
    static bool barcodeMatchesCategory(const QString &barcode, const QString &categoryId);

private:
    CategoryRepository *m_repo = nullptr;
};

#endif // CATEGORYMANAGER_H
