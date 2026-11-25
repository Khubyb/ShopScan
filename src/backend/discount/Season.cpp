#include "Season.h"

#include <QStringList>

Season Season::fromLine(const QString &rawLine)
{
    QString line = rawLine.trimmed();
    if (!line.endsWith('#'))
        return Season();
    line.chop(1);
    line = line.trimmed();

    const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    if (parts.size() < 4)
        return Season();

    Season s;
    s.startDate = QDate::fromString(parts[0].trimmed(), "yyyy-MM-dd");
    s.endDate   = QDate::fromString(parts[1].trimmed(), "yyyy-MM-dd");

    bool ok = false;
    s.discountPercentage = parts[2].toDouble(&ok);
    if (!ok) return Season();

    const QString activeStr = parts[3].trimmed().toLower();
    s.isActive = (activeStr == "true" || activeStr == "1" || activeStr == "yes");

    if (!s.isValid())
        return Season();

    return s;
}

QString Season::toLine() const
{
    return QString("%1 %2 %3 %4 #")
        .arg(startDate.toString("yyyy-MM-dd"))
        .arg(endDate.toString("yyyy-MM-dd"))
        .arg(discountPercentage, 0, 'f', 2)
        .arg(isActive ? "true" : "false");
}
