#include "BarcodeReader.h"

#include "BarcodeGenerator.h"

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <numeric>
#include <vector>

namespace {

// Code 39 patterns: '1' = wide, '0' = narrow, element 0 is a bar.
// Index 0-9 are the digits, index 10 is the '*' start/stop character.
const char *const kPatterns[11] = {
    "000110100", "100100001", "001100001", "101100000", "000110001",
    "100110000", "001110000", "000100101", "100100100", "001100100",
    "010010100"
};

// Looks at 9 measured widths. Every Code 39 character has exactly three wide
// elements, so the three biggest widths are "wide" and the rest are "narrow".
// Returns 0-9 for a digit, 10 for '*', or -1 if the widths are unclear.
int classifyCharacter(const double *w, double *smallestWide)
{
    int idx[9];
    std::iota(idx, idx + 9, 0);
    std::sort(idx, idx + 9, [&](int a, int b) { return w[a] > w[b]; });

    const double thirdWide = w[idx[2]];
    const double fourth    = w[idx[3]];
    if (fourth <= 0.0 || thirdWide < fourth * 1.35)
        return -1;   // wide and narrow can't be told apart

    char bits[10] = "000000000";
    for (int k = 0; k < 3; ++k)
        bits[idx[k]] = '1';

    for (int c = 0; c < 11; ++c) {
        if (std::strcmp(bits, kPatterns[c]) == 0) {
            *smallestWide = thirdWide;
            return c;
        }
    }
    return -1;
}

// Tries to find *123456* inside a list of bar/space widths.
// barParity: bars sit at run indexes with this parity (0 = even).
QString decodeRuns(const std::vector<double> &r, int barParity)
{
    const int n = static_cast<int>(r.size());

    for (int start = barParity; start + 8 < n; start += 2) {
        double prevWide = 0.0;
        if (classifyCharacter(&r[start], &prevWide) != 10)
            continue;   // not a start character

        QString digits;
        bool closed = false;

        // Every character is 9 runs, plus 1 narrow gap before the next one.
        for (int pos = start + 10; pos + 8 < n; pos += 10) {
            if (r[pos - 1] > prevWide * 0.9)
                break;  // gap between characters is too big

            double wide = 0.0;
            const int c = classifyCharacter(&r[pos], &wide);
            if (c < 0)
                break;

            if (c == 10) {
                closed = true;
                break;
            }

            digits += QChar('0' + c);
            if (digits.size() > 6)
                break;
            prevWide = wide;
        }

        if (closed && BarcodeGenerator::isValidNumber(digits))
            return digits;
    }
    return QString();
}

// Converts one pixel row into bar/space widths (with sub-pixel accuracy).
// g = brightness, mn/mx = local darkest/brightest value around each pixel.
void extractRuns(const float *g, const float *mn, const float *mx, int w,
                 std::vector<double> &runs)
{
    runs.clear();

    constexpr float kMinContrast = 28.0f;

    auto value = [&](int x) -> float {
        const float c = mx[x] - mn[x];
        return c >= kMinContrast ? g[x] - 0.5f * (mx[x] + mn[x]) : 0.0f;
    };

    std::vector<double> pos;   // where colour changes
    std::vector<char> type;    // 1 = light->dark, 0 = dark->light
    int state = -1;            // -1 unknown, 0 light, 1 dark

    for (int x = 0; x < w; ++x) {
        const float contrast = mx[x] - mn[x];
        if (contrast < kMinContrast)
            continue;

        const float d  = value(x);
        const float hy = 0.15f * contrast;   // hysteresis, ignores noise

        if (state != 1 && d < -hy) {
            int j = x;
            while (j > 0 && value(j - 1) < 0.0f)
                --j;
            const double p = (j == 0)
                ? 0.0
                : (j - 1) + value(j - 1) / (value(j - 1) - value(j));
            pos.push_back(p);
            type.push_back(1);
            state = 1;
        } else if (state != 0 && d > hy) {
            if (state == 1) {
                int j = x;
                while (j > 0 && value(j - 1) > 0.0f)
                    --j;
                const double p = (j == 0)
                    ? 0.0
                    : (j - 1) + value(j - 1) / (value(j - 1) - value(j));
                pos.push_back(p);
                type.push_back(0);
            }
            state = 0;
        }
    }

    if (state == 1) {           // bar touches the right edge of the picture
        pos.push_back(static_cast<double>(w));
        type.push_back(0);
    }

    // Start with the first bar.
    size_t first = 0;
    while (first < type.size() && type[first] != 1)
        ++first;

    for (size_t k = first; k + 1 < pos.size(); ++k)
        runs.push_back(pos[k + 1] - pos[k]);
}

// Scans many horizontal lines of an (already rotated) grey image.
void scanPass(const cv::Mat &gray, std::map<QString, int> &votes)
{
    const int h = gray.rows;
    const int w = gray.cols;
    if (h < 3 || w < 60)
        return;

    const int nRows = std::min(h - 2, 60);
    cv::Mat bands(nRows, w, CV_32F);
    cv::Mat avg;

    for (int i = 0; i < nRows; ++i) {
        const int y = 1 + static_cast<int>((i + 0.5) * (h - 2) / nRows);
        // Average 3 neighbouring lines to reduce camera noise.
        cv::reduce(gray.rowRange(y - 1, y + 2), avg, 0, cv::REDUCE_AVG, CV_32F);
        avg.copyTo(bands.row(i));
    }

    cv::GaussianBlur(bands, bands, cv::Size(5, 1), 1.0);

    const int win = std::clamp(w / 6, 21, 201) | 1;
    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(win, 1));
    cv::Mat mn, mx;
    cv::erode(bands, mn, kernel);
    cv::dilate(bands, mx, kernel);

