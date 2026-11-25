#ifndef SEASONREPOSITORY_H
#define SEASONREPOSITORY_H

#include "Season.h"

#include <QList>
#include <QString>
#include <optional>

class SeasonRepository
{
public:
    explicit SeasonRepository(const QString &filePath);

    bool load();
    bool save();

    const QList<Season> &all() const { return m_seasons; }
    int count() const { return m_seasons.size(); }

    bool addSeason(const Season &season);
    bool updateSeason(int index, const Season &updated);
    bool removeSeason(int index);
    bool setSeasonActive(int index, bool active);

    std::optional<Season> findActiveSeasonForDate(const QDate &date) const;

    QString filePath() const { return m_filePath; }

private:
    QString       m_filePath;
    QList<Season> m_seasons;
};

#endif // SEASONREPOSITORY_H
