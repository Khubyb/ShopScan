#ifndef ROLESELECTIONDIALOG_H
#define ROLESELECTIONDIALOG_H

#include "UserRole.h"

#include <QDialog>

class QRadioButton;
class QLineEdit;
class QLabel;

class RoleSelectionDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RoleSelectionDialog(QWidget *parent = nullptr);

    UserRole selectedRole() const;

private slots:
    void onRoleChanged();
    void onAccept();

private:
    QRadioButton *m_cashierRadio   = nullptr;
    QRadioButton *m_managerRadio   = nullptr;
    QLineEdit    *m_passcodeEdit   = nullptr;
    QLabel       *m_passcodeLabel  = nullptr;
    QLabel       *m_errorLabel     = nullptr;
};

#endif // ROLESELECTIONDIALOG_H
