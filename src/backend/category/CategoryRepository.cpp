#include "CategoryRepository.h"

#include <QFile>
#include <QTextStream>

CategoryRepository::CategoryRepository(const QString &filePath)
    : m_filePath(filePath)
{}

bool CategoryRepository::load()
{
    m_categories.clear();

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty())
            continue;

        Category c = Category::fromLine(line);
        if (!c.isValid())
            continue;

        bool duplicate = false;
        for (const Category &existing : m_categories) {
            if (existing.categoryId == c.categoryId) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate)
            m_categories.append(c);
    }
    return true;
}

bool CategoryRepository::save()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;

    QTextStream out(&file);
    for (const Category &c : m_categories) {
        out << c.toLine() << "\n";
    }
    return true;
}

std::optional<Category> CategoryRepository::findById(const QString &categoryId) const
{
    for (const Category &c : m_categories) {
        if (c.categoryId == categoryId)
            return c;
    }
    return std::nullopt;
}

std::optional<Category> CategoryRepository::findByName(const QString &name) const
{
    for (const Category &c : m_categories) {
        if (c.name.compare(name, Qt::CaseInsensitive) == 0)
            return c;
    }
    return std::nullopt;
}

bool CategoryRepository::existsId(const QString &categoryId) const
{
    return findById(categoryId).has_value();
}

bool CategoryRepository::addCategory(const Category &category)
{
    if (!category.isValid())
        return false;

    if (existsId(category.categoryId))
        return false;

    m_categories.append(category);
    return save();
}

bool CategoryRepository::updateCategory(const QString &categoryId, const Category &updated)
{
    if (!updated.isValid())
        return false;

    for (int i = 0; i < m_categories.size(); ++i) {
        if (m_categories[i].categoryId == categoryId) {
            // If changing ID, check whether new ID conflicts
            if (updated.categoryId != categoryId && existsId(updated.categoryId))
                return false;

            m_categories[i] = updated;
            return save();
        }
    }
    return false;
}
