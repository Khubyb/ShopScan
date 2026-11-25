#include "ReportsPage.h"
#include "PDFGenerator.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QFrame>
#include <QComboBox>
#include <QDateEdit>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QFile>
#include <QTextStream>

namespace {
void prepareReportTable(QTableWidget *table)
{
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setMinimumHeight(38);
    table->setStyleSheet(
        "QTableWidget { background-color: #0f172a; color: #f8fafc; gridline-color: #1e293b; "
        "border: 1px solid #1e293b; border-radius: 8px; alternate-background-color: #172133; "
        "selection-background-color: #0284c7; selection-color: #ffffff; }"
        "QTableWidget::item { padding: 6px 10px; border-bottom: 1px solid #1e293b; font-size: 13px; }"
        "QHeaderView::section { background-color: #1e293b; color: #38bdf8; font-weight: bold; "
        "font-size: 12px; padding: 8px 10px; border: none; border-bottom: 2px solid #0284c7; }");
}
}

ReportsPage::ReportsPage(ReportRepository *reportRepo, QWidget *parent)
    : QWidget(parent)
    , m_repo(reportRepo)
{
    buildUi();
}

void ReportsPage::buildUi()
{
    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(14);
    mainLay->setContentsMargins(24, 24, 24, 24);

    // Header
    QHBoxLayout *topLay = new QHBoxLayout;
    QLabel *title = new QLabel("Reports");
    title->setObjectName("pageTitle");
    topLay->addWidget(title);
    topLay->addStretch();

    mainLay->addLayout(topLay);

    // Tabs for all 6 reports
    m_tabs = new QTabWidget(this);
    m_tabs->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #334155; background-color: #0f172a; border-radius: 8px; padding: 8px; } "
        "QTabBar::tab { background: #1e293b; color: #94a3b8; font-weight: bold; font-size: 12px; "
        "padding: 10px 18px; border-top-left-radius: 6px; border-top-right-radius: 6px; margin-right: 4px; } "
        "QTabBar::tab:selected { background: #0284c7; color: #ffffff; font-weight: bold; border-bottom: 2px solid #38bdf8; } "
        "QTabBar::tab:hover:!selected { background: #334155; color: #f8fafc; }");
    m_tabs->addTab(buildReportATab(), "Incomplete Orders");
    m_tabs->addTab(buildReportBTab(), "Completed Orders");
    m_tabs->addTab(buildReportCTab(), "Cash Sales");
    m_tabs->addTab(buildReportDTab(), "All Sales Summary");
    m_tabs->addTab(buildReportETab(), "Top 10 Most Sold");
    m_tabs->addTab(buildReportFTab(), "Highest Remaining Stock");

    mainLay->addWidget(m_tabs, 1);

    refresh();
}

QWidget *ReportsPage::buildReportATab()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(tab);
    lay->setSpacing(10);
    lay->setContentsMargins(10, 10, 10, 10);

    m_tableA = new QTableWidget(0, 6, this);
    m_tableA->setHorizontalHeaderLabels({"#", "Order ID", "Customer Name", "Order Date", "Order Status", "Total Bill (PKR)"});
    prepareReportTable(m_tableA);
    m_tableA->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableA->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_tableA->setColumnWidth(0, 48);
    m_tableA->setColumnWidth(1, 100);
    m_tableA->setColumnWidth(4, 130);
    m_tableA->setColumnWidth(5, 140);
    m_tableA->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableA->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_tableA, 1);

    m_totalA = new QLabel("Total Incomplete Orders Amount: PKR 0.00");
    m_totalA->setStyleSheet("font-size: 14px; font-weight: bold; color: #dc2626; padding: 6px 0;");
    m_totalA->setAlignment(Qt::AlignRight);
    lay->addWidget(m_totalA);

    return tab;
}

