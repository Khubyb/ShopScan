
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
    // scratch or label edge.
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
