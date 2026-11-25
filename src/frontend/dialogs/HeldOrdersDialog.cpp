#include "HeldOrdersDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>

HeldOrdersDialog::HeldOrdersDialog(OrderRepository *orderRepo, QWidget *parent)
    : QDialog(parent)
    , m_orderRepo(orderRepo)
{
    setWindowTitle("On-Hold Orders — ShopScan POS");
    resize(620, 380);

    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(12);
    mainLay->setContentsMargins(18, 18, 18, 18);

    QLabel *hdr = new QLabel("Parked / On-Hold Orders");
    hdr->setStyleSheet("font-size: 16px; font-weight: bold; color: #0284c7;");
    mainLay->addWidget(hdr);

    QLabel *sub = new QLabel("Select an on-hold order to resume processing and checkout.");
    sub->setStyleSheet("color: #64748b; font-size: 12px;");
    mainLay->addWidget(sub);

    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({"Order ID", "Customer Name", "Date", "Time", "Amount (PKR)"});
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, &HeldOrdersDialog::onTableDoubleClicked);
    mainLay->addWidget(m_table, 1);

    m_emptyLbl = new QLabel("No orders are currently on hold.");
    m_emptyLbl->setAlignment(Qt::AlignCenter);
    m_emptyLbl->setStyleSheet("color: #94a3b8; font-size: 14px; font-weight: 500;");
    m_emptyLbl->setVisible(false);
    mainLay->addWidget(m_emptyLbl);

    QHBoxLayout *btnLay = new QHBoxLayout;
    QPushButton *cancelBtn = new QPushButton("Cancel");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    QPushButton *resumeBtn = new QPushButton("Resume Selected Order");
    resumeBtn->setObjectName("primaryButton");
    connect(resumeBtn, &QPushButton::clicked, this, &HeldOrdersDialog::onResumeClicked);

    btnLay->addWidget(cancelBtn);
    btnLay->addStretch();
    btnLay->addWidget(resumeBtn);
    mainLay->addLayout(btnLay);

    loadHeldOrders();
}

void HeldOrdersDialog::loadHeldOrders()
{
    m_table->setRowCount(0);
    m_heldOrders.clear();

    if (!m_orderRepo) return;

    for (const Order &o : m_orderRepo->loadOrders()) {
        if (o.status.toLower() == "on-hold") {
            m_heldOrders.append(o);
        }
    }

    if (m_heldOrders.isEmpty()) {
        m_table->setVisible(false);
        m_emptyLbl->setVisible(true);
        return;
    }

    m_table->setVisible(true);
    m_emptyLbl->setVisible(false);

    for (int i = 0; i < m_heldOrders.size(); ++i) {
        const Order &o = m_heldOrders[i];
        m_table->insertRow(i);

        QTableWidgetItem *item0 = new QTableWidgetItem(o.orderId);
        item0->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item1 = new QTableWidgetItem(o.customerName);
        QTableWidgetItem *item2 = new QTableWidgetItem(o.orderDate);
        item2->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item3 = new QTableWidgetItem(o.orderTime);
        item3->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *item4 = new QTableWidgetItem(QString::number(o.paymentAmount, 'f', 2));
        item4->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_table->setItem(i, 0, item0);
        m_table->setItem(i, 1, item1);
        m_table->setItem(i, 2, item2);
        m_table->setItem(i, 3, item3);
        m_table->setItem(i, 4, item4);
    }
    m_table->selectRow(0);
}

void HeldOrdersDialog::onResumeClicked()
{
    int row = m_table->currentRow();
    if (row < 0 || row >= m_heldOrders.size()) {
        QMessageBox::warning(this, "Select Order", "Please select an on-hold order to resume.");
        return;
    }

    m_selectedOrderId = m_heldOrders[row].orderId;
    accept();
}

void HeldOrdersDialog::onTableDoubleClicked(int row, int col)
{
    Q_UNUSED(col);
    if (row >= 0 && row < m_heldOrders.size()) {
        m_selectedOrderId = m_heldOrders[row].orderId;
        accept();
    }
}