QWidget *ReportsPage::buildReportBTab()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(tab);
    lay->setSpacing(10);
    lay->setContentsMargins(10, 10, 10, 10);

    m_tableB = new QTableWidget(0, 6, this);
    m_tableB->setHorizontalHeaderLabels({"#", "Order ID", "Customer Name", "Date", "Payment Status", "Total Bill (PKR)"});
    prepareReportTable(m_tableB);
    m_tableB->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableB->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_tableB->setColumnWidth(0, 48);
    m_tableB->setColumnWidth(1, 100);
    m_tableB->setColumnWidth(4, 140); // Payment Status fully visible
    m_tableB->setColumnWidth(5, 140);
    m_tableB->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableB->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_tableB, 1);

    m_totalB = new QLabel("Total Completed Orders Amount: PKR 0.00");
    m_totalB->setStyleSheet("font-size: 14px; font-weight: bold; color: #16a34a; padding: 6px 0;");
    m_totalB->setAlignment(Qt::AlignRight);
    lay->addWidget(m_totalB);

    return tab;
}

QWidget *ReportsPage::buildReportCTab()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(tab);
    lay->setSpacing(10);

    QHBoxLayout *ctrlLay = new QHBoxLayout;
    QLabel *lbl = new QLabel("Select Cash Sales Period:");
    lbl->setStyleSheet("font-weight: 600; font-size: 13px;");
    ctrlLay->addWidget(lbl);

    m_cashPeriod = new QComboBox;
    m_cashPeriod->addItem("Daily (Today)", 0);
    m_cashPeriod->addItem("Weekly (Past 7 Days)", 1);
    m_cashPeriod->addItem("Monthly (Current Month)", 2);
    m_cashPeriod->addItem("Yearly (Current Year)", 3);
    m_cashPeriod->addItem("User-Specified Date Range", 4);
    m_cashPeriod->setMinimumHeight(36);
    connect(m_cashPeriod, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ReportsPage::onCashFilterChanged);
    ctrlLay->addWidget(m_cashPeriod);

    m_cashStart = new QDateEdit(QDate::currentDate().addDays(-7));
    m_cashStart->setCalendarPopup(true);
    m_cashStart->setDisplayFormat("yyyy-MM-dd");
    m_cashStart->setMinimumHeight(36);
    m_cashStart->setVisible(false);

    m_cashEnd = new QDateEdit(QDate::currentDate());
    m_cashEnd->setCalendarPopup(true);
    m_cashEnd->setDisplayFormat("yyyy-MM-dd");
    m_cashEnd->setMinimumHeight(36);
    m_cashEnd->setVisible(false);

    connect(m_cashStart, &QDateEdit::dateChanged, this, &ReportsPage::onCashFilterChanged);
    connect(m_cashEnd, &QDateEdit::dateChanged, this, &ReportsPage::onCashFilterChanged);

    ctrlLay->addWidget(m_cashStart);
    ctrlLay->addWidget(m_cashEnd);
    ctrlLay->addStretch();
    lay->addLayout(ctrlLay);

    m_tableC = new QTableWidget(0, 6, this);
    m_tableC->setHorizontalHeaderLabels({"#", "Order ID", "Customer Name", "Date", "Status", "Cash Amount (PKR)"});
    prepareReportTable(m_tableC);
    m_tableC->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableC->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_tableC->setColumnWidth(0, 48);
    m_tableC->setColumnWidth(1, 100);
    m_tableC->setColumnWidth(4, 120);
    m_tableC->setColumnWidth(5, 140);
    m_tableC->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableC->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_tableC, 1);

    m_totalC = new QLabel("Total Cash Sales for Period: PKR 0.00");
    m_totalC->setStyleSheet("font-size: 14px; font-weight: bold; color: #0284c7; padding: 6px 0;");
    m_totalC->setAlignment(Qt::AlignRight);
    lay->addWidget(m_totalC);

    return tab;
}

