#include "SeasonManager.h"

#include <QFile>
#include <QTextStream>

SeasonManager::SeasonManager(SeasonRepository *repo, const QString &dataDir)
    : m_repo(repo)
    , m_specialDiscountFile(dataDir + "/SpecialDiscount.txt")
{
    loadSpecialDiscount();
}

bool SeasonManager::validateSeason(const QDate &start, const QDate &end, double discount, QString &errorMsg) const
{
    if (!start.isValid() || !end.isValid()) {
        errorMsg = "Start date and End date must be valid.";
        return false;
    }
    if (start > end) {
        errorMsg = "Start date cannot be after End date.";
        return false;
    }
    if (discount < 0.0 || discount > 100.0) {
        errorMsg = "Discount percentage must be between 0% and 100%.";
        return false;
    }
    return true;
}

bool SeasonManager::addSeason(const QDate &start, const QDate &end, double discount, bool active, QString &errorMsg)
{
    if (!validateSeason(start, end, discount, errorMsg))
        return false;

    if (!m_repo) {
        errorMsg = "Season repository is not available.";
        return false;
    }

    // If making active, check for overlapping active seasons
    if (active) {
        for (const Season &s : m_repo->all()) {
            if (s.isActive) {
                if (start <= s.endDate && end >= s.startDate) {
                    errorMsg = "Cannot activate: overlaps with another active season (" +
                               s.startDate.toString("yyyy-MM-dd") + " to " +
                               s.endDate.toString("yyyy-MM-dd") + ").";
                    return false;
                }
            }
        }
    }

    Season s;
    s.startDate = start;
    s.endDate = end;
    s.discountPercentage = discount;
    s.isActive = active;

    if (!m_repo->addSeason(s)) {
        errorMsg = "Failed to save season to Seasons.txt.";
        return false;
    }
    return true;
}

bool SeasonManager::updateSeason(int index, const QDate &start, const QDate &end, double discount, bool active, QString &errorMsg)
{
    if (!validateSeason(start, end, discount, errorMsg))
        return false;

    if (!m_repo) {
        errorMsg = "Season repository is not available.";
        return false;
    }

    if (active) {
        const auto &all = m_repo->all();
        for (int i = 0; i < all.size(); ++i) {
            if (i != index && all[i].isActive) {
                if (start <= all[i].endDate && end >= all[i].startDate) {
                    errorMsg = "Cannot activate: overlaps with another active season (" +
                               all[i].startDate.toString("yyyy-MM-dd") + " to " +
                               all[i].endDate.toString("yyyy-MM-dd") + ").";
                    return false;
                }
            }
        }
    }

    Season s;
    s.startDate = start;
    s.endDate = end;
    s.discountPercentage = discount;
    s.isActive = active;

    if (!m_repo->updateSeason(index, s)) {
        errorMsg = "Failed to update season in Seasons.txt.";
        return false;
    }
    return true;
}

bool SeasonManager::toggleSeasonActive(int index, QString &errorMsg)
{
    if (!m_repo || index < 0 || index >= m_repo->count()) {
        errorMsg = "Invalid season index.";
        return false;
    }

    const Season s = m_repo->all().at(index);
    const bool newActive = !s.isActive;

    if (newActive) {
        const auto &all = m_repo->all();
        for (int i = 0; i < all.size(); ++i) {
            if (i != index && all[i].isActive) {
                if (s.startDate <= all[i].endDate && s.endDate >= all[i].startDate) {
                    errorMsg = "Cannot activate: overlaps with another active season (" +
                               all[i].startDate.toString("yyyy-MM-dd") + " to " +
                               all[i].endDate.toString("yyyy-MM-dd") + ").";
                    return false;
                }
            }
        }
    }

    return m_repo->setSeasonActive(index, newActive);
}

bool SeasonManager::deleteSeason(int index)
{
    return m_repo && m_repo->removeSeason(index);
}

double SeasonManager::getActiveSeasonalDiscountPercentage(const QDate &date) const
{
    if (!m_repo) return 0.0;
    auto s = m_repo->findActiveSeasonForDate(date);
    return s.has_value() ? s->discountPercentage : 0.0;
}

double SeasonManager::getSpecialDiscountPercentage() const
{
    return m_specialDiscountPercent;
}

bool SeasonManager::setSpecialDiscountPercentage(double percent, QString &errorMsg)
{
    if (percent < 0.0 || percent > 8.0) {
        errorMsg = "Special discount cannot exceed 8% (allowed: 0% to 8%).";
        return false;
    }
    m_specialDiscountPercent = percent;
    saveSpecialDiscount();
    return true;
}

void SeasonManager::loadSpecialDiscount()
{
    m_specialDiscountPercent = 0.0;
    QFile file(m_specialDiscountFile);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        QString line = in.readLine().trimmed();
        bool ok = false;
        double val = line.toDouble(&ok);
        if (ok && val >= 0.0 && val <= 8.0)
            m_specialDiscountPercent = val;
    }
}

void SeasonManager::saveSpecialDiscount()
{
    QFile file(m_specialDiscountFile);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QTextStream out(&file);
        out << QString::number(m_specialDiscountPercent, 'f', 2) << "\n";
    }
}
