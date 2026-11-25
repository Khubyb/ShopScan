#include "CategoryManager.h"

CategoryManager::CategoryManager(CategoryRepository *repo)
    : m_repo(repo)
{}

bool CategoryManager::validateCategory(const QString &id, const QString &name, const QString &acronym, QString &errorMsg) const
{
    const QString cleanId = id.trimmed();
    // Category ID must be exactly 2 digits, range 10-99 (first digit 1-9, second digit 0-9)
    if (cleanId.length() != 2 || !cleanId.at(0).isDigit() || !cleanId.at(1).isDigit()) {
        errorMsg = "Category ID must be 10-99.";
        return false;
    }
    const int idVal = cleanId.toInt();
    if (idVal < 10 || idVal > 99) {
        errorMsg = "Category ID must be 10-99.";
        return false;
    }

    const QString cleanName = name.trimmed();
    if (cleanName.isEmpty()) {
        errorMsg = "Category name cannot be empty.";
        return false;
    }

    const QString cleanAcronym = acronym.trimmed();
    if (cleanAcronym.isEmpty() || cleanAcronym.length() > 8) {
        errorMsg = "Category acronym must be between 1 and 8 characters.";
        return false;
    }

    return true;
}

bool CategoryManager::createCategory(const QString &id, const QString &name, const QString &acronym, QString &errorMsg)
{
    if (!validateCategory(id, name, acronym, errorMsg))
        return false;

    if (!m_repo) {
        errorMsg = "Category repository is not initialized.";
        return false;
    }

    const QString cleanId = id.trimmed();
    if (m_repo->existsId(cleanId)) {
        errorMsg = QString("Category ID '%1' already exists.").arg(cleanId);
        return false;
    }

    Category cat;
    cat.categoryId = cleanId;
    cat.name = name.trimmed();
    cat.acronym = acronym.trimmed().toUpper();

    if (!m_repo->addCategory(cat)) {
        errorMsg = "Failed to save category to PCategory.txt.";
        return false;
    }

    return true;
}

bool CategoryManager::updateCategory(const QString &oldId, const QString &newId, const QString &name, const QString &acronym, QString &errorMsg)
{
    if (!validateCategory(newId, name, acronym, errorMsg))
        return false;

    if (!m_repo) {
        errorMsg = "Category repository is not initialized.";
        return false;
    }

    Category cat;
    cat.categoryId = newId.trimmed();
    cat.name = name.trimmed();
    cat.acronym = acronym.trimmed().toUpper();

    if (!m_repo->updateCategory(oldId.trimmed(), cat)) {
        errorMsg = "Failed to update category.";
        return false;
    }

    return true;
}

QString CategoryManager::buildBarcode(const QString &categoryId, const QString &productPart)
{
    // Category ID must be exactly 2 digits (10-99), starting with 1-9
    QString cat = categoryId.trimmed();
    bool ok = false;
    int catNum = cat.toInt(&ok);
    if (!ok || cat.length() != 2 || catNum < 10 || catNum > 99) {
        return QString(); // Invalid category ID
    }

    // Product part must be exactly 4 digits
    QString prod = productPart.trimmed();
    while (prod.length() < 4)
        prod = "0" + prod;
    if (prod.length() > 4)
        prod = prod.right(4);

    return cat + prod;
}

bool CategoryManager::barcodeMatchesCategory(const QString &barcode, const QString &categoryId)
{
    if (barcode.length() != 6)
        return false;
    return barcode.startsWith(categoryId.trimmed());
}
