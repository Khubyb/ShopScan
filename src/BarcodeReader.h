#ifndef BARCODEREADER_H
#define BARCODEREADER_H

#include <QImage>
#include <QString>

class BarcodeReader
{
public:
    // Attempts to decode a Code 39 barcode from an image.
    // Returns an empty string if no valid six-digit barcode is found.
    static QString decodeImage(const QImage &image);

private:
    static QString decodeRow(const QImage &image, int y);
    static QString characterForPattern(const QString &pattern);
};

#endif // BARCODEREADER_H