QWidget *ReportsPage::buildReportDTab()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(tab);
    lay->setSpacing(16);

    QHBoxLayout *filterLay = new QHBoxLayout;
    QLabel *flbl = new QLabel("Date Range Filter:");
    flbl->setStyleSheet("font-weight: 600; font-size: 13px;");
    filterLay->addWidget(flbl);

    m_sumStart = new QDateEdit(QDate(QDate::currentDate().year(), 1, 1));
    m_sumStart->setCalendarPopup(true);
    m_sumStart->setDisplayFormat("yyyy-MM-dd");
    m_sumStart->setMinimumHeight(36);

    m_sumEnd = new QDateEdit(QDate::currentDate());
    m_sumEnd->setCalendarPopup(true);
    m_sumEnd->setDisplayFormat("yyyy-MM-dd");
    m_sumEnd->setMinimumHeight(36);

    connect(m_sumStart, &QDateEdit::dateChanged, this, &ReportsPage::onSalesSummaryFilterChanged);
    connect(m_sumEnd, &QDateEdit::dateChanged, this, &ReportsPage::onSalesSummaryFilterChanged);

    filterLay->addWidget(new QLabel("From:"));
    filterLay->addWidget(m_sumStart);
    filterLay->addWidget(new QLabel("To:"));
    filterLay->addWidget(m_sumEnd);
    filterLay->addStretch();
    lay->addLayout(filterLay);

    // Summary Cards Grid
    QGridLayout *grid = new QGridLayout;
    grid->setSpacing(14);

    auto makeCard = [](const QString &title, QLabel *&valLbl, const QString &color) -> QWidget* {
        QFrame *card = new QFrame;
        card->setObjectName("panel");
        card->setStyleSheet(
            "QFrame#panel { background-color: #0f172a; border: 1px solid #1e293b; border-radius: 8px; }");
        QVBoxLayout *cl = new QVBoxLayout(card);
        cl->setContentsMargins(16, 14, 16, 14);
        cl->setSpacing(8);
        QLabel *tl = new QLabel(title);
        tl->setStyleSheet("font-size: 13px; font-weight: 600; color: #94a3b8;");
        tl->setMinimumHeight(24);
        valLbl = new QLabel("PKR 0.00");
        valLbl->setStyleSheet(QString("font-size: 20px; font-weight: bold; color: %1;").arg(color));
        valLbl->setMinimumHeight(32);
        cl->addWidget(tl);
        cl->addWidget(valLbl);
        return card;
    };

    grid->addWidget(makeCard("Total Sales (Gross)", m_sumGross, "#38bdf8"), 0, 0);
    grid->addWidget(makeCard("Total Discounts (All)", m_sumDisc, "#d97706"), 0, 1);
    grid->addWidget(makeCard("Total Tax Collected", m_sumTax, "#a855f7"), 1, 0);
    grid->addWidget(makeCard("Total Net Payable", m_sumNet, "#10b981"), 1, 1);
    grid->addWidget(makeCard("Number of Completed Orders", m_sumOrders, "#0284c7"), 2, 0, 1, 2);

    lay->addLayout(grid);
    lay->addStretch();

    return tab;
}

QWidget *ReportsPage::buildReportETab()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(tab);
    lay->setSpacing(10);
    lay->setContentsMargins(10, 10, 10, 10);

    m_tableE = new QTableWidget(0, 5, this);
    m_tableE->setHorizontalHeaderLabels({"#", "Product Name", "Acronym", "Quantity Sold", "Remaining Stock"});
    prepareReportTable(m_tableE);
    m_tableE->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableE->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_tableE->setColumnWidth(0, 48);
    m_tableE->setColumnWidth(2, 90);
    m_tableE->setColumnWidth(3, 130);
    m_tableE->setColumnWidth(4, 140);
    m_tableE->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableE->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_tableE, 1);

    return tab;
}

