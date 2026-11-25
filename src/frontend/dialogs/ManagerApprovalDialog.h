#ifndef MANAGERAPPROVALDIALOG_H
#define MANAGERAPPROVALDIALOG_H

#include <QDialog>

class QLineEdit;
class QLabel;

class ManagerApprovalDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ManagerApprovalDialog(const QString &orderId, QWidget *parent = nullptr);

    bool isApproved() const { return m_approved; }

private slots:
    void onVerify();

private:
    QString    m_orderId;
    bool       m_approved     = false;
    int        m_failCount    = 0;
    QLineEdit *m_passcodeEdit = nullptr;
    QLabel    *m_errorLabel   = nullptr;
};

#endif // MANAGERAPPROVALDIALOG_H
