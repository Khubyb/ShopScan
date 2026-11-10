#include "BarcodeReader.h"

#include <QColor>

#include <algorithm>
#include <array>
#include <vector>

QString BarcodeReader::characterForPattern(const QString &pattern)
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

    if (pattern == "010010100")
        return "*";

    for (int i = 0; i < 10; ++i) {
        if (pattern == digitPatterns.at(i))
            return QString::number(i);
    }

    return QString();
}

QString BarcodeReader::decodeRow(const QImage &image, int y)
{
    if (image.isNull() || y < 0 || y >= image.height())
        return QString();

    // Convert the row into alternating black/white run lengths.
    // A fixed threshold is sufficient for our generated high-contrast barcodes.
    std::vector<int> runs;
    std::vector<bool> isBlack;

    bool currentColor = image.pixelColor(0, y).value() < 128;
    int runLength = 1;

    for (int x = 1; x < image.width(); ++x) {
        const bool black = image.pixelColor(x, y).value() < 128;

        if (black == currentColor) {
            ++runLength;
        } else {
            runs.push_back(runLength);
            isBlack.push_back(currentColor);
            currentColor = black;
            runLength = 1;
        }
    }

    runs.push_back(runLength);
    isBlack.push_back(currentColor);

    // Find the first black run after the left quiet zone.
    int start = -1;
    for (int i = 0; i < static_cast<int>(runs.size()); ++i) {
        if (isBlack[i]) {
            start = i;
            break;
        }
    }

    if (start < 0)
        return QString();

    QString decoded;
    bool foundStart = false;

    // Each Code 39 character has 9 elements. A narrow white gap separates
    // neighboring characters, so the next character begins 10 runs later.
    for (int i = start; i + 8 < static_cast<int>(runs.size()); i += 10) {
        if (i + 8 >= static_cast<int>(runs.size()))
            break;

        // A valid character starts with a black bar and alternates colors.
        bool alternating = true;
        for (int k = 0; k < 9; ++k) {
            if (isBlack[i + k] != (k % 2 == 0)) {
                alternating = false;
                break;
            }
        }
        if (!alternating)
            break;

        std::array<int, 9> indexes = {0, 1, 2, 3, 4, 5, 6, 7, 8};
        std::sort(indexes.begin(), indexes.end(),
                  [&runs, i](int a, int b) {
                      return runs[i + a] > runs[i + b];
                  });

        // Code 39 has exactly three wide elements in every character.
        std::array<bool, 9> wide = {};
        for (int k = 0; k < 3; ++k)
            wide[indexes[k]] = true;

        QString pattern;
        for (int k = 0; k < 9; ++k)
            pattern += wide[k] ? QChar('1') : QChar('0');

        const QString character = characterForPattern(pattern);
        if (character.isEmpty())
            break;

        if (!foundStart) {
            if (character != "*")
                break;
            foundStart = true;
        } else if (character == "*") {
            if (decoded.length() == 6)
                return decoded;
            return QString();
        } else {
            if (character.length() != 1 || !character.at(0).isDigit())
                return QString();

            decoded += character;
            if (decoded.length() > 6)
                return QString();
        }

        // The loop increment skips the inter-character white gap.
        if (i + 9 >= static_cast<int>(runs.size()))
            break;
    }

    return QString();
}

QString BarcodeReader::decodeImage(const QImage &source)
{
    if (source.isNull() || source.width() < 30 || source.height() < 10)
        return QString();

    const QImage image = source.convertToFormat(QImage::Format_RGB32);

    // Try several horizontal rows. This helps when a row crosses a small
    // scratch, label edge, or camera artifact.
    const int firstY = image.height() / 4;
    const int lastY = (image.height() * 3) / 4;
    const int step = std::max(1, (lastY - firstY) / 24);

    for (int y = firstY; y <= lastY; y += step) {
        const QString result = decodeRow(image, y);
        if (result.length() == 6 && result.at(0) != QChar('0'))
            return result;
    }

    return QString();
}