QWidget *ReportsPage::buildReportFTab()
{
    QWidget *tab = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(tab);
    lay->setSpacing(10);
    lay->setContentsMargins(10, 10, 10, 10);

    m_tableF = new QTableWidget(0, 5, this);
    m_tableF->setHorizontalHeaderLabels({"#", "Product Name", "Acronym", "Available Quantity", "Category"});
    prepareReportTable(m_tableF);
    m_tableF->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableF->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_tableF->setColumnWidth(0, 48);
    m_tableF->setColumnWidth(2, 90);
    m_tableF->setColumnWidth(3, 160); // Available Quantity fully visible
    m_tableF->setColumnWidth(4, 130);
    m_tableF->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableF->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_tableF, 1);

    return tab;
}

void ReportsPage::refresh()
{
    loadReportA();
    loadReportB();
    loadReportC();
    loadReportD();
    loadReportE();
    loadReportF();
}

void ReportsPage::loadReportA()
{
    m_tableA->setRowCount(0);
    if (!m_repo) return;

    double sum = 0.0;
    const auto list = m_repo->getIncompleteOrders(sum);

    for (int i = 0; i < list.size(); ++i) {
        const auto &it = list[i];
        m_tableA->insertRow(i);

        QTableWidgetItem *itemNum = new QTableWidgetItem(QString::number(i + 1));
        itemNum->setTextAlignment(Qt::AlignCenter);
        itemNum->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *item0 = new QTableWidgetItem(it.orderId);
        item0->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item1 = new QTableWidgetItem(it.customerName);
        QTableWidgetItem *item2 = new QTableWidgetItem(it.date + " " + it.time);
        item2->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item3 = new QTableWidgetItem(it.status.toUpper());
        item3->setTextAlignment(Qt::AlignCenter);
        item3->setForeground(QBrush(QColor("#f59e0b")));
        item3->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *item4 = new QTableWidgetItem(QString("PKR %1").arg(it.totalAmount, 0, 'f', 2));
        item4->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        item4->setFont(QFont("Segoe UI", 9, QFont::Bold));

        m_tableA->setItem(i, 0, itemNum);
        m_tableA->setItem(i, 1, item0);
        m_tableA->setItem(i, 2, item1);
        m_tableA->setItem(i, 3, item2);
        m_tableA->setItem(i, 4, item3);
        m_tableA->setItem(i, 5, item4);
    }
    m_totalA->setText(QString("Total Incomplete Orders: %1 · Amount: PKR %2").arg(list.size()).arg(sum, 0, 'f', 2));
}

void ReportsPage::loadReportB()
{
    m_tableB->setRowCount(0);
    if (!m_repo) return;

    double sum = 0.0;
    const auto list = m_repo->getCompletedOrders(sum);

    for (int i = 0; i < list.size(); ++i) {
        const auto &it = list[i];
        m_tableB->insertRow(i);

        QTableWidgetItem *itemNum = new QTableWidgetItem(QString::number(i + 1));
        itemNum->setTextAlignment(Qt::AlignCenter);
        itemNum->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *item0 = new QTableWidgetItem(it.orderId);
        item0->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item1 = new QTableWidgetItem(it.customerName);
        QTableWidgetItem *item2 = new QTableWidgetItem(it.date + " " + it.time);
        item2->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item3 = new QTableWidgetItem(it.status.toUpper());
        item3->setTextAlignment(Qt::AlignCenter);
        item3->setForeground(QBrush(QColor("#10b981")));
        item3->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *item4 = new QTableWidgetItem(QString("PKR %1").arg(it.totalAmount, 0, 'f', 2));
        item4->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        item4->setFont(QFont("Segoe UI", 9, QFont::Bold));

        m_tableB->setItem(i, 0, itemNum);
        m_tableB->setItem(i, 1, item0);
        m_tableB->setItem(i, 2, item1);
        m_tableB->setItem(i, 3, item2);
        m_tableB->setItem(i, 4, item3);
        m_tableB->setItem(i, 5, item4);
    }
    m_totalB->setText(QString("Total Completed Orders: %1 · Amount: PKR %2").arg(list.size()).arg(sum, 0, 'f', 2));
}

