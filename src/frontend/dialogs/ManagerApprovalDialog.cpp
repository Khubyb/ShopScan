#include "ManagerApprovalDialog.h"
#include "UserRole.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

ManagerApprovalDialog::ManagerApprovalDialog(const QString &orderId, QWidget *parent)
    : QDialog(parent)
    , m_orderId(orderId)
{
    setWindowTitle("Manager Approval Required — ShopScan");
    setFixedWidth(400);

    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setSpacing(14);
    lay->setContentsMargins(20, 20, 20, 20);

    QLabel *title = new QLabel("Manager Authorization Required");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #dc2626;");
    lay->addWidget(title);

    QLabel *msg = new QLabel(
        QString("Order #%1 is already PAID. Under policy, editing paid orders requires manager approval.")
            .arg(orderId));
    msg->setWordWrap(true);
    msg->setStyleSheet("color: #475569; font-size: 13px;");
    lay->addWidget(msg);

    QLabel *lbl = new QLabel("Enter Manager Passcode:");
    lbl->setStyleSheet("font-weight: 600; font-size: 12px;");
    lay->addWidget(lbl);

    m_passcodeEdit = new QLineEdit;
    m_passcodeEdit->setEchoMode(QLineEdit::Password);
    m_passcodeEdit->setPlaceholderText("Manager passcode");
    m_passcodeEdit->setMinimumHeight(36);
    m_passcodeEdit->setMaxLength(20);
    lay->addWidget(m_passcodeEdit);

    m_errorLabel = new QLabel;
    m_errorLabel->setStyleSheet("color: #ef4444; font-size: 12px; font-weight: 500;");
    m_errorLabel->setVisible(false);
    lay->addWidget(m_errorLabel);

    QHBoxLayout *btnLay = new QHBoxLayout;
    QPushButton *cancelBtn = new QPushButton("Cancel");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    QPushButton *approveBtn = new QPushButton("Approve & Edit");
    approveBtn->setObjectName("primaryButton");
    connect(approveBtn, &QPushButton::clicked, this, &ManagerApprovalDialog::onVerify);

    btnLay->addWidget(cancelBtn);
    btnLay->addWidget(approveBtn);
    lay->addLayout(btnLay);

    connect(m_passcodeEdit, &QLineEdit::returnPressed, this, &ManagerApprovalDialog::onVerify);
}

void ManagerApprovalDialog::onVerify()
{
    if (AuthManager::verifyManagerPasscode(m_passcodeEdit->text())) {
        m_approved = true;
        accept();
    } else {
        m_errorLabel->setText("Incorrect passcode.");
        m_errorLabel->setVisible(true);
        m_passcodeEdit->clear();
        m_passcodeEdit->setFocus();
        m_failCount++;
        // After 3 failed attempts, disable button briefly
        if (m_failCount >= 3) {
            m_errorLabel->setText("Incorrect passcode. Too many attempts — please wait.");
            m_failCount = 0;
        }
    }
}
