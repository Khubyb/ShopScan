#include "Category.h"

#include <QStringList>

Category Category::fromLine(const QString &rawLine)
{
    QString line = rawLine.trimmed();
    if (!line.endsWith('#'))
        return Category();
    line.chop(1);
    line = line.trimmed();

    const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    if (parts.size() < 3)
        return Category();

    Category c;
    c.categoryId = parts[0].trimmed();
    // In case name has multiple words or is tokenized:
    // parts[0] = id, parts[last] = acronym, middle parts = name
    c.acronym = parts.last().trimmed();
    QStringList nameParts;
    for (int i = 1; i < parts.size() - 1; ++i) {
        nameParts << parts[i];
    }
    c.name = nameParts.join(" ").replace('_', ' ').trimmed();

    if (!c.isValid())
        return Category();

    return c;
}

QString Category::toLine() const
{
    QString formattedName = name.trimmed();
    formattedName.replace(' ', '_');

    return QString("%1 %2 %3 #")
        .arg(categoryId.trimmed())
        .arg(formattedName)
        .arg(acronym.trimmed().toUpper());
}
