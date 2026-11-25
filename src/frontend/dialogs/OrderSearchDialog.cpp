#include "OrderSearchDialog.h"
#include "BillPrintDialog.h"
#include "ManagerApprovalDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QAbstractItemView>
#include <QTimer>

OrderSearchDialog::OrderSearchDialog(OrderRepository      *orderRepo,
                                     BillRepository       *billRepo,
                                     BillDetailRepository *billDetailRepo,
                                     ProductRepository    *productRepo,
                                     OrderEditor          *editor,
                                     QWidget              *parent)
    : QDialog(parent)
    , m_orderRepo(orderRepo)
    , m_billRepo(billRepo)
    , m_billDetailRepo(billDetailRepo)
    , m_productRepo(productRepo)
    , m_editor(editor)
{
    setWindowTitle("Order Search & Edit — ShopScan");
    resize(980, 600);

    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(12);
    mainLay->setContentsMargins(18, 18, 18, 18);

    QLabel *hdr = new QLabel("Existing Orders");
    hdr->setStyleSheet("font-size: 16px; font-weight: bold; color: #0284c7;");
    mainLay->addWidget(hdr);

    QLabel *hint = new QLabel("All saved orders are listed below, including held and paid orders. Search by order ID, customer, or status.");
    hint->setWordWrap(true);
    mainLay->addWidget(hint);

    m_searchEdit = new QLineEdit;
    m_searchEdit->setPlaceholderText("Filter orders by ID, customer, or status...");
    m_searchEdit->setMinimumHeight(38);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &OrderSearchDialog::onSearchChanged);
    mainLay->addWidget(m_searchEdit);

    m_table = new QTableWidget(0, 6, this);
    m_table->setHorizontalHeaderLabels({"Order ID", "Customer Name", "Date", "Status", "Payment Mode", "Amount (PKR)"});
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(34);
    m_table->horizontalHeader()->setMinimumHeight(38);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_table, &QTableWidget::itemDoubleClicked, this,
            [this](QTableWidgetItem *item) {
                if (!item) return;
                const int row = item->row();
                m_table->setCurrentItem(item);
                m_table->selectRow(row);
                QTimer::singleShot(0, this, [this] { onEditClicked(); });
            });
    mainLay->addWidget(m_table, 1);

    m_statusMsg = new QLabel;
    m_statusMsg->setStyleSheet("font-size: 12px; color: #64748b;");
    mainLay->addWidget(m_statusMsg);

    QHBoxLayout *btnLay = new QHBoxLayout;
    QPushButton *closeBtn = new QPushButton("Close");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    QPushButton *viewBillBtn = new QPushButton("View Receipt / PDF");
    connect(viewBillBtn, &QPushButton::clicked, this, &OrderSearchDialog::onViewBillClicked);

    QPushButton *editBtn = new QPushButton("Open & Edit Order");
    editBtn->setObjectName("primaryButton");
    connect(editBtn, &QPushButton::clicked, this, &OrderSearchDialog::onEditClicked);

    btnLay->addWidget(closeBtn);
    btnLay->addStretch();
    btnLay->addWidget(viewBillBtn);
    btnLay->addWidget(editBtn);
    mainLay->addLayout(btnLay);

    populateTable();
}

