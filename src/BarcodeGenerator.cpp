#include "BarcodeGenerator.h"

#include <QPainter>
#include <QFont>
#include <QPen>

#include <array>

bool BarcodeGenerator::isValidNumber(const QString &number)
{
    if (number.length() != 6 || number.at(0) == QChar('0'))
        return false;

    for (const QChar ch : number) {
        if (!ch.isDigit() || ch.unicode() > 127)
            return false;
    }

    return true;
}

// Code 39 uses nine alternating bar/space elements.
// '1' means wide and '0' means narrow. The first element is always a bar.
QString BarcodeGenerator::patternForCharacter(QChar character)
{
    static const std::array<QString, 10> digitPatterns = {
        "000110100", // 0
        "100100001", // 1
        "001100001", // 2
        "101100000", // 3
        "000110001", // 4
        "100110000", // 5
        "001110000", // 6
        "000100101", // 7
        "100100100", // 8
        "001100100"  // 9
    };

    if (character >= QChar('0') && character <= QChar('9'))
        return digitPatterns.at(character.unicode() - QChar('0').unicode());

    if (character == QChar('*'))
        return "010010100";

    return QString();
}

QImage BarcodeGenerator::generate(const QString &number)
{
    if (!isValidNumber(number))
        return QImage();

    const QString content = "*" + number + "*";

    constexpr int narrow = 3;
    constexpr int wide = narrow * 3;
    constexpr int quietZone = 12 * narrow;
    constexpr int barTop = 18;
    constexpr int barHeight = 118;
    constexpr int labelHeight = 34;

    int barcodeWidth = quietZone * 2;

    for (int i = 0; i < content.length(); ++i) {
        const QString pattern = patternForCharacter(content.at(i));
        for (const QChar bit : pattern)
            barcodeWidth += (bit == QChar('1')) ? wide : narrow;

        if (i != content.length() - 1)
            barcodeWidth += narrow; // inter-character gap
    }

    QImage image(barcodeWidth, barTop + barHeight + labelHeight,
                 QImage::Format_RGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, false);

    int x = quietZone;

    for (int i = 0; i < content.length(); ++i) {
        const QString pattern = patternForCharacter(content.at(i));

        for (int element = 0; element < pattern.length(); ++element) {
            const int elementWidth =
                (pattern.at(element) == QChar('1')) ? wide : narrow;

            if (element % 2 == 0) {
                painter.fillRect(x, barTop, elementWidth, barHeight, Qt::black);
            }

            x += elementWidth;
        }

        if (i != content.length() - 1)
            x += narrow;
    }

    painter.setPen(Qt::black);
    QFont labelFont("Arial", 13, QFont::DemiBold);
    painter.setFont(labelFont);
    painter.drawText(0, barTop + barHeight, barcodeWidth, labelHeight,
                     Qt::AlignCenter, number);

    painter.end();
    return image;
}

bool BarcodeGenerator::savePng(const QImage &image, const QString &filePath)
{
    if (image.isNull() || filePath.trimmed().isEmpty())
        return false;

    return image.save(filePath, "PNG");
}