    std::vector<double> runs;

    for (int i = 0; i < nRows; ++i) {
        extractRuns(bands.ptr<float>(i), mn.ptr<float>(i), mx.ptr<float>(i), w, runs);
        const int n = static_cast<int>(runs.size());
        if (n < 79 - 10)   // a full barcode has 79 runs; allow some loss
            continue;

        QString result = decodeRuns(runs, 0);
        if (!result.isEmpty())
            ++votes[result];
    }
}

cv::Mat rotateBy(const cv::Mat &src, double angle)
{
    const cv::Point2f centre(src.cols / 2.0f, src.rows / 2.0f);
    cv::Mat m = cv::getRotationMatrix2D(centre, angle, 1.0);

    const double rad = angle * CV_PI / 180.0;
    const double c = std::abs(std::cos(rad));
    const double s = std::abs(std::sin(rad));
    const int nw = static_cast<int>(src.rows * s + src.cols * c);
    const int nh = static_cast<int>(src.rows * c + src.cols * s);

    m.at<double>(0, 2) += nw / 2.0 - centre.x;
    m.at<double>(1, 2) += nh / 2.0 - centre.y;

    cv::Mat out;
    cv::warpAffine(src, out, m, cv::Size(nw, nh), cv::INTER_LINEAR, cv::BORDER_REPLICATE);
    return out;
}

// Returns the number with most votes, or an empty string if there is no clear winner.
QString winner(const std::map<QString, int> &votes, int &best, int &second)
{
    best = 0;
    second = 0;
    QString name;
    for (const auto &entry : votes) {
        if (entry.second > best) {
            second = best;
            best = entry.second;
            name = entry.first;
        } else if (entry.second > second) {
            second = entry.second;
        }
    }
    return name;
}

} // namespace

QString BarcodeReader::decodeImage(const QImage &source)
{
    if (source.isNull())
        return QString();

    const QImage g8 = source.convertToFormat(QImage::Format_Grayscale8);
    cv::Mat gray = cv::Mat(g8.height(), g8.width(), CV_8UC1,
                           const_cast<uchar *>(g8.constBits()),
                           static_cast<size_t>(g8.bytesPerLine())).clone();

    // Bring the picture to a good working size.
    const int longest = std::max(gray.cols, gray.rows);
    double scale = 1.0;
    if (longest < 900)
        scale = std::min(4.0, 1000.0 / longest);
    else if (longest > 1600)
        scale = 1600.0 / longest;
    if (std::abs(scale - 1.0) > 0.01) {
        cv::resize(gray, gray, cv::Size(), scale, scale,
                   scale > 1.0 ? cv::INTER_LINEAR : cv::INTER_AREA);
    }

    cv::Mat vertical;
    cv::rotate(gray, vertical, cv::ROTATE_90_CLOCKWISE);

    cv::Mat upsideDown;
    cv::rotate(gray, upsideDown, cv::ROTATE_180);

    cv::Mat rot270;
    cv::rotate(gray, rot270, cv::ROTATE_90_COUNTERCLOCKWISE);

    std::map<QString, int> votes;
    int best = 0;
    int second = 0;

    // Quick check: is a clear winner already found?
    auto confident = [&]() -> QString {
        const QString name = winner(votes, best, second);
        return (best >= 2 && best > 2 * second) ? name : QString();
    };

    // 1) Primary 4 cardinal orientations: Upright, Upside-Down, Vertical CW, Vertical CCW
    scanPass(gray, votes);
    if (const QString r = confident(); !r.isEmpty())
        return r;

    scanPass(upsideDown, votes);
    if (const QString r = confident(); !r.isEmpty())
        return r;

    scanPass(vertical, votes);
    if (const QString r = confident(); !r.isEmpty())
        return r;

    scanPass(rot270, votes);
    if (const QString r = confident(); !r.isEmpty())
        return r;

    // 2) Tilted barcodes (hand-held camera at an angle)
    static const double tilts[] = {7, -7, 14, -14, 22, -22, 32, -32};
    for (const double angle : tilts) {
        scanPass(rotateBy(gray, angle), votes);
        if (const QString r = confident(); !r.isEmpty())
            return r;
        scanPass(rotateBy(upsideDown, angle), votes);
        if (const QString r = confident(); !r.isEmpty())
            return r;
    }
    for (const double angle : tilts) {
        scanPass(rotateBy(vertical, angle), votes);
        if (const QString r = confident(); !r.isEmpty())
            return r;
    }

    // 3) Very small barcode in a big picture: enlarge it and try again.
    if (std::max(gray.cols, gray.rows) <= 1400) {
        cv::Mat big;
        cv::resize(gray, big, cv::Size(), 2.0, 2.0, cv::INTER_CUBIC);
        scanPass(big, votes);
        if (const QString r = confident(); !r.isEmpty())
            return r;
        for (const double angle : {10.0, -10.0, 20.0, -20.0}) {
            scanPass(rotateBy(big, angle), votes);
            if (const QString r = confident(); !r.isEmpty())
                return r;
        }
    }

    // 4) Final decision: need at least two agreeing scan lines and a clear winner.
    const QString name = winner(votes, best, second);
    return (best >= 2 && best > second) ? name : QString();
}
