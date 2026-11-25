#ifndef CATEGORYREPOSITORY_H
#define CATEGORYREPOSITORY_H

#include "Category.h"

#include <QList>
#include <QString>
#include <optional>

class CategoryRepository
{
public:
    explicit CategoryRepository(const QString &filePath);

    bool load();
    bool save();

    const QList<Category> &all() const { return m_categories; }
    int count() const { return m_categories.size(); }

    std::optional<Category> findById(const QString &categoryId) const;
    std::optional<Category> findByName(const QString &name) const;

    bool addCategory(const Category &category);
    bool updateCategory(const QString &categoryId, const Category &updated);
    bool existsId(const QString &categoryId) const;

    QString filePath() const { return m_filePath; }

private:
    QString m_filePath;
    QList<Category> m_categories;
};

#endif // CATEGORYREPOSITORY_H
