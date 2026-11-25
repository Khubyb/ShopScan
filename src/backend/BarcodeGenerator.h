#ifndef BARCODEGENERATOR_H
#define BARCODEGENERATOR_H

#include <QImage>
#include <QString>

class BarcodeGenerator
{
public:
    // Accepts exactly six digits (CCPPPP format: Category ID + Product Identifier).
    static bool isValidNumber(const QString &number);

    // Creates a Code 39 barcode image containing the six-digit number.
    // Returns a null QImage if the input is invalid.
    static QImage generate(const QString &number);

    // Saves a generated barcode image to disk as PNG.
    static bool savePng(const QImage &image, const QString &filePath);

private:
    static QString patternForCharacter(QChar character);
};

#endif // BARCODEGENERATOR_H
