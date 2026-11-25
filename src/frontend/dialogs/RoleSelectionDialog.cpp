#include "RoleSelectionDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QRadioButton>
#include <QLineEdit>
#include <QPushButton>
#include <QGroupBox>

RoleSelectionDialog::RoleSelectionDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Select User Role — ShopScan");
    setFixedWidth(400);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(16);
    layout->setContentsMargins(24, 24, 24, 24);

    QLabel *title = new QLabel("Welcome to ShopScan POS");
    title->setStyleSheet("font-size: 18px; font-weight: bold; color: #0284c7;");
    layout->addWidget(title);

    QLabel *desc = new QLabel("Please select the operating role for this session:");
    desc->setStyleSheet("color: #64748b; font-size: 13px;");
    layout->addWidget(desc);

    QGroupBox *roleBox = new QGroupBox("User Role");
    QVBoxLayout *roleLay = new QVBoxLayout(roleBox);
    roleLay->setSpacing(12);

    m_cashierRadio = new QRadioButton("Cashier");
    m_managerRadio = new QRadioButton("Manager");

    if (AuthManager::isManager()) {
        m_managerRadio->setChecked(true);
    } else {
        m_cashierRadio->setChecked(true);
    }

    roleLay->addWidget(m_cashierRadio);
    roleLay->addWidget(m_managerRadio);
    layout->addWidget(roleBox);

    // Passcode row (only shown for manager)
    QWidget *passcodeWidget = new QWidget;
    QVBoxLayout *passLay = new QVBoxLayout(passcodeWidget);
    passLay->setContentsMargins(0, 0, 0, 0);
    passLay->setSpacing(6);

    m_passcodeLabel = new QLabel("Manager Passcode:");
    m_passcodeLabel->setStyleSheet("font-size: 12px; font-weight: 600;");
    m_passcodeEdit = new QLineEdit;
    m_passcodeEdit->setEchoMode(QLineEdit::Password);
    m_passcodeEdit->setPlaceholderText("Enter passcode");
    m_passcodeEdit->setMinimumHeight(36);
    m_passcodeEdit->setMaxLength(20);

    passLay->addWidget(m_passcodeLabel);
    passLay->addWidget(m_passcodeEdit);
    layout->addWidget(passcodeWidget);

    m_errorLabel = new QLabel;
    m_errorLabel->setStyleSheet("color: #ef4444; font-size: 12px; font-weight: 500;");
    m_errorLabel->setVisible(false);
    layout->addWidget(m_errorLabel);

    connect(m_cashierRadio, &QRadioButton::toggled, this, &RoleSelectionDialog::onRoleChanged);
    connect(m_managerRadio, &QRadioButton::toggled, this, &RoleSelectionDialog::onRoleChanged);
    connect(m_passcodeEdit, &QLineEdit::returnPressed, this, &RoleSelectionDialog::onAccept);

    // Buttons
    QHBoxLayout *btnLay = new QHBoxLayout;
    QPushButton *cancelBtn = new QPushButton("Cancel");
    cancelBtn->setMinimumHeight(38);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    QPushButton *confirmBtn = new QPushButton("Confirm Role");
    confirmBtn->setObjectName("primaryButton");
    confirmBtn->setMinimumHeight(38);
    connect(confirmBtn, &QPushButton::clicked, this, &RoleSelectionDialog::onAccept);

    btnLay->addWidget(cancelBtn);
    btnLay->addWidget(confirmBtn);
    layout->addLayout(btnLay);

    onRoleChanged();
}

void RoleSelectionDialog::onRoleChanged()
{
    const bool isMgr = m_managerRadio->isChecked();
    m_passcodeLabel->setVisible(isMgr);
    m_passcodeEdit->setVisible(isMgr);
    m_errorLabel->setVisible(false);
    if (isMgr)
        m_passcodeEdit->setFocus();
}

void RoleSelectionDialog::onAccept()
{
    if (m_managerRadio->isChecked()) {
        const QString pass = m_passcodeEdit->text();
        if (!AuthManager::verifyManagerPasscode(pass)) {
            m_errorLabel->setText("Incorrect passcode.");
            m_errorLabel->setVisible(true);
            m_passcodeEdit->clear();
            m_passcodeEdit->setFocus();
            return;
        }
    }
    accept();
}

UserRole RoleSelectionDialog::selectedRole() const
{
    return m_managerRadio->isChecked() ? UserRole::Manager : UserRole::Cashier;
}
