#ifndef BILLPRINTDIALOG_H
#define BILLPRINTDIALOG_H

#include "Bill.h"
#include "BillDetail.h"

#include <QDialog>
#include <QList>

class QTextBrowser;
class QLabel;

class BillPrintDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BillPrintDialog(const Bill              &bill,
                             const QString           &paymentMode,
                             const QString           &paymentMerchant,
                             const QString           &customerContact,
                             const QList<BillDetail> &details = {},
                             QWidget                 *parent = nullptr);

private slots:
    void onSavePdf();
    void onPrint();

private:
    Bill              m_bill;
    QString           m_paymentMode;
    QString           m_paymentMerchant;
    QString           m_customerContact;
    QList<BillDetail> m_details;
    QString           m_receiptHtml;

    QTextBrowser     *m_browser     = nullptr;
    QLabel           *m_statusLabel = nullptr;
};

#endif // BILLPRINTDIALOG_H