void OrderSearchDialog::populateTable(const QString &filter)
{
    m_table->setRowCount(0);
    m_filteredOrders.clear();
    if (!m_orderRepo) return;

    const QString q = filter.trimmed().toLower();
    const QList<Order> all = m_orderRepo->loadOrders();

    for (const Order &o : all) {
        if (!q.isEmpty()) {
            bool matches = o.orderId.contains(q) ||
                           o.customerName.toLower().contains(q) ||
                           o.status.toLower().contains(q);
            if (!matches) continue;
        }

        m_filteredOrders.append(o);
        const int row = m_table->rowCount();
        m_table->insertRow(row);

        QTableWidgetItem *it0 = new QTableWidgetItem(o.orderId);
        it0->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *it1 = new QTableWidgetItem(o.customerName);
        QTableWidgetItem *it2 = new QTableWidgetItem(o.orderDate + " " + o.orderTime);
        it2->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *it3 = new QTableWidgetItem(o.status.toUpper());
        it3->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *it4 = new QTableWidgetItem(o.paymentMode);
        it4->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *it5 = new QTableWidgetItem(QString::number(o.paymentAmount, 'f', 2));
        it5->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_table->setItem(row, 0, it0);
        m_table->setItem(row, 1, it1);
        m_table->setItem(row, 2, it2);
        m_table->setItem(row, 3, it3);
        m_table->setItem(row, 4, it4);
        m_table->setItem(row, 5, it5);
    }

    m_statusMsg->setText(QString("Showing %1 order(s) · paid orders need manager approval to edit within 7 days; held orders do not.")
                              .arg(m_filteredOrders.size()));
    if (m_table->rowCount() > 0)
        m_table->selectRow(0);
    else {
        m_table->insertRow(0);
        m_table->setSpan(0, 0, 1, m_table->columnCount());
        auto *empty = new QTableWidgetItem(q.isEmpty()
            ? "No saved orders were found. New orders will appear here after they are saved."
            : "No orders match this search. Clear the filter to see all saved orders.");
        empty->setTextAlignment(Qt::AlignCenter);
        empty->setFlags(Qt::NoItemFlags);
        m_table->setItem(0, 0, empty);
        m_table->setRowHeight(0, 54);
    }
}

void OrderSearchDialog::onSearchChanged(const QString &text)
{
    populateTable(text);
}

void OrderSearchDialog::onEditClicked()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_filteredOrders.size()) {
        QMessageBox::warning(this, "Select Order", "Please select an order to edit.");
        return;
    }

    const Order &o = m_filteredOrders[row];

    if (!m_editor) {
        QMessageBox::critical(this, "Error", "Order editor is not initialized.");
        return;
    }

    // Check policy:
    // If status == "paid", check 7-day rule and manager approval
    bool managerApproved = false;
    if (o.status.toLower() == "paid") {
        if (!m_editor->isPaidWithin7Days(o)) {
            QString paymentDate = o.orderDate;
            if (m_billRepo) {
                const auto bill = m_billRepo->findByOrderId(o.orderId);
                if (bill.has_value() && !bill->billDate.isEmpty()) paymentDate = bill->billDate;
            }
            QMessageBox::warning(this, "Cannot Edit Paid Order",
                QString("Order #%1 was paid on %2, more than 7 days ago.\nPaid orders older than 7 days cannot be edited.")
                    .arg(o.orderId).arg(paymentDate));
            return;
        }

        // Require manager approval
        ManagerApprovalDialog approvalDlg(o.orderId, this);
        if (approvalDlg.exec() != QDialog::Accepted || !approvalDlg.isApproved()) {
            QMessageBox::information(this, "Approval Required", "Manager approval was not granted. Editing cancelled.");
            return;
        }
        managerApproved = true;
    }

    QString reason;
    if (!m_editor->canEditOrder(o, managerApproved, reason)) {
        QMessageBox::warning(this, "Order Not Editable", reason);
        return;
    }

    m_editOrderId = o.orderId;
    m_shouldEdit = true;
    accept();
}

void OrderSearchDialog::onViewBillClicked()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_filteredOrders.size()) {
        QMessageBox::warning(this, "Select Order", "Please select an order to view receipt.");
        return;
    }

    const Order &o = m_filteredOrders[row];
    if (!m_billRepo) return;

    auto optBill = m_billRepo->findByOrderId(o.orderId);
    if (!optBill.has_value()) {
        QMessageBox::warning(this, "Receipt Not Found", QString("No bill record found for Order #%1.").arg(o.orderId));
        return;
    }

    QList<BillDetail> details;
    if (m_billDetailRepo) {
        details = m_billDetailRepo->loadDetailsForBill(optBill->billId);
    }

    BillPrintDialog dlg(optBill.value(), o.paymentMode, o.paymentMerchant, o.customerContact, details, this);
    dlg.exec();
}
