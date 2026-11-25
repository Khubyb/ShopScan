// ============================================================
// PDFGenerator.h
// Professional retail PDF receipt and bill generator (Requirement 7)
// ============================================================

#ifndef PDFGENERATOR_H
#define PDFGENERATOR_H

#include "Bill.h"
#include "Order.h"
#include "BillDetail.h"

#include <QList>
#include <QString>

class QWidget;

class PDFGenerator
{
public:
    /**
     * Generates a styled HTML receipt for the given bill and order details.
     */
    static QString generateReceiptHtml(const Bill &bill,
                                       const QString &paymentMode = "Cash",
                                       const QString &paymentMerchant = "Cash Desk",
                                       const QString &customerContact = QString(),
                                       const QList<BillDetail> &details = {});

    /**
     * Saves the bill receipt directly to a PDF file at outputPath.
     * Returns true on success, false on error.
     */
    static bool printToPdf(const QString &htmlContent,
                           const QString &outputPath,
                           QString &errorMessage);

    /**
     * Sends the bill receipt to a system printer.
     */
    static bool printToPrinter(const QString &htmlContent,
                               QWidget *parentWidget,
                               QString &errorMessage);
};

#endif // PDFGENERATOR_H
