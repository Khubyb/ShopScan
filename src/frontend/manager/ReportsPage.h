#ifndef REPORTSPAGE_H
#define REPORTSPAGE_H

#include "ReportRepository.h"
#include "SalesReport.h"

#include <QWidget>

class QTabWidget;
class QTableWidget;
class QComboBox;
class QDateEdit;
class QLabel;

class ReportsPage : public QWidget
{
    Q_OBJECT

public:
    explicit ReportsPage(ReportRepository *reportRepo, QWidget *parent = nullptr);

    void refresh();

private slots:
    void onCashFilterChanged();
    void onSalesSummaryFilterChanged();
    void onExportCsv();
    void onPrintPdf();

private:
    void buildUi();
    QWidget *buildReportATab();
    QWidget *buildReportBTab();
    QWidget *buildReportCTab();
    QWidget *buildReportDTab();
    QWidget *buildReportETab();
    QWidget *buildReportFTab();

    void loadReportA();
    void loadReportB();
    void loadReportC();
    void loadReportD();
    void loadReportE();
    void loadReportF();

    ReportRepository *m_repo = nullptr;

    QTabWidget   *m_tabs       = nullptr;

    // Report A
    QTableWidget *m_tableA     = nullptr;
    QLabel       *m_totalA     = nullptr;

    // Report B
    QTableWidget *m_tableB     = nullptr;
    QLabel       *m_totalB     = nullptr;

    // Report C
    QComboBox    *m_cashPeriod = nullptr;
    QDateEdit    *m_cashStart  = nullptr;
    QDateEdit    *m_cashEnd    = nullptr;
    QTableWidget *m_tableC     = nullptr;
    QLabel       *m_totalC     = nullptr;

    // Report D
    QDateEdit    *m_sumStart   = nullptr;
    QDateEdit    *m_sumEnd     = nullptr;
    QLabel       *m_sumGross   = nullptr;
    QLabel       *m_sumDisc    = nullptr;
    QLabel       *m_sumTax     = nullptr;
    QLabel       *m_sumNet     = nullptr;
    QLabel       *m_sumOrders  = nullptr;

    // Report E
    QTableWidget *m_tableE     = nullptr;

    // Report F
    QTableWidget *m_tableF     = nullptr;
};

#endif // REPORTSPAGE_H
