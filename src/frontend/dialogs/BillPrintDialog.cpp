#include "BillPrintDialog.h"
#include "PDFGenerator.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTextBrowser>
#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>

BillPrintDialog::BillPrintDialog(const Bill              &bill,
                                 const QString           &paymentMode,
                                 const QString           &paymentMerchant,
                                 const QString           &customerContact,
                                 const QList<BillDetail> &details,
                                 QWidget                 *parent)
    : QDialog(parent)
    , m_bill(bill)
    , m_paymentMode(paymentMode)
    , m_paymentMerchant(paymentMerchant)
    , m_customerContact(customerContact)
    , m_details(details)
{
    setWindowTitle(QString("ShopScan — Receipt & Invoice [Bill #%1]").arg(bill.billId));
    resize(640, 720);

    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(12);
    mainLay->setContentsMargins(16, 16, 16, 16);

    // Top action bar
    QHBoxLayout *topLay = new QHBoxLayout;
    QLabel *title = new QLabel(QString("Sales Receipt · Bill #%1").arg(bill.billId));
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #0284c7;");
    topLay->addWidget(title);
    topLay->addStretch();

    QPushButton *pdfBtn = new QPushButton("Save as PDF");
    pdfBtn->setObjectName("primaryButton");
    pdfBtn->setMinimumHeight(36);
    connect(pdfBtn, &QPushButton::clicked, this, &BillPrintDialog::onSavePdf);

    QPushButton *printBtn = new QPushButton("Print Receipt");
    printBtn->setMinimumHeight(36);
    connect(printBtn, &QPushButton::clicked, this, &BillPrintDialog::onPrint);

    QPushButton *closeBtn = new QPushButton("Close");
    closeBtn->setMinimumHeight(36);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    topLay->addWidget(pdfBtn);
    topLay->addWidget(printBtn);
    topLay->addWidget(closeBtn);
    mainLay->addLayout(topLay);

    // HTML Receipt preview
    m_receiptHtml = PDFGenerator::generateReceiptHtml(m_bill, m_paymentMode, m_paymentMerchant, m_customerContact, m_details);
    m_browser = new QTextBrowser;
    m_browser->setHtml(m_receiptHtml);
    m_browser->setStyleSheet("background-color: #ffffff; border: 1px solid #cbd5e1; border-radius: 8px;");
    mainLay->addWidget(m_browser, 1);

    m_statusLabel = new QLabel;
    m_statusLabel->setStyleSheet("font-size: 12px; color: #059669; font-weight: 500;");
    mainLay->addWidget(m_statusLabel);
}

void BillPrintDialog::onSavePdf()
{
    const QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
                                QString("/ShopScan_Bill_%1.pdf").arg(m_bill.billId);

    const QString filePath = QFileDialog::getSaveFileName(this,
        "Save Bill as PDF", defaultPath, "PDF Files (*.pdf)");

    if (filePath.isEmpty())
        return;

    QString errorMsg;
    if (PDFGenerator::printToPdf(m_receiptHtml, filePath, errorMsg)) {
        m_statusLabel->setText(QString("PDF successfully generated: %1").arg(filePath));
        QMessageBox::information(this, "PDF Generated",
            QString("Bill #%1 was saved to PDF successfully!\n\nLocation: %2")
                .arg(m_bill.billId).arg(filePath));
    } else {
        QMessageBox::critical(this, "PDF Error", "Failed to generate PDF: " + errorMsg);
    }
}

void BillPrintDialog::onPrint()
{
    QString errorMsg;
    if (PDFGenerator::printToPrinter(m_receiptHtml, this, errorMsg)) {
        m_statusLabel->setText("Document sent to printer.");
    }
}
