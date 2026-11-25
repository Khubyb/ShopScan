#ifndef SEASONMANAGER_H
#define SEASONMANAGER_H

#include "SeasonRepository.h"

#include <QDate>
#include <QString>

class SeasonManager
{
public:
    explicit SeasonManager(SeasonRepository *repo, const QString &dataDir);

    SeasonRepository *repository() const { return m_repo; }

    bool validateSeason(const QDate &start, const QDate &end, double discount, QString &errorMsg) const;

    bool addSeason(const QDate &start, const QDate &end, double discount, bool active, QString &errorMsg);
    bool updateSeason(int index, const QDate &start, const QDate &end, double discount, bool active, QString &errorMsg);
    bool toggleSeasonActive(int index, QString &errorMsg);
    bool deleteSeason(int index);

    // Returns the active seasonal discount % for a given date (0.0 if none)
    double getActiveSeasonalDiscountPercentage(const QDate &date = QDate::currentDate()) const;

    // Special discount (Feature 14): max 8%
    double getSpecialDiscountPercentage() const;
    bool setSpecialDiscountPercentage(double percent, QString &errorMsg);

private:
    void loadSpecialDiscount();
    void saveSpecialDiscount();

    SeasonRepository *m_repo = nullptr;
    QString           m_specialDiscountFile;
    double            m_specialDiscountPercent = 0.0;
};

#endif // SEASONMANAGER_H
