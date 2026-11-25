#ifndef SEASONMANAGEMENTPAGE_H
#define SEASONMANAGEMENTPAGE_H

#include "SeasonManager.h"
#include "SeasonRepository.h"

#include <QWidget>

class QTableWidget;
class QLineEdit;
class QLabel;

class SeasonManagementPage : public QWidget
{
    Q_OBJECT

public:
    explicit SeasonManagementPage(SeasonManager    *seasonMgr,
                                  SeasonRepository *seasonRepo,
                                  QWidget          *parent = nullptr);

    void refresh();

private slots:
    void onAddSeason();
    void onEditSeason();
    void onToggleActive();
    void onDeleteSeason();
    void onSaveSpecialDiscount();

private:
    void buildUi();

    SeasonManager    *m_seasonMgr  = nullptr;
    SeasonRepository *m_seasonRepo = nullptr;

    QTableWidget *m_table            = nullptr;
    QLineEdit    *m_specialDiscEdit  = nullptr;
    QLabel       *m_specialStatusLbl = nullptr;
    QLabel       *m_activeSeasonMsg  = nullptr;
};

#endif // SEASONMANAGEMENTPAGE_H
