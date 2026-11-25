#include "SeasonRepository.h"

#include <QFile>
#include <QTextStream>

SeasonRepository::SeasonRepository(const QString &filePath)
    : m_filePath(filePath)
{}

bool SeasonRepository::load()
{
    m_seasons.clear();

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;
        Season s = Season::fromLine(line);
        if (s.isValid())
            m_seasons.append(s);
    }
    return true;
}

bool SeasonRepository::save()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;

    QTextStream out(&file);
    for (const Season &s : m_seasons) {
        out << s.toLine() << "\n";
    }
    return true;
}

bool SeasonRepository::addSeason(const Season &season)
{
    if (!season.isValid())
        return false;

    m_seasons.append(season);
    return save();
}

bool SeasonRepository::updateSeason(int index, const Season &updated)
{
    if (index < 0 || index >= m_seasons.size() || !updated.isValid())
        return false;

    m_seasons[index] = updated;
    return save();
}

bool SeasonRepository::removeSeason(int index)
{
    if (index < 0 || index >= m_seasons.size())
        return false;

    m_seasons.removeAt(index);
    return save();
}

bool SeasonRepository::setSeasonActive(int index, bool active)
{
    if (index < 0 || index >= m_seasons.size())
        return false;

    m_seasons[index].isActive = active;
    return save();
}

std::optional<Season> SeasonRepository::findActiveSeasonForDate(const QDate &date) const
{
    for (const Season &s : m_seasons) {
        if (s.isCurrentDateWithin(date))
            return s;
    }
    return std::nullopt;
}
