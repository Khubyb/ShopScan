#include "SeasonManagementPage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QDateEdit>
#include <QCheckBox>
#include <QDialog>
#include <QDoubleValidator>
#include <QMessageBox>
#include <QGroupBox>

// Small dialog for adding or editing a season
class SeasonEditDialog : public QDialog
{
public:
    SeasonEditDialog(const Season *existing, QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(existing ? "Edit Season" : "Add Discount Season");
        setFixedWidth(360);

        QVBoxLayout *lay = new QVBoxLayout(this);
        lay->setSpacing(12);

        QFormLayout *form = new QFormLayout;
        startDateEdit = new QDateEdit(existing ? existing->startDate : QDate::currentDate());
        startDateEdit->setCalendarPopup(true);
        startDateEdit->setDisplayFormat("yyyy-MM-dd");

        endDateEdit = new QDateEdit(existing ? existing->endDate : QDate::currentDate().addDays(14));
        endDateEdit->setCalendarPopup(true);
        endDateEdit->setDisplayFormat("yyyy-MM-dd");

        discEdit = new QLineEdit(existing ? QString::number(existing->discountPercentage, 'f', 1) : "10.0");
        discEdit->setValidator(new QDoubleValidator(0.0, 100.0, 2, this));

        activeCheck = new QCheckBox("Active season (apply during billing)");
        activeCheck->setChecked(existing ? existing->isActive : true);

        form->addRow("Start Date:", startDateEdit);
        form->addRow("End Date:", endDateEdit);
        form->addRow("Discount (%):", discEdit);
        form->addRow("", activeCheck);

        lay->addLayout(form);

        QHBoxLayout *btnLay = new QHBoxLayout;
        QPushButton *cancelBtn = new QPushButton("Cancel");
        connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
        QPushButton *saveBtn = new QPushButton("Save");
        saveBtn->setObjectName("primaryButton");
        connect(saveBtn, &QPushButton::clicked, this, &QDialog::accept);

        btnLay->addWidget(cancelBtn);
        btnLay->addWidget(saveBtn);
        lay->addLayout(btnLay);
    }

    QDateEdit *startDateEdit;
    QDateEdit *endDateEdit;
    QLineEdit *discEdit;
    QCheckBox *activeCheck;
};

SeasonManagementPage::SeasonManagementPage(SeasonManager    *seasonMgr,
                                           SeasonRepository *seasonRepo,
                                           QWidget          *parent)
    : QWidget(parent)
    , m_seasonMgr(seasonMgr)
    , m_seasonRepo(seasonRepo)
{
    buildUi();
}

