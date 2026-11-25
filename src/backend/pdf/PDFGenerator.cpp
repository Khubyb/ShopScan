#include "PDFGenerator.h"

#include <QDateTime>
#include <QFileInfo>
#include <QPainter>
#include <QPrinter>
#include <QPrintDialog>
#include <QTextDocument>
#include <QFont>
#include <QPageLayout>

QString PDFGenerator::generateReceiptHtml(const Bill &bill,
                                          const QString &paymentMode,
                                          const QString &paymentMerchant,
                                          const QString &customerContact,
                                          const QList<BillDetail> &details)
{
    QString d = bill.billDate;
    QString t = bill.billTime;
    if (d.isEmpty()) d = QDateTime::currentDateTime().toString("yyyy-MM-dd");
    if (t.isEmpty()) t = QDateTime::currentDateTime().toString("hh:mm:ss");

    QString html;
    html += "<!DOCTYPE html><html><head><meta charset='utf-8'>";
    html += "<style>";
    html += "body { font-family: 'Segoe UI', Arial, sans-serif; margin: 0; padding: 15px 0; color: #1e293b; background-color: #ffffff; text-align: center; }";
    html += ".header { text-align: center; border-bottom: 2px dashed #94a3b8; padding-bottom: 12px; }";
    html += ".brand { font-size: 26px; font-weight: bold; color: #0284c7; margin: 0; text-align: center; }";
    html += ".tagline { font-size: 13px; color: #64748b; margin: 4px 0 0 0; text-align: center; }";
    html += ".info-table { width: 100%; margin-top: 15px; font-size: 12px; }";
    html += ".info-table td { padding: 3px 0; }";
    html += ".items-table { width: 100%; border-collapse: collapse; margin-top: 18px; font-size: 12px; }";
    html += ".items-table th { border-bottom: 1px solid #0f172a; border-top: 1px solid #0f172a; padding: 6px; text-align: left; background-color: #f8fafc; }";
    html += ".items-table td { padding: 6px; border-bottom: 1px solid #e2e8f0; }";
    html += ".totals-table { width: 100%; margin-top: 14px; font-size: 12px; border-top: 1px solid #94a3b8; padding-top: 8px; }";
    html += ".totals-table td { padding: 3px 0; }";
    html += ".grand-total { font-size: 16px; font-weight: bold; color: #0284c7; }";
    html += ".footer { text-align: center; margin-top: 25px; border-top: 1px dashed #cbd5e1; padding-top: 12px; font-size: 11px; color: #64748b; }";
    html += "</style></head><body>";

    // Centered wrapper table for both UI browser view and printed PDF
    html += "<table align='center' width='520' style='margin: 0 auto; text-align: left;'><tr><td>";

    html += "<div class='header'>";
    html += "<div class='brand'>ShopScan POS</div>";
    html += "<div class='tagline'>Retail Point of Sale &amp; Inventory System</div>";
    html += "</div>";

    html += "<table class='info-table'>";
    html += QString("<tr><td><b>Bill ID:</b> %1</td><td align='right'><b>Order ID:</b> %2</td></tr>")
                .arg(bill.billId.toHtmlEscaped()).arg(bill.orderId.toHtmlEscaped());
    html += QString("<tr><td><b>Date:</b> %1</td><td align='right'><b>Time:</b> %2</td></tr>")
                .arg(d.toHtmlEscaped()).arg(t.toHtmlEscaped());
    html += QString("<tr><td><b>Customer:</b> %1</td><td align='right'><b>Contact:</b> %2</td></tr>")
                .arg(bill.customerName.toHtmlEscaped()).arg((customerContact.isEmpty() ? QString("-") : customerContact).toHtmlEscaped());
    html += QString("<tr><td><b>Payment Mode:</b> %1 (%2)</td><td align='right'><b>Status:</b> %3</td></tr>")
                .arg(paymentMode.toHtmlEscaped()).arg(paymentMerchant.toHtmlEscaped()).arg(bill.paymentStatus.toHtmlEscaped().toUpper());
    html += "</table>";

    html += "<table class='items-table'>";
    html += "<tr><th>Acronym</th><th style='text-align: right;'>Unit Price</th><th style='text-align: right;'>Qty</th><th style='text-align: right;'>Disc</th><th style='text-align: right;'>Line Total</th></tr>";

    if (!details.isEmpty()) {
        for (const BillDetail &bd : details) {
            const double lineTot = (bd.unitPriceWithoutTax * bd.productQuantity) - bd.lineDiscount;
            html += QString("<tr><td><b>%1</b></td><td align='right'>PKR %2</td><td align='right'>%3</td><td align='right'>PKR %4</td><td align='right'><b>PKR %5</b></td></tr>")
                        .arg(bd.productAcronym.toHtmlEscaped())
                        .arg(bd.unitPriceWithoutTax, 0, 'f', 2)
                        .arg(bd.productQuantity)
                        .arg(bd.lineDiscount, 0, 'f', 2)
                        .arg(lineTot, 0, 'f', 2);
        }
    } else {
        for (const BillItem &bi : bill.items) {
            html += QString("<tr><td><b>%1</b></td><td align='right'>PKR %2</td><td align='right'>%3</td><td align='right'>PKR %4</td><td align='right'><b>PKR %5</b></td></tr>")
                        .arg(bi.acronym.toHtmlEscaped())
                        .arg(bi.unitPrice, 0, 'f', 2)
                        .arg(bi.quantity)
                        .arg(bi.discount * bi.quantity, 0, 'f', 2)
                        .arg(bi.lineTotal, 0, 'f', 2);
        }
    }
    html += "</table>";

    html += "<table class='totals-table'>";
    html += QString("<tr><td>Subtotal (before discounts &amp; tax):</td><td align='right'>PKR %1</td></tr>")
                .arg(bill.totalWithoutTax, 0, 'f', 2);
    html += QString("<tr><td>Product-line Discounts:</td><td align='right'>- PKR %1</td></tr>")
                .arg(bill.totalDiscount, 0, 'f', 2);

    if (bill.seasonalDiscount > 0.0) {
        html += QString("<tr><td>Seasonal Discount:</td><td align='right' style='color:#059669;'>- PKR %1</td></tr>")
                    .arg(bill.seasonalDiscount, 0, 'f', 2);
    }
    if (bill.specialDiscount > 0.0) {
        html += QString("<tr><td>Special Discount:</td><td align='right' style='color:#059669;'>- PKR %1</td></tr>")
                    .arg(bill.specialDiscount, 0, 'f', 2);
    }

    html += QString("<tr><td>Total Tax:</td><td align='right'>+ PKR %1</td></tr>")
                .arg(bill.totalTax, 0, 'f', 2);
    html += QString("<tr class='grand-total'><td>FINAL PAYABLE AMOUNT:</td><td align='right'>PKR %1</td></tr>")
                .arg(bill.totalPayable, 0, 'f', 2);

    if (bill.amountReceived > 0.0) {
        html += QString("<tr><td>Amount Received:</td><td align='right'>PKR %1</td></tr>")
                    .arg(bill.amountReceived, 0, 'f', 2);
        html += QString("<tr><td><b>Balance Returned:</b></td><td align='right'><b>PKR %1</b></td></tr>")
                    .arg(bill.balanceReturned, 0, 'f', 2);
    }

    html += "</table>";

    html += "<div class='footer'>";
    html += "<p>Thank you for shopping at ShopScan! Please retain this receipt for warranty and returns.</p>";
    html += "</div>";

    html += "</td></tr></table>"; // Close centered wrapper table
    html += "</body></html>";
    return html;
}

bool PDFGenerator::printToPdf(const QString &htmlContent,
                              const QString &outputPath,
                              QString &errorMessage)
{
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(outputPath);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageMargins(QMarginsF(14, 14, 14, 14), QPageLayout::Millimeter);

    QTextDocument doc;
    doc.setDefaultFont(QFont("Arial", 10));
    doc.setDocumentMargin(0);
    doc.setHtml(htmlContent);
    doc.setPageSize(printer.pageRect(QPrinter::Point).size());
    doc.print(&printer);

    const QFileInfo outputInfo(outputPath);
    if (!outputInfo.exists() || outputInfo.size() < 500) {
        errorMessage = "Could not create a complete PDF file at " + outputPath;
        return false;
    }

    return true;
}

bool PDFGenerator::printToPrinter(const QString &htmlContent,
                                  QWidget *parentWidget,
                                  QString &errorMessage)
{
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, parentWidget);
    dialog.setWindowTitle("Print Receipt");

    if (dialog.exec() != QDialog::Accepted) {
        return false; // User cancelled
    }

    QTextDocument doc;
    doc.setHtml(htmlContent);
    doc.print(&printer);
    return true;
}