void ReportsPage::loadReportC()
{
    m_tableC->setRowCount(0);
    if (!m_repo) return;

    const int pIdx = m_cashPeriod->currentIndex();
    ReportRepository::CashPeriod period = static_cast<ReportRepository::CashPeriod>(pIdx);

    double sum = 0.0;
    const auto list = m_repo->getCashSales(period, m_cashStart->date(), m_cashEnd->date(), sum);

    for (int i = 0; i < list.size(); ++i) {
        const auto &it = list[i];
        m_tableC->insertRow(i);

        QTableWidgetItem *itemNum = new QTableWidgetItem(QString::number(i + 1));
        itemNum->setTextAlignment(Qt::AlignCenter);
        itemNum->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *item0 = new QTableWidgetItem(it.orderId);
        item0->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item1 = new QTableWidgetItem(it.customerName);
        QTableWidgetItem *item2 = new QTableWidgetItem(it.date + " " + it.time);
        item2->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item3 = new QTableWidgetItem(it.status.toUpper());
        item3->setTextAlignment(Qt::AlignCenter);
        item3->setForeground(QBrush(QColor("#0284c7")));
        item3->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *item4 = new QTableWidgetItem(QString("PKR %1").arg(it.totalAmount, 0, 'f', 2));
        item4->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        item4->setFont(QFont("Segoe UI", 9, QFont::Bold));

        m_tableC->setItem(i, 0, itemNum);
        m_tableC->setItem(i, 1, item0);
        m_tableC->setItem(i, 2, item1);
        m_tableC->setItem(i, 3, item2);
        m_tableC->setItem(i, 4, item3);
        m_tableC->setItem(i, 5, item4);
    }
    m_totalC->setText(QString("Total Cash Orders: %1 · Cash Sales Total: PKR %2").arg(list.size()).arg(sum, 0, 'f', 2));
}

void ReportsPage::loadReportD()
{
    if (!m_repo) return;
    const auto rep = m_repo->getAllSalesSummary(m_sumStart->date(), m_sumEnd->date());

    m_sumGross->setText(QString("PKR %1").arg(rep.grossSales, 0, 'f', 2));
    m_sumDisc->setText(QString("PKR %1").arg(rep.totalDiscounts, 0, 'f', 2));
    m_sumTax->setText(QString("PKR %1").arg(rep.totalTax, 0, 'f', 2));
    m_sumNet->setText(QString("PKR %1").arg(rep.totalPayable, 0, 'f', 2));
    m_sumOrders->setText(QString("%1 orders completed").arg(rep.orderCount));
}

void ReportsPage::loadReportE()
{
    m_tableE->setRowCount(0);
    if (!m_repo) return;

    const auto list = m_repo->getTop10MostSoldProducts();
    for (int i = 0; i < list.size(); ++i) {
        const auto &it = list[i];
        m_tableE->insertRow(i);

        QTableWidgetItem *item0 = new QTableWidgetItem(QString::number(i + 1));
        item0->setTextAlignment(Qt::AlignCenter);
        item0->setFont(QFont("Segoe UI", 10, QFont::Bold));

        QTableWidgetItem *item1 = new QTableWidgetItem(it.name);
        QTableWidgetItem *item2 = new QTableWidgetItem(it.acronym);
        item2->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *item3 = new QTableWidgetItem(QString::number(it.quantitySold));
        item3->setTextAlignment(Qt::AlignCenter);
        item3->setFont(QFont("Segoe UI", 10, QFont::Bold));
        item3->setForeground(QBrush(QColor("#0284c7")));

        QTableWidgetItem *item4 = new QTableWidgetItem(QString::number(it.remainingStock));
        item4->setTextAlignment(Qt::AlignCenter);

        m_tableE->setItem(i, 0, item0);
        m_tableE->setItem(i, 1, item1);
        m_tableE->setItem(i, 2, item2);
        m_tableE->setItem(i, 3, item3);
        m_tableE->setItem(i, 4, item4);
    }
}