void SeasonManagementPage::buildUi()
{
    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(16);
    mainLay->setContentsMargins(24, 24, 24, 24);

    // Title
    QHBoxLayout *topLay = new QHBoxLayout;
    QLabel *title = new QLabel("Seasons");
    title->setObjectName("pageTitle");
    topLay->addWidget(title);
    topLay->addStretch();

    QPushButton *addBtn = new QPushButton("+ Add New Season");
    addBtn->setObjectName("primaryButton");
    addBtn->setMinimumHeight(40);
    connect(addBtn, &QPushButton::clicked, this, &SeasonManagementPage::onAddSeason);
    topLay->addWidget(addBtn);

    mainLay->addLayout(topLay);

    // Active Season Notice
    m_activeSeasonMsg = new QLabel;
    m_activeSeasonMsg->setStyleSheet("padding: 8px 14px; background-color: #ecfdf5; color: #047857; border: 1px solid #a7f3d0; border-radius: 6px; font-weight: 500; font-size: 13px;");
    mainLay->addWidget(m_activeSeasonMsg);

    // Table
    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({"Start Date", "End Date", "Discount (%)", "Status", "Applicable Today?"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mainLay->addWidget(m_table, 1);

    // Season Actions
    QHBoxLayout *actionLay = new QHBoxLayout;

    QPushButton *toggleBtn = new QPushButton("Change Status");
    toggleBtn->setMinimumHeight(38);
    toggleBtn->setCursor(Qt::PointingHandCursor);
    toggleBtn->setStyleSheet(
        "QPushButton { background-color: #0284c7; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #38bdf8; } "
        "QPushButton:hover { background-color: #0369a1; } QPushButton:pressed { background-color: #075985; }");
    connect(toggleBtn, &QPushButton::clicked, this, &SeasonManagementPage::onToggleActive);

    QPushButton *editBtn = new QPushButton("Edit Season");
    editBtn->setMinimumHeight(38);
    editBtn->setCursor(Qt::PointingHandCursor);
    editBtn->setStyleSheet(
        "QPushButton { background-color: #f59e0b; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #fcd34d; } "
        "QPushButton:hover { background-color: #d97706; } QPushButton:pressed { background-color: #b45309; }");
    connect(editBtn, &QPushButton::clicked, this, &SeasonManagementPage::onEditSeason);

    QPushButton *delBtn = new QPushButton("Delete Season");
    delBtn->setMinimumHeight(38);
    delBtn->setCursor(Qt::PointingHandCursor);
    delBtn->setStyleSheet(
        "QPushButton { background-color: #ef4444; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #fca5a5; } "
        "QPushButton:hover { background-color: #dc2626; } QPushButton:pressed { background-color: #b91c1c; }");
    connect(delBtn, &QPushButton::clicked, this, &SeasonManagementPage::onDeleteSeason);

    actionLay->addWidget(toggleBtn);
    actionLay->addWidget(editBtn);
    actionLay->addWidget(delBtn);
    actionLay->addStretch();
    mainLay->addLayout(actionLay);

    refresh();
}

void SeasonManagementPage::refresh()
{
    m_table->setRowCount(0);
    if (!m_seasonRepo) return;

    m_seasonRepo->load();
    const QDate today = QDate::currentDate();

    double activeDisc = 0.0;
    QString activeSeasonDesc;

    const auto &seasons = m_seasonRepo->all();
    for (int i = 0; i < seasons.size(); ++i) {
        const Season &s = seasons[i];
        m_table->insertRow(i);

        QTableWidgetItem *it0 = new QTableWidgetItem(s.startDate.toString("yyyy-MM-dd"));
        it0->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *it1 = new QTableWidgetItem(s.endDate.toString("yyyy-MM-dd"));
        it1->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *it2 = new QTableWidgetItem(QString("%1%").arg(s.discountPercentage, 0, 'f', 1));
        it2->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *it3 = new QTableWidgetItem(s.isActive ? "ACTIVE" : "INACTIVE");
        it3->setTextAlignment(Qt::AlignCenter);
        if (s.isActive) {
            it3->setForeground(QBrush(QColor("#16a34a")));
            it3->setFont(QFont("Segoe UI", 9, QFont::Bold));
        } else {
            it3->setForeground(QBrush(QColor("#94a3b8")));
        }

        const bool applies = s.isCurrentDateWithin(today);
        QTableWidgetItem *it4 = new QTableWidgetItem(applies ? "Yes (Applied)" : "No");
        it4->setTextAlignment(Qt::AlignCenter);
        if (applies) {
            it4->setForeground(QBrush(QColor("#0284c7")));
            it4->setFont(QFont("Segoe UI", 9, QFont::Bold));
            activeDisc = s.discountPercentage;
            activeSeasonDesc = QString("%1 to %2 (%3%)").arg(s.startDate.toString("yyyy-MM-dd")).arg(s.endDate.toString("yyyy-MM-dd")).arg(s.discountPercentage);
        }

        m_table->setItem(i, 0, it0);
        m_table->setItem(i, 1, it1);
        m_table->setItem(i, 2, it2);
        m_table->setItem(i, 3, it3);
        m_table->setItem(i, 4, it4);
    }

    if (activeDisc > 0.0) {
        m_activeSeasonMsg->setText(QString("Current Active Season: %1 &bull; Today's automatic seasonal discount: <b>%2%</b>.")
                                   .arg(activeSeasonDesc).arg(activeDisc, 0, 'f', 1));
        m_activeSeasonMsg->setVisible(true);
    } else {
        m_activeSeasonMsg->setText("No active seasonal discount applies for today (" + today.toString("yyyy-MM-dd") + ").");
    }

    if (m_seasonMgr && m_specialDiscEdit) {
        m_specialDiscEdit->setText(QString::number(m_seasonMgr->getSpecialDiscountPercentage(), 'f', 2));
    }
}

void SeasonManagementPage::onAddSeason()
{
    SeasonEditDialog dlg(nullptr, this);
    if (dlg.exec() == QDialog::Accepted) {
        const QDate start = dlg.startDateEdit->date();
        const QDate end   = dlg.endDateEdit->date();
        const double disc = dlg.discEdit->text().toDouble();
        const bool active = dlg.activeCheck->isChecked();

        QString err;
        if (m_seasonMgr->addSeason(start, end, disc, active, err)) {
            refresh();
            QMessageBox::information(this, "Season Added", "New discount season added to Seasons.txt!");
        } else {
            QMessageBox::warning(this, "Error", err);
        }
    }
}

void SeasonManagementPage::onEditSeason()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_seasonRepo->count()) {
        QMessageBox::warning(this, "Select Season", "Please select a season from the table to edit.");
        return;
    }

    const Season existing = m_seasonRepo->all().at(row);
    SeasonEditDialog dlg(&existing, this);
    if (dlg.exec() == QDialog::Accepted) {
        const QDate start = dlg.startDateEdit->date();
        const QDate end   = dlg.endDateEdit->date();
        const double disc = dlg.discEdit->text().toDouble();
        const bool active = dlg.activeCheck->isChecked();

        QString err;
        if (m_seasonMgr->updateSeason(row, start, end, disc, active, err)) {
            refresh();
            QMessageBox::information(this, "Season Updated", "Season updated successfully!");
        } else {
            QMessageBox::warning(this, "Error", err);
        }
    }
}

void SeasonManagementPage::onToggleActive()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_seasonRepo->count()) {
        QMessageBox::warning(this, "Select Season", "Please select a season to toggle.");
        return;
    }

    QString err;
    if (m_seasonMgr->toggleSeasonActive(row, err)) {
        refresh();
    } else {
        QMessageBox::warning(this, "Activation Error", err);
    }
}

void SeasonManagementPage::onDeleteSeason()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_seasonRepo->count()) {
        QMessageBox::warning(this, "Select Season", "Please select a season to delete.");
        return;
    }

    const auto reply = QMessageBox::question(this, "Delete Season",
        "Are you sure you want to delete this season from Seasons.txt?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        if (m_seasonMgr->deleteSeason(row)) {
            refresh();
        }
    }
}

void SeasonManagementPage::onSaveSpecialDiscount()
{
    if (!m_seasonMgr) return;

    bool ok = false;
    const double val = m_specialDiscEdit->text().toDouble(&ok);
    if (!ok || val < 0.0 || val > 8.0) {
        QMessageBox::warning(this, "Invalid Special Discount", "Special discount must be between 0% and 8%.");
        return;
    }

    QString err;
    if (m_seasonMgr->setSpecialDiscountPercentage(val, err)) {
        m_specialStatusLbl->setText(QString("Saved: %1%").arg(val, 0, 'f', 2));
        QMessageBox::information(this, "Saved", QString("Special discount of %1% configured successfully!").arg(val, 0, 'f', 2));
    } else {
        QMessageBox::warning(this, "Error", err);
    }
}
