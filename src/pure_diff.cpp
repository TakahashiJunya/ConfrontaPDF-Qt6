#include "pure_diff.h"
#include <QtMath>
#include <algorithm>
#include <immintrin.h>

// -------------------------------------------------------------
// 1. PDF <-> Pixel 座標変換
// -------------------------------------------------------------

QRect rectPdfToPixelsFast(const QRectF &pdfRect, double dpi)
{
    const double scale = dpi / 72.0;
    return QRect(
        qFloor(pdfRect.left()   * scale),
        qFloor(pdfRect.top()    * scale),
        qCeil (pdfRect.width()  * scale),
        qCeil (pdfRect.height() * scale)
        );
}

QRectF rectPixelsToPdfFast(const QRect &pxRect, const QSize &pageSizePx, double dpi)
{
    const double scale = 72.0 / dpi;
    return QRectF(
        pxRect.left()   * scale,
        pxRect.top()    * scale,
        pxRect.width()  * scale,
        pxRect.height() * scale
        );
}



// -------------------------------------------------------------
// 2. FastVisual（高速差分）
// -------------------------------------------------------------

// SSE2 / AVX2 のフック（必要ならあなたの実装に差し替え）
static inline bool pixelDifferentFast(const QRgb a, const QRgb b)
{
    int dr = qRed(a)   - qRed(b);
    int dg = qGreen(a) - qGreen(b);
    int db = qBlue(a)  - qBlue(b);
    return (dr*dr + dg*dg + db*db) > 120*120; // threshold=120
}


// threshold=120 → 120^2 = 14400
static constexpr int kFastThresholdSq = 120 * 120;

static inline bool blockDifferentFastScalar(const QRgb* p1,
                                            const QRgb* p2,
                                            int count)
{
    for (int i = 0; i < count; ++i) {
        int dr = qRed(p1[i])   - qRed(p2[i]);
        int dg = qGreen(p1[i]) - qGreen(p2[i]);
        int db = qBlue(p1[i])  - qBlue(p2[i]);
        if (dr*dr + dg*dg + db*db > kFastThresholdSq)
            return true;
    }
    return false;
}

#ifdef __AVX2__
static inline bool blockDifferentFastAVX2(const QRgb* p1,
                                          const QRgb* p2,
                                          int count)
{
    const int step = 8; // 8 pixels = 32 bytes
    int i = 0;

    for (; i + step <= count; i += step) {
        __m256i v1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p1 + i));
        __m256i v2 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p2 + i));

        __m256i diff = _mm256_sub_epi8(v1, v2);

        // 8bit 差分を 16bit に拡張（符号付き）
        __m256i zero = _mm256_setzero_si256();
        __m256i lo = _mm256_unpacklo_epi8(diff, zero);
        __m256i hi = _mm256_unpackhi_epi8(diff, zero);

        // lo/hi の中で R,G,B 成分だけを取り出して dr²+dg²+db² を計算する…
        // ここは実装コストが高いので、まずは「1ピクセルずつ AVX2 で見る」簡易版にするのもアリ

        // 実用上は「ここで一旦 _mm256_storeu_si256 で一時バッファに落として
        //  8 ピクセル分を scalar で判定する」でも十分速い
        alignas(32) QRgb tmp1[step];
        alignas(32) QRgb tmp2[step];
        _mm256_store_si256(reinterpret_cast<__m256i*>(tmp1), v1);
        _mm256_store_si256(reinterpret_cast<__m256i*>(tmp2), v2);

        if (blockDifferentFastScalar(tmp1, tmp2, step))
            return true;
    }

    // 端数は scalar
    if (i < count)
        return blockDifferentFastScalar(p1 + i, p2 + i, count - i);

    return false;
}
#endif



static inline bool blockDifferentFast(const QRgb* p1,
                                      const QRgb* p2,
                                      int count)
{
#ifdef __AVX2__
    return blockDifferentFastAVX2(p1, p2, count);
#else
    return blockDifferentFastScalar(p1, p2, count);
#endif
}


QList<QRect> computeVisualDiffRectsFast(const QImage &img1,
                                        const QImage &img2)
{
    QList<QRect> rects;

    if (img1.size() != img2.size())
        return rects;

    const int w = img1.width();
    const int h = img1.height();
    const int block = 16;

    for (int y = 0; y < h; y += block) {
        for (int x = 0; x < w; x += block) {

            bool diff = false;

            for (int yy = 0; yy < block && !diff; ++yy) {
                int py = y + yy;
                if (py >= h) break;

                const QRgb *p1 = reinterpret_cast<const QRgb*>(img1.scanLine(py)) + x;
                const QRgb *p2 = reinterpret_cast<const QRgb*>(img2.scanLine(py)) + x;

                int count = qMin(block, w - x);

                if (blockDifferentFast(p1, p2, count)) {
                    diff = true;
                    break;
                }
            }

            if (diff)
                rects.append(QRect(x, y, block, block));
        }
    }

    return rects;
}

// -------------------------------------------------------------
// 4. StrictVisual（厳密差分）
// -------------------------------------------------------------

static inline bool pixelDifferentStrict(const QRgb a, const QRgb b)
{
    return a != b; // 完全一致比較
}

QList<QRect> computeVisualDiffRectsStrict(const QImage &img1, const QImage &img2)
{
    QList<QRect> rects;

    if (img1.size() != img2.size())
        return rects;

    const int w = img1.width();
    const int h = img1.height();

    for (int y = 0; y < h; ++y) {
        const QRgb *p1 = reinterpret_cast<const QRgb*>(img1.scanLine(y));
        const QRgb *p2 = reinterpret_cast<const QRgb*>(img2.scanLine(y));

        int startX = -1;

        for (int x = 0; x < w; ++x) {
            bool diff = pixelDifferentStrict(p1[x], p2[x]);

            if (diff && startX < 0) {
                startX = x;
            } else if (!diff && startX >= 0) {
                rects.append(QRect(startX, y, x - startX, 1));
                startX = -1;
            }
        }

        if (startX >= 0)
            rects.append(QRect(startX, y, w - startX, 1));
    }

    return rects;
}


