#ifndef BARCODEREADER_H
#define BARCODEREADER_H

#include <QImage>
#include <QString>

class BarcodeReader
{
public:
    // Reads a Code 39 barcode (exactly six digits, first digit 1-9) from an image
    // or a camera frame.
    //
    // It works when the barcode is upside down, vertical, tilted, a bit blurry or
    // only a small part of the picture. A result is returned only when several
    // scan lines agree on the same number, so wrong "mixed up" numbers are
    // rejected. Returns an empty string when nothing reliable is found.
    //
    // This function is thread-safe, so the camera can call it from a worker thread.
    static QString decodeImage(const QImage &image);
};

#endif // BARCODEREADER_H