void ReportsPage::loadReportF()
{
    m_tableF->setRowCount(0);
    if (!m_repo) return;

    const auto list = m_repo->getTop10HighestRemainingStock();
    for (int i = 0; i < list.size(); ++i) {
        const auto &it = list[i];
        m_tableF->insertRow(i);

        QTableWidgetItem *item0 = new QTableWidgetItem(QString::number(i + 1));
        item0->setTextAlignment(Qt::AlignCenter);
        item0->setFont(QFont("Segoe UI", 10, QFont::Bold));

        QTableWidgetItem *item1 = new QTableWidgetItem(it.name);
        QTableWidgetItem *item2 = new QTableWidgetItem(it.acronym);
        item2->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *item3 = new QTableWidgetItem(QString::number(it.availableQty));
        item3->setTextAlignment(Qt::AlignCenter);
        item3->setFont(QFont("Segoe UI", 10, QFont::Bold));
        item3->setForeground(QBrush(QColor("#16a34a")));

        QTableWidgetItem *item4 = new QTableWidgetItem(it.category);
        item4->setTextAlignment(Qt::AlignCenter);

        m_tableF->setItem(i, 0, item0);
        m_tableF->setItem(i, 1, item1);
        m_tableF->setItem(i, 2, item2);
        m_tableF->setItem(i, 3, item3);
        m_tableF->setItem(i, 4, item4);
    }
}

void ReportsPage::onCashFilterChanged()
{
    const bool isCustom = (m_cashPeriod->currentIndex() == 4);
    m_cashStart->setVisible(isCustom);
    m_cashEnd->setVisible(isCustom);
    loadReportC();
}

void ReportsPage::onSalesSummaryFilterChanged()
{
    loadReportD();
}

void ReportsPage::onExportCsv()
{
    if (!m_repo) return;

    const int curTab = m_tabs->currentIndex();
    QString csvContent;
    QString defaultFilename;

    if (curTab == 0) {
        double sum = 0.0;
        csvContent = SalesReport::exportOrdersToCsv(m_repo->getIncompleteOrders(sum), sum);
        defaultFilename = "Incomplete_Orders_Report.csv";
    } else if (curTab == 1) {
        double sum = 0.0;
        csvContent = SalesReport::exportOrdersToCsv(m_repo->getCompletedOrders(sum), sum);
        defaultFilename = "Completed_Orders_Report.csv";
    } else if (curTab == 2) {
        double sum = 0.0;
        const auto period = static_cast<ReportRepository::CashPeriod>(m_cashPeriod->currentIndex());
        csvContent = SalesReport::exportOrdersToCsv(m_repo->getCashSales(period, m_cashStart->date(), m_cashEnd->date(), sum), sum);
        defaultFilename = "Cash_Sales_Report.csv";
    } else if (curTab == 3) {
        const auto sum = m_repo->getAllSalesSummary(m_sumStart->date(), m_sumEnd->date());
        const QString range = m_sumStart->date().toString("yyyy-MM-dd") + " to " + m_sumEnd->date().toString("yyyy-MM-dd");
        csvContent = SalesReport::exportSummaryToCsv(sum, range);
        defaultFilename = "Sales_Summary_Report.csv";
    } else if (curTab == 4) {
        csvContent = SalesReport::exportProductSalesToCsv(m_repo->getTop10MostSoldProducts());
        defaultFilename = "Top_10_Most_Sold_Products.csv";
    } else if (curTab == 5) {
        csvContent = SalesReport::exportStockReportToCsv(m_repo->getTop10HighestRemainingStock());
        defaultFilename = "Top_10_Highest_Remaining_Stock.csv";
    }

    const QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultFilename;
    const QString filePath = QFileDialog::getSaveFileName(this, "Export Report to CSV", defaultPath, "CSV Files (*.csv)");

    if (filePath.isEmpty()) return;

    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << csvContent;
        QMessageBox::information(this, "Export Success", "Report exported successfully to:\n" + filePath);
    } else {
        QMessageBox::critical(this, "Export Failed", "Could not write to file:\n" + filePath);
    }
}

void ReportsPage::onPrintPdf()
{
    // Print/PDF can be extended if needed
}
