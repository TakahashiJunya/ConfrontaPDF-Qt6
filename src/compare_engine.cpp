#include "compare_engine.h"
#include "PdfPage.h"
#include "PdfTextBox.h"
#include "PdfDocument.h"
#include "pure_diff.h"
#include "pure_diff_text.h"

#include <emmintrin.h>  // SSE2

#include <QtDebug>
#include <QPainter>
#include <QtMath>
#include <memory>
#include <algorithm>

#include <QDebug>
#include <intrin.h>
#include <immintrin.h>   // ★ AVX / AVX2 / FMA / SSE 全部ここ

static bool hasAVX2()
{
    int info[4];

    // 最大の CPUID leaf を確認
    __cpuid(info, 0);
    if (info[0] < 7)
        return false;

    // leaf 7, subleaf 0
    __cpuidex(info, 7, 0);
    // EBX bit 5 = AVX2
    return (info[1] & (1 << 5)) != 0;
}


//--------------------------------------
// コンストラクタ
//--------------------------------------

CompareEngine::CompareEngine()
    : _debug(DebugOff),
    _currentDpi(144.0),
    _compareMode(CompareMode::CompareFastVisual),
    _marginsEnabled(false),
    _topMargin(0),
    _bottomMargin(0),
    _leftMargin(0),
    _rightMargin(0),
    _zoningEnabled(false),
    _columns(1),
    _tolR(8),
    _tolY(10),
    _zoomPercent(100),
    _overlap(5),
    _opacity(13),
    _squareSize(10),
    _ruleWidth(1.5)
{
}

CompareEngine::~CompareEngine() = default;

CompareEngine::CompareEngine(Debug debug)
    : _debug(debug),
    _currentDpi(144.0),
    _compareMode(CompareMode::CompareFastVisual),
    _marginsEnabled(false),
    _topMargin(0),
    _bottomMargin(0),
    _leftMargin(0),
    _rightMargin(0),
    _zoningEnabled(false),
    _columns(1),
    _tolR(8),
    _tolY(10),
    _zoomPercent(100),
    _overlap(5),
    _opacity(13),
    _squareSize(10),
    _ruleWidth(1.5)
{
}

CompareEngine::CompareEngine(double dpi, double tolR_pt, double smallRectThresholdPt)
    : _debug(DebugOff),
    _currentDpi(dpi),
    _compareMode(CompareMode::CompareFastVisual),
    _marginsEnabled(false),
    _topMargin(0),
    _bottomMargin(0),
    _leftMargin(0),
    _rightMargin(0),
    _zoningEnabled(false),
    _columns(1),
    _tolR(tolR_pt),
    _tolY(10),
    _zoomPercent(100),
    _overlap(5),
    _opacity(13),
    _squareSize(10),
    _ruleWidth(1.5)
{
    Q_UNUSED(smallRectThresholdPt);
}

//--------------------------------------
// StartupParameters → CompareEngine
//--------------------------------------

void CompareEngine::setComparisonMode(CompareMode mode)
{
    _compareMode = mode;
}


void CompareEngine::setMarginsEnabled(bool enabled)
{
    _marginsEnabled = enabled;
}

void CompareEngine::setMargins(int top, int bottom, int left, int right)
{
    _topMargin = top;
    _bottomMargin = bottom;
    _leftMargin = left;
    _rightMargin = right;
}

void CompareEngine::setZoning(bool enabled, int columns, int tolR, int tolY)
{
    _zoningEnabled = enabled;
    _columns = columns;
    _tolR = tolR;
    _tolY = tolY;
}

void CompareEngine::setZoomPercent(int percent)
{
    _zoomPercent = percent;
}

void CompareEngine::setOverlap(int overlap)
{
    _overlap = overlap;
}

void CompareEngine::setOpacity(int opacity)
{
    _opacity = opacity;
}

void CompareEngine::setSquareSize(int size)
{
    _squareSize = size;
}

void CompareEngine::setRuleWidth(double width)
{
    _ruleWidth = width;
}

void CompareEngine::setDocuments(const PdfDocument* doc1, const PdfDocument* doc2)
{
    m_doc1 = doc1;
    m_doc2 = doc2;

    if (m_doc1 && m_doc1->raw()) {
        m_doc1->raw()->setRenderHint(Poppler::Document::Antialiasing, true);
        m_doc1->raw()->setRenderHint(Poppler::Document::TextAntialiasing, true);
    }

    if (m_doc2 && m_doc2->raw()) {
        m_doc2->raw()->setRenderHint(Poppler::Document::Antialiasing, true);
        m_doc2->raw()->setRenderHint(Poppler::Document::TextAntialiasing, true);
    }
}

//--------------------------------------
// 全ページの比較（矩形付き）
//--------------------------------------


//--------------------------------------
// ページ単位の比較（矩形付き）
//--------------------------------------

ComparePageResult CompareEngine::comparePageDiff(const PdfPage &p1,
                                                 const PdfPage &p2)
{
    return comparePageDiff(p1, p2, _currentDpi);
}

ComparePageResult CompareEngine::comparePageDiff(
    const PdfPage &p1, const PdfPage &p2, double dpi)
{
    // ★ キャッシュキー生成
    PagePairKey key{
        p1.docId(),
        p1.index(),
        p2.docId(),
        p2.index(),
        static_cast<int>(dpi * 10.0 + 0.5),
            static_cast<int>(_compareMode)
    };

    auto &entry = m_diffCache[key];

    ComparePageResult r;
    r.leftPageIndex  = p1.index();
    r.rightPageIndex = p2.index();
    qDebug() << "[comparePageDiff]"
             << "p1 =" << p1.index()
             << "p2 =" << p2.index()
             << "doc1 =" << p1.docId()
             << "doc2 =" << p2.docId()
             << "dpi =" << dpi;

    if (!entry.valid) {

        qDebug() << "[CompareMode]" << _compareMode;
        switch (_compareMode) {

        case CompareMode::CompareFastVisual:
            dpi = 48.0;
            entry.visual = fastVisualDiffRects(p1, p2, dpi);
            entry.text.clear();
            entry.usedDpi = dpi;
            break;

        case CompareMode::CompareFastText:
            entry.visual.clear();
            entry.text = fastTextDiffRects(p1, p2);
            entry.usedDpi = 48.0;
            break;

        case CompareMode::CompareVisual:
            dpi = 72.0;
            entry.visual = strictVisualDiffRects(p1, p2, dpi);
            entry.text.clear();
            entry.usedDpi = dpi;
            break;

        case CompareMode::CompareCharacters:
            entry.visual.clear();
            entry.text = computeCharacterDiffRects(p1, p2, dpi);
            break;

        case CompareMode::CompareWords:
            entry.visual.clear();
            entry.text = strictTextDiffRects(p1, p2, dpi);
            break;
        }

        entry.merged = mergeRects(entry.visual, entry.text);
        entry.valid  = true;
    }

    r.visualDiffRects = entry.visual;
    r.textDiffRects   = entry.text;
    r.mergedRects     = entry.merged;
    r.usedDpi         = entry.usedDpi;

    r.hasVisualDiff = !entry.visual.isEmpty();
    r.hasTextDiff   = !entry.text.isEmpty();

    //r.leftImage  = p1.renderToImage(dpi, dpi).convertToFormat(QImage::Format_ARGB32);
    //r.rightImage = p2.renderToImage(dpi, dpi).convertToFormat(QImage::Format_ARGB32);
    // ★ 画像生成はキャッシュとは独立して「必ず」行う
    const double renderDpi = r.usedDpi > 0.0 ? r.usedDpi : dpi;

    r.leftImage  = renderPageCached(p1, renderDpi);
    r.rightImage = renderPageCached(p2, renderDpi);
    qDebug() << "[comparePageDiff] leftImage null =" << r.leftImage.isNull()
             << " rightImage null =" << r.rightImage.isNull()
             << " visualRects =" << r.visualDiffRects.size()
             << " textRects =" << r.textDiffRects.size()
             << " mergedRects =" << r.mergedRects.size();

    return r;
}





QList<QRectF> CompareEngine::mergeRects(const QList<QRectF> &visual,
                                        const QList<QRectF> &text)
{
    QList<QRectF> all;
    all.reserve(visual.size() + text.size());

    all.append(visual);
    all.append(text);

    if (all.isEmpty())
        return all;

    std::sort(all.begin(), all.end(),
              [](const QRectF &a, const QRectF &b) {
                  if (qAbs(a.y() - b.y()) < 1.0)
                      return a.x() < b.x();
                  return a.y() < b.y();
              });

    QList<QRectF> merged;
    merged.reserve(all.size());

    QRectF current = all.first();

    const qreal yThreshold = 1.0;
    const qreal xGap       = 2.0;
    const qreal overlapMin = 0.3;

    for (int i = 1; i < all.size(); ++i) {
        const QRectF &r = all[i];

        if (qAbs(r.y() - current.y()) <= yThreshold) {

            const bool xClose = (r.x() <= current.right() + xGap);

            const qreal top    = qMax(current.top(),    r.top());
            const qreal bottom = qMin(current.bottom(), r.bottom());
            const qreal overlapH = bottom - top;
            const qreal minH     = qMin(current.height(), r.height());
            const bool yOverlap  = (overlapH > 0 && overlapH >= overlapMin * minH);

            if (xClose && yOverlap) {
                current = current.united(r);
                continue;
            }
        }

        merged.append(current);
        current = r;
    }

    merged.append(current);

    return merged;
}

//--------------------------------------
// 文書全体の比較（GUI/CLI 共通）
//--------------------------------------

CompareResults CompareEngine::compareDocuments(
    PdfDocument& doc1,
    PdfDocument& doc2,
    QList<int> page1_index, QList<int> page2_index, int count)
{
    m_doc1 = &doc1;
    m_doc2 = &doc2;

    CompareResults results;
    results.setTotal(count);

    for (int i = 0; i < count; ++i) {

        if (cancelRequested) {
            qDebug() << "compareDocuments: CANCELLED at page" << i;
            break;   // ★ 即座に中断
        }

        PdfPage p1 = doc1.page(page1_index[i]);
        PdfPage p2 = doc2.page(page2_index[i]);

        if (progressCallback) {
            progressCallback(i + 1, count);   // ★ 進捗通知
        }

        // ★ 画像＋テキストの両方を比較（1回だけ）
        ComparePageResult pageResult =
            comparePageDiff(p1, p2, _currentDpi);

        // 詳細結果保存 CompareResultsにComparePageResultを保持
        //results.pages.append(pageResult);

        // ★ 差分があるページだけ PagePair を追加
        bool hasDiff = pageResult.hasVisualDiff || pageResult.hasTextDiff;

        if (hasDiff) {
            results.differences().append(PagePair{
                page1_index[i],
                page2_index[i],
                true
            });
            results.incCount();
        }
        qDebug() << "[compareDocuments]hasDiff = "  << hasDiff;

    }
    qDebug() << "[compareDocuments]results.count() =" <<  results.count();

    return results;
}



//--------------------------------------
// 単ページ比較（GUI/CLI 共通）
//--------------------------------------

DifferenceType CompareEngine::comparePagePair(const PdfPage& page1,
                                              const PdfPage& page2)
{
    switch (_compareMode) {

    case CompareMode::CompareFastVisual: {
        QImage img1 = page1.renderToImage(_currentDpi, _currentDpi)
                          .convertToFormat(QImage::Format_ARGB32);
        QImage img2 = page2.renderToImage(_currentDpi, _currentDpi)
                          .convertToFormat(QImage::Format_ARGB32);
        auto rects = computeVisualDiffRectsFast(img1, img2);
        return rects.isEmpty() ? DifferenceType::NoDifference
                               : DifferenceType::VisualDifference;
    }

    case CompareMode::CompareVisual: {
        QImage img1 = page1.renderToImage(_currentDpi, _currentDpi)
                          .convertToFormat(QImage::Format_ARGB32);
        QImage img2 = page2.renderToImage(_currentDpi, _currentDpi)
                          .convertToFormat(QImage::Format_ARGB32);

        auto rects = computeVisualDiffRectsStrict(img1, img2);
        return rects.isEmpty() ? DifferenceType::NoDifference
                               : DifferenceType::VisualDifference;
    }

    case CompareMode::CompareFastText: {
        auto rects = fastTextDiffRects(page1, page2);
        return rects.isEmpty() ? DifferenceType::NoDifference
                               : DifferenceType::TextualDifference;
    }
// 4. Characters（文字単位 LCS）
    case CompareMode::CompareCharacters: {
        auto rects = computeCharacterDiffRects(page1, page2, _currentDpi);
        return rects.isEmpty() ? DifferenceType::NoDifference
                               : DifferenceType::TextualDifference;
    }
// 5. Words（単語単位 LCS）
    case CompareMode::CompareWords: {
        auto rects = strictTextDiffRects(page1, page2, _currentDpi);
        return rects.isEmpty() ? DifferenceType::NoDifference
                               : DifferenceType::TextualDifference;
    }
    }

    return DifferenceType::NoDifference;
}


DifferenceType CompareEngine::comparePagePair(const PdfPage &page1,
                                              const PdfPage &page2,
                                              double dpi)
{
    const auto visual = strictVisualDiffRects(page1, page2, dpi);
    QList<QRectF> text;
    if (_compareMode == CompareMode::CompareCharacters)
        text = computeCharacterDiffRects(page1, page2, dpi);
    else
        text = strictTextDiffRects(page1, page2, dpi);

    const bool v = !visual.isEmpty();
    const bool t = !text.isEmpty();

    if (!v && !t)
        return DifferenceType::NoDifference;
    if (v && !t)
        return DifferenceType::VisualDifference;
    if (!v && t)
        return DifferenceType::TextualDifference;
    return DifferenceType::BothDifference;
}

DifferenceType CompareEngine::getTheDifference(const PdfPage &page1,
                                               const PdfPage &page2) const
{
    // const メンバから非 const comparePagePair を呼ぶためのラッパ
    return const_cast<CompareEngine*>(this)->comparePagePair(page1, page2);
}

//--------------------------------------
// 視覚差分
//--------------------------------------

QList<QRectF> CompareEngine::strictVisualDiffRects(
    const PdfPage &page1, const PdfPage &page2, double dpi)
{
    QList<QRectF> result;

    // ---------------------------------------------------------
    // 1. ページをレンダリング（Strict は高 DPI）
    // ---------------------------------------------------------
    QImage img1 = renderPageCached(page1, dpi)
                      .convertToFormat(QImage::Format_ARGB32);
    QImage img2 = renderPageCached(page2, dpi)
                      .convertToFormat(QImage::Format_ARGB32);


    alignImageSizes(img1, img2);

    // ---------------------------------------------------------
    // 2. StrictVisual の純粋関数（1px 単位の厳密比較）
    // ---------------------------------------------------------
    QList<QRect> rectsPx = computeVisualDiffRectsStrict(img1, img2);

    if (rectsPx.isEmpty())
        return result;

    // ---------------------------------------------------------
    // 3. 矩形マージ（行方向・近接マージ）
    // ---------------------------------------------------------
    rectsPx = normalizeRectsByMode(rectsPx, CompareMode::CompareVisual);

    // ---------------------------------------------------------
    // 4. Pixel → PDF 座標に戻す
    // ---------------------------------------------------------
    QSize pageSizePx = img1.size();
    result.reserve(rectsPx.size());

    for (const QRect &r : rectsPx)
        result.append(rectPixelsToPdfFast(r, pageSizePx, dpi));

    return result;
}

QList<QRect> CompareEngine::computeVisualDiffRectsStrict(
    const QImage& src1, const QImage& src2)
{
    QList<QRect> rects;

    // 1. 比較用にフォーマットを揃える
    QImage img1 = src1.convertToFormat(QImage::Format_ARGB32);
    QImage img2 = src2.convertToFormat(QImage::Format_ARGB32);

    // 2. サイズを揃える（大きい方に合わせる）
    const int w = qMin(img1.width(),  img2.width());
    const int h = qMin(img1.height(), img2.height());

    if (img1.size() != QSize(w, h))
        img1 = img1.scaled(w, h, Qt::IgnoreAspectRatio, Qt::FastTransformation);

    if (img2.size() != QSize(w, h))
        img2 = img2.scaled(w, h, Qt::IgnoreAspectRatio, Qt::FastTransformation);

    // 3. ピクセル比較
    for (int y = 0; y < h; ++y) {
        int x = 0;
        while (x < w) {
            if (img1.pixel(x, y) == img2.pixel(x, y)) {
                ++x;
                continue;
            }
            int start = x;
            while (x < w && img1.pixel(x, y) != img2.pixel(x, y))
                ++x;
            rects.append(QRect(start, y, x - start, 1));
        }
    }

    return rects;
}


inline int colorDiff(QRgb a, QRgb b)
{
    int dr = qRed(a)   - qRed(b);
    int dg = qGreen(a) - qGreen(b);
    int db = qBlue(a)  - qBlue(b);
    return dr*dr + dg*dg + db*db;
}


QList<QRect> CompareEngine::computeVisualDiffRectsFast(
    const QImage& img1, const QImage& img2)
{
    if (!s_diffFunc) {
        if (hasAVX2()) {
            qDebug() << "CompareFastVisual: using AVX2";
            s_diffFunc = &computeVisualDiffRectsFast_avx2;
        } else {
            // x64 前提なら SSE2 は必ずある
            qDebug() << "CompareFastVisual: using SSE2";
            s_diffFunc = &computeVisualDiffRectsFast_sse2;
        }
    }
    return s_diffFunc(img1, img2);
}

QList<QRect> CompareEngine::computeVisualDiffRectsFast_sse2(
    const QImage& img1, const QImage& img2)
{
    QList<QRect> rects;

    if (img1.size() != img2.size())
        return rects;

    const int w = img1.width();
    const int h = img1.height();

    const int block = 16;
    const int threshold = 120;

    for (int by = 0; by < h; by += block) {
        for (int bx = 0; bx < w; bx += block) {

            bool diff = false;

            for (int yy = 0; yy < block && (by + yy) < h && !diff; ++yy) {

                const uint32_t* l1 = reinterpret_cast<const uint32_t*>(img1.constScanLine(by + yy));
                const uint32_t* l2 = reinterpret_cast<const uint32_t*>(img2.constScanLine(by + yy));

                int xx = 0;

#if defined(__SSE2__)
                for (; xx <= block - 4 && (bx + xx + 3) < w; xx += 4) {

                    __m128i v1 = _mm_loadu_si128((__m128i*)&l1[bx + xx]);
                    __m128i v2 = _mm_loadu_si128((__m128i*)&l2[bx + xx]);

                    __m128i cmp = _mm_cmpeq_epi32(v1, v2);
                    int mask = _mm_movemask_epi8(cmp);

                    if (mask == 0xFFFF)
                        continue;

                    // 4ピクセルだけスカラでしきい値判定
                    for (int k = 0; k < 4; ++k) {
                        int x = bx + xx + k;
                        if (x >= w)
                            break;

                        uint32_t p1 = l1[x];
                        uint32_t p2 = l2[x];

                        if (p1 == p2)
                            continue;

                        int dr = int((p1 >> 16) & 0xFF) - int((p2 >> 16) & 0xFF);
                        int dg = int((p1 >>  8) & 0xFF) - int((p2 >>  8) & 0xFF);
                        int db = int((p1      ) & 0xFF) - int((p2      ) & 0xFF);

                        if (std::abs(dr) + std::abs(dg) + std::abs(db) > threshold) {
                            diff = true;
                            break;
                        }
                    }
                }
#endif \
    // 端数
                for (; xx < block && (bx + xx) < w && !diff; ++xx) {
                    int x = bx + xx;

                    uint32_t p1 = l1[x];
                    uint32_t p2 = l2[x];

                    if (p1 == p2)
                        continue;

                    int dr = int((p1 >> 16) & 0xFF) - int((p2 >> 16) & 0xFF);
                    int dg = int((p1 >>  8) & 0xFF) - int((p2 >>  8) & 0xFF);
                    int db = int((p1      ) & 0xFF) - int((p2      ) & 0xFF);

                    if (std::abs(dr) + std::abs(dg) + std::abs(db) > threshold) {
                        diff = true;
                        break;
                    }
                }
            }

            if (diff)
                rects.append(QRect(bx, by, block, block));
        }
    }

    return rects;
}


static inline bool blockHasDiff_scalar(
    const QImage& img1, const QImage& img2,
    int bx, int by, int block, int threshold)
{
    const int w = img1.width();
    const int h = img1.height();

    for (int yy = 0; yy < block && (by + yy) < h; ++yy) {

        const uint32_t* line1 =
            reinterpret_cast<const uint32_t*>(img1.constScanLine(by + yy));
        const uint32_t* line2 =
            reinterpret_cast<const uint32_t*>(img2.constScanLine(by + yy));

        for (int xx = 0; xx < block && (bx + xx) < w; ++xx) {

            const int x = bx + xx;

            uint32_t p1 = line1[x];
            uint32_t p2 = line2[x];

            if (p1 == p2)
                continue;

            int dr = int((p1 >> 16) & 0xFF) - int((p2 >> 16) & 0xFF);
            int dg = int((p1 >>  8) & 0xFF) - int((p2 >>  8) & 0xFF);
            int db = int((p1      ) & 0xFF) - int((p2      ) & 0xFF);

            int diff = std::abs(dr) + std::abs(dg) + std::abs(db);

            if (diff > threshold)
                return true;
        }
    }
    return false;
}

QList<QRect> CompareEngine::computeVisualDiffRectsFast_scalar(
    const QImage& img1, const QImage& img2)
{
    QList<QRect> rects;

    if (img1.size() != img2.size())
        return rects;

    const int w = img1.width();
    const int h = img1.height();

    const int block = 16;
    const int threshold = 120;

    for (int by = 0; by < h; by += block) {
        for (int bx = 0; bx < w; bx += block) {

            bool diff = false;

            for (int yy = 0; yy < block && (by + yy) < h && !diff; ++yy) {
                const uint32_t* l1 = reinterpret_cast<const uint32_t*>(img1.constScanLine(by + yy));
                const uint32_t* l2 = reinterpret_cast<const uint32_t*>(img2.constScanLine(by + yy));

                for (int xx = 0; xx < block && (bx + xx) < w; ++xx) {
                    uint32_t p1 = l1[bx + xx];
                    uint32_t p2 = l2[bx + xx];

                    if (p1 == p2)
                        continue;

                    int dr = int((p1 >> 16) & 0xFF) - int((p2 >> 16) & 0xFF);
                    int dg = int((p1 >>  8) & 0xFF) - int((p2 >>  8) & 0xFF);
                    int db = int((p1      ) & 0xFF) - int((p2      ) & 0xFF);

                    if (std::abs(dr) + std::abs(dg) + std::abs(db) > threshold) {
                        diff = true;
                        break;
                    }
                }
            }

            if (diff)
                rects.append(QRect(bx, by, block, block));
        }
    }

    return rects;
}


static inline bool blockHasDiff_avx2(
    const QImage& img1, const QImage& img2,
    int bx, int by, int block, int threshold)
{
    const int w = img1.width();
    const int h = img1.height();

    for (int yy = 0; yy < block && (by + yy) < h; ++yy) {

        const uint32_t* line1 =
            reinterpret_cast<const uint32_t*>(img1.constScanLine(by + yy));
        const uint32_t* line2 =
            reinterpret_cast<const uint32_t*>(img2.constScanLine(by + yy));

        int xx = 0;

        // ---- 8ピクセルずつ AVX2 で「全部一致か？」を見る ----
        for (; xx <= block - 8 && (bx + xx + 7) < w; xx += 8) {

            const int xBase = bx + xx;

            __m256i v1 = _mm256_loadu_si256(
                reinterpret_cast<const __m256i*>(&line1[xBase]));
            __m256i v2 = _mm256_loadu_si256(
                reinterpret_cast<const __m256i*>(&line2[xBase]));

            __m256i cmp = _mm256_cmpeq_epi32(v1, v2);
            int mask = _mm256_movemask_epi8(cmp);

            // 8ピクセル全部一致（32bit×8 → 16byte×2 → 32byte分の比較結果が全部1）
            if (mask == -1)
                continue;

            // どれか違う → この8ピクセルだけスカラでしきい値判定
            for (int k = 0; k < 8; ++k) {
                const int x = xBase + k;
                if (x >= w)
                    break;

                uint32_t p1 = line1[x];
                uint32_t p2 = line2[x];

                if (p1 == p2)
                    continue;

                int dr = int((p1 >> 16) & 0xFF) - int((p2 >> 16) & 0xFF);
                int dg = int((p1 >>  8) & 0xFF) - int((p2 >>  8) & 0xFF);
                int db = int((p1      ) & 0xFF) - int((p2      ) & 0xFF);

                int diff = std::abs(dr) + std::abs(dg) + std::abs(db);

                if (diff > threshold)
                    return true;
            }
        }

        // ---- 端数（8ピクセルに満たない部分）はスカラ ----
        for (; xx < block && (bx + xx) < w; ++xx) {

            const int x = bx + xx;

            uint32_t p1 = line1[x];
            uint32_t p2 = line2[x];

            if (p1 == p2)
                continue;

            int dr = int((p1 >> 16) & 0xFF) - int((p2 >> 16) & 0xFF);
            int dg = int((p1 >>  8) & 0xFF) - int((p2 >>  8) & 0xFF);
            int db = int((p1      ) & 0xFF) - int((p2      ) & 0xFF);

            int diff = std::abs(dr) + std::abs(dg) + std::abs(db);

            if (diff > threshold)
                return true;
        }
    }

    return false;
}


QList<QRect> CompareEngine::computeVisualDiffRectsFast_avx2(
    const QImage& img1, const QImage& img2)
{
    QList<QRect> rects;

    if (img1.size() != img2.size())
        return rects;

    const int w = img1.width();
    const int h = img1.height();

    const int block = 16;
    const int threshold = 120;

    for (int by = 0; by < h; by += block) {
        for (int bx = 0; bx < w; bx += block) {

            bool diff = false;

            for (int yy = 0; yy < block && (by + yy) < h && !diff; ++yy) {

                const uint32_t* l1 = reinterpret_cast<const uint32_t*>(img1.constScanLine(by + yy));
                const uint32_t* l2 = reinterpret_cast<const uint32_t*>(img2.constScanLine(by + yy));

                int xx = 0;

#if defined(__AVX2__)
                for (; xx <= block - 8 && (bx + xx + 7) < w; xx += 8) {

                    __m256i v1 = _mm256_loadu_si256((__m256i*)&l1[bx + xx]);
                    __m256i v2 = _mm256_loadu_si256((__m256i*)&l2[bx + xx]);

                    __m256i cmp = _mm256_cmpeq_epi32(v1, v2);
                    int mask = _mm256_movemask_epi8(cmp);

                    if (mask == -1)
                        continue;

                    // 8ピクセルだけスカラでしきい値判定
                    for (int k = 0; k < 8; ++k) {
                        int x = bx + xx + k;
                        if (x >= w)
                            break;

                        uint32_t p1 = l1[x];
                        uint32_t p2 = l2[x];

                        if (p1 == p2)
                            continue;

                        int dr = int((p1 >> 16) & 0xFF) - int((p2 >> 16) & 0xFF);
                        int dg = int((p1 >>  8) & 0xFF) - int((p2 >>  8) & 0xFF);
                        int db = int((p1      ) & 0xFF) - int((p2      ) & 0xFF);

                        if (std::abs(dr) + std::abs(dg) + std::abs(db) > threshold) {
                            diff = true;
                            break;
                        }
                    }
                }
#endif \
    // 端数
                for (; xx < block && (bx + xx) < w && !diff; ++xx) {
                    int x = bx + xx;

                    uint32_t p1 = l1[x];
                    uint32_t p2 = l2[x];

                    if (p1 == p2)
                        continue;

                    int dr = int((p1 >> 16) & 0xFF) - int((p2 >> 16) & 0xFF);
                    int dg = int((p1 >>  8) & 0xFF) - int((p2 >>  8) & 0xFF);
                    int db = int((p1      ) & 0xFF) - int((p2      ) & 0xFF);

                    if (std::abs(dr) + std::abs(dg) + std::abs(db) > threshold) {
                        diff = true;
                        break;
                    }
                }
            }

            if (diff)
                rects.append(QRect(bx, by, block, block));
        }
    }

    return rects;
}




QList<QRectF> CompareEngine::fastVisualDiffRects(
    const PdfPage &page1, const PdfPage &page2, double dpi)
{
    QList<QRectF> result;

    double fastDpi = 48.0;

    QImage img1 = renderPageCached(page1, fastDpi).convertToFormat(QImage::Format_ARGB32);
    QImage img2 = renderPageCached(page2, fastDpi).convertToFormat(QImage::Format_ARGB32);

    alignImageSizes(img1, img2);

    QList<QRect> rectsPx = computeVisualDiffRectsFast(img1, img2);
    rectsPx = normalizeRectsByMode(rectsPx, CompareMode::CompareFastVisual);


    // 4. Pixel → PDF 座標に戻す
    // ---------------------------------------------------------
    QSize pageSizePx = img1.size();
    result.reserve(rectsPx.size());

    for (const QRect &r : rectsPx){
        result.append(rectPixelsToPdfFast(r, pageSizePx, fastDpi));
    }

    return result;
}


//--------------------------------------
// テキスト差分
//--------------------------------------

QList<QRectF> CompareEngine::computeCharacterDiffRects(
    const PdfPage &p1, const PdfPage &p2, double dpi)
{
    // 1. 単語単位の TextBox を取得（extractTextBoxesCached）
    // 1. 単語 TextBox（距離ベースで再結合）
    // Poppler 由来の単語
    auto words1Poppler = extractTextBoxesCached(p1);
    auto words2Poppler = extractTextBoxesCached(p2);

    // OCR 由来の文字（または単語扱い）
    //auto words1Ocr = runOcr(p1, dpi);
    //auto words2Ocr = runOcr(p2, dpi);

    // マージ
    //auto words1 = mergePopplerAndOcr(words1Poppler, words1Ocr);
    //auto words2 = mergePopplerAndOcr(words2Poppler, words2Ocr);

    // ここからは今のパイプラインそのまま
    auto words1 = sortAndMergeWordBoxes(words2Poppler);
    auto words2 = sortAndMergeWordBoxes(words2Poppler);

    // 2. 文字単位に分割（均等割り bbox 再構築）
    QList<TextBox> chars1 = getCharacters(words1);
    QList<TextBox> chars2 = getCharacters(words2);

    // 3. 文字列を作成
    QString s1, s2;
    s1.reserve(chars1.size());
    s2.reserve(chars2.size());
    for (const auto &tb : chars1) s1.append(tb.text);
    for (const auto &tb : chars2) s2.append(tb.text);

    // 4. LCS で差分 index を取得
    QList<int> diff = computeLcsDiffCharacters(s1, s2);

    // 5. diff index → bbox
    QList<QRectF> rectsPdf;
    rectsPdf.reserve(diff.size());
    for (int idx : diff) {
        if (idx < chars1.size())
            rectsPdf.append(chars1[idx].bbox);
    }

    // 6. PDF → ピクセル座標
    auto raw = m_doc1->rawPage(p1.index());
    QSize pageSizePx = raw->pageSizeF().toSize();

    QList<QRect> rectsPx;
    rectsPx.reserve(rectsPdf.size());
    for (const QRectF &r : rectsPdf)
        rectsPx.append(rectPdfToPixelsFast(r, dpi));

    // 7. マージ
    rectsPx = normalizeRectsByMode(rectsPx, CompareMode::CompareCharacters);

    // 8. ピクセル → PDF 座標
    QList<QRectF> result;
    result.reserve(rectsPx.size());
    for (const QRect &r : rectsPx)
        result.append(rectPixelsToPdfFast(r, pageSizePx, dpi));

    return result;
}


QList<TextBox> CompareEngine::sortAndMergeWordBoxes(const QList<TextBox>& boxes)
{
    if (boxes.isEmpty())
        return boxes;

    // --- 1. 行ごとにグループ化 ---
    QList<QList<TextBox>> lines;
    QList<TextBox> currentLine;

    const double lineThreshold = 1.5;

    for (const auto& b : boxes) {
        if (currentLine.isEmpty()) {
            currentLine.append(b);
            continue;
        }

        double dy = qAbs(currentLine.last().bbox.y() - b.bbox.y());

        if (dy < lineThreshold) {
            currentLine.append(b);
        } else {
            lines.append(currentLine);
            currentLine.clear();
            currentLine.append(b);
        }
    }
    if (!currentLine.isEmpty())
        lines.append(currentLine);

    // --- 2. 行内で x 座標順に完全ソート ---
    for (auto& line : lines) {
        std::sort(line.begin(), line.end(),
                  [](const TextBox& a, const TextBox& b) {
                      return a.bbox.x() < b.bbox.x();
                  });
    }

    // --- 3. 距離ベースで単語を再結合 ---
    QList<TextBox> merged;
    for (const auto& line : lines) {
        QList<TextBox> m = mergeWordBoxesByDistance(line);
        merged.append(m);
    }

    return merged;
}

QList<TextBox> CompareEngine::mergeWordBoxesByDistance(const QList<TextBox>& boxes)
{
    if (boxes.isEmpty())
        return boxes;

    QList<TextBox> out;
    out.reserve(boxes.size());

    TextBox current = boxes[0];

    for (int i = 1; i < boxes.size(); ++i) {
        const TextBox& next = boxes[i];

        // 同じ行判定（y が近い）
        bool sameLine = qAbs(current.bbox.y() - next.bbox.y()) < 1.5;

        // x 距離（単語間の隙間）
        double gap = next.bbox.x() - (current.bbox.x() + current.bbox.width());

        // しきい値：文字幅の 1.5 倍以内なら同じ単語とみなす
        double threshold = current.bbox.height() * 0.8;
        // ※明細 PDF は高さが安定 → 高さベースが最も安定

        if (sameLine && gap >= 0 && gap < threshold) {
            // 単語を結合
            current.text += next.text;
            current.bbox = current.bbox.united(next.bbox);
        } else {
            out.append(current);
            current = next;
        }
    }

    out.append(current);
    return out;
}


QList<TextBox> CompareEngine::getCharacters(const QList<TextBox>& wordBoxes)
{
    QList<TextBox> chars;
    chars.reserve(wordBoxes.size() * 8);

    for (const TextBox& wb : wordBoxes) {

        const QString& text = wb.text;
        int len = text.length();
        if (len == 0)
            continue;

        double totalWidth = wb.bbox.width();
        double charWidth = totalWidth / len;

        for (int i = 0; i < len; ++i) {
            TextBox cb;
            cb.text = text.mid(i, 1);

            double left = wb.bbox.left() + charWidth * i;
            cb.bbox = QRectF(left,
                             wb.bbox.top(),
                             charWidth,
                             wb.bbox.height());

            chars.append(cb);
        }
    }

    return chars;
}

QList<QRectF> CompareEngine::strictTextDiffRects(const PdfPage &page1,
                                                 const PdfPage &page2) const
{
    return const_cast<CompareEngine*>(this)->strictTextDiffRects(page1, page2, _currentDpi);
}


// CompareWords
QList<QRectF> CompareEngine::strictTextDiffRects(
    const PdfPage &page1,
    const PdfPage &page2,
    double dpi)
{
    QList<QRectF> result;

    // 1. TextBox 抽出（キャッシュ）
    QList<TextBox> &text1 = extractTextBoxesCached(page1);
    QList<TextBox> &text2 = extractTextBoxesCached(page2);

    if (text1.isEmpty() && text2.isEmpty())
        return result;

    normalizeTextBoxLines(text1);
    normalizeTextBoxLines(text2);

    // 2. 行単位にクラスタリング（高速化）
    QList<TextLine> lines1 = clusterTextLines(text1);
    QList<TextLine> lines2 = clusterTextLines(text2);

    QList<QRectF> rectsPdf;

    // 3. 行単位で比較
    const int maxLines = std::max(lines1.size(), lines2.size());
    for (int i = 0; i < maxLines; ++i) {

        const TextLine* l1 = (i < lines1.size() ? &lines1[i] : nullptr);
        const TextLine* l2 = (i < lines2.size() ? &lines2[i] : nullptr);

        // 片方しかない → 差分
        if (!l1 || !l2) {
            const TextLine* diff = l1 ? l1 : l2;
            rectsPdf.append(diff->bbox);
            continue;
        }

        // 完全一致（ハッシュ一致）ならスキップ
        if (hashLine(*l1) == hashLine(*l2))
            continue;

        // 4.  Words の LCS 比較
        QList<int> diffIndices;


        // Words
        QStringList w1 = strictWordsFromLine(*l1);
        QStringList w2 = strictWordsFromLine(*l2);
        diffIndices = computeLcsDiffWords(w1, w2);


        // 5. 差分 index → bbox
        QRectF bbox;
        for (int idx : diffIndices) {
            if (idx < l1->boxes.size())
                bbox = bbox.united(l1->boxes[idx].bbox);
        }

        if (!bbox.isNull())
            rectsPdf.append(bbox);
    }

    // 6. PDF → ピクセル座標
    QList<QRect> rectsPx;
    rectsPx.reserve(rectsPdf.size());
    for (const QRectF &r : rectsPdf)
        rectsPx.append(rectPdfToPixelsFast(r, dpi));

    // 7. マージ
    auto raw = m_doc1->rawPage(page1.index());
    QSize pageSizePx = raw->pageSizeF().toSize();
    rectsPx = normalizeRectsByMode(rectsPx, CompareMode::CompareWords);

    // 8. ピクセル → PDF 座標
    result.reserve(rectsPx.size());
    for (const QRect &r : rectsPx)
        result.append(rectPixelsToPdfFast(r, pageSizePx, dpi));

    return result;
}


// FastText
QList<QRectF> CompareEngine::fastTextDiffRects(
    const PdfPage &page1, const PdfPage &page2)
{
    QList<QRectF> result;

    // 1. TextBox 抽出
    QList<TextBox> &text1 = extractTextBoxesCached(page1);
    QList<TextBox> &text2 = extractTextBoxesCached(page2);

    if (text1.isEmpty() && text2.isEmpty())
        return result;

    normalizeTextBoxLines(text1);
    normalizeTextBoxLines(text2);

    // 2. 行単位にクラスタリング
    QList<TextLine> lines1 = clusterTextLines(text1);
    QList<TextLine> lines2 = clusterTextLines(text2);

    // 3. FastText の差分（行単位）
    QList<TextDiff> diffs = computeTextDiffFastLines(lines1, lines2);
    if (diffs.isEmpty())
        return result;

    // 4. PDF → px
    double fastTextDpi = 72.0;
    QList<QRect> rectsPx;
    rectsPx.reserve(diffs.size());
    for (const TextDiff &d : diffs)
        rectsPx.append(rectPdfToPixelsFast(d.boundingBox, fastTextDpi));

    // 5. 弱めのマージ（FastText 用）
    rectsPx = normalizeRectsByMode(rectsPx, CompareMode::CompareFastText);

    // 6. px → PDF
    auto raw = m_doc1->rawPage(page1.index());
    QSize pageSizePx = raw->pageSizeF().toSize();

    result.reserve(rectsPx.size());
    for (const QRect &r : rectsPx)
        result.append(rectPixelsToPdfFast(r, pageSizePx, fastTextDpi));

    return result;
}


bool isSameLine(const TextBox& a, const TextBox& b)
{
    const QRectF& ra = a.bbox;
    const QRectF& rb = b.bbox;

    // 上端の差
    double dyTop = std::abs(ra.top() - rb.top());

    // 高さの代表値
    double h = std::min(ra.height(), rb.height());

    // 許容する行ずれ（高さの 40% まで）
    double lineThreshold = h * 0.4;

    return dyTop <= lineThreshold;
}



bool isSameLineFast(const TextLine& a, const TextLine& b)
{
    return hashLine(a) == hashLine(b);
}

QList<TextDiff> CompareEngine::computeTextDiffFastLines(
    const QList<TextLine>& a,
    const QList<TextLine>& b)
{
    QList<TextDiff> result;

    const int n = a.size();
    const int m = b.size();
    const int maxLines = std::max(n, m);

    // 行番号で比較（FastText なので LCS は使わない）
    for (int i = 0; i < maxLines; ++i) {

        const TextLine* la = (i < n ? &a[i] : nullptr);
        const TextLine* lb = (i < m ? &b[i] : nullptr);

        // 片方にしか行がない → 差分
        if (!la || !lb) {
            const TextLine* diff = la ? la : lb;
            TextDiff d;
            d.boundingBox = diff->bbox;
            d.text = ""; // FastText では text は使わない
            result.append(d);
            continue;
        }

        // 行内容が一致しない → 差分
        if (!isSameLineFast(*la, *lb)) {
            TextDiff d;
            d.boundingBox = la->bbox.united(lb->bbox);
            d.text = "";
            result.append(d);
        }
    }

    return result;
}


void CompareEngine::setStartupParameters(const StartupParameters* params)
{
    _startupParameters = params;
}

//--------------------------------------
// ページレンダリング（キャッシュ付き）
//--------------------------------------
QImage CompareEngine::renderPageCached(const PdfPage &page, double dpi)
{
    qDebug() << "[renderPageCached] START docId=" << page.docId()
             << "index=" << page.index() << "dpi=" << dpi;

    // ★ dpi を整数化（キャッシュキー安定化）
    int dpiTimes10 = static_cast<int>(dpi * 10.0 + 0.5);

    // ★ キャッシュキー生成（画像キャッシュ）
    PageKey key;
    key.docId        = page.docId();
    key.pageIndex    = page.index();
    key.dpiTimes10   = dpiTimes10;
    key.compareMode  = static_cast<int>(_compareMode);

    // GUI の描画モード
    key.drawMode     = _startupParameters->drawMode;

    // GUI の show モード（Difference / Exclusion / XOR / Highlighting）
    key.showMode     = _startupParameters->showModeValue;

    // Zoom
    key.zoom         = _startupParameters->zoom;

    // Margins
    key.marginsEnabled = _startupParameters->marginsEnabled;
    key.topMargin      = _startupParameters->topMargin;
    key.bottomMargin   = _startupParameters->bottomMargin;
    key.leftMargin     = _startupParameters->leftMargin;
    key.rightMargin    = _startupParameters->rightMargin;

    // Zoning
    key.zoningEnabled = _startupParameters->zoningEnabled;
    key.columns       = _startupParameters->columns;
    key.toleranceR    = _startupParameters->toleranceR;
    key.toleranceY    = _startupParameters->toleranceY;
    key.showZones     = _startupParameters->showZones;

    // Highlight
    key.highlightEnabled = _startupParameters->highlightEnabled;

    auto itRender = m_renderCache.find(key);
    if (itRender != m_renderCache.end() && itRender->valid) {
        qDebug() << "[CACHE HIT]"
                 << "docId=" << key.docId
                 << "pageIndex=" << key.pageIndex;
        return itRender->img;
    }

    qDebug() << "[CACHE MISS]"
             << "docId=" << key.docId
             << "pageIndex=" << key.pageIndex;

    auto &entry = m_renderCache[key];
    if (entry.valid)
        return entry.img;

    // ★ PdfDocument を docId から取得
    const PdfDocument* doc = nullptr;
    if (m_doc1 && page.docId() == m_doc1->docId())
        doc = m_doc1;
    else if (m_doc2 && page.docId() == m_doc2->docId())
        doc = m_doc2;

    if (!doc)
        return QImage();

    // ★ Poppler::Page キャッシュキー（docId, pageIndex）
    auto pageKey = std::make_pair(page.docId(), page.index());

    Poppler::Page* p = nullptr;

    // ★ Poppler::Page キャッシュにある？
    auto it = m_pageCache.find(pageKey);
    if (it != m_pageCache.end()) {
        p = it->second.get();
    } else {
        // ★ 初回だけ rawPage() で生成
        auto newPage = doc->rawPage(page.index());
        if (!newPage)
            return QImage();

        p = newPage.get();
        m_pageCache[pageKey] = std::move(newPage);
    }

    // ★ ここで初めてレンダリング
    QImage img = p->renderToImage(dpi, dpi);

    if (img.isNull()) {
        // フォールバック（白紙）
        const double scale = dpi / 72.0;
        const QSizeF pageSizePt = p->pageSizeF();
        const int w = qMax(1, qRound(pageSizePt.width() * scale));
        const int h = qMax(1, qRound(pageSizePt.height() * scale));
        img = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::white);
    }

/*
    // Poppler が返した画像のサイズを取得
    const int w = img.width();
    const int h = img.height();

    // アンチエイリアス無しで再描画するための白紙キャンバス
    QImage noAA(w, h, QImage::Format_ARGB32_Premultiplied);
    noAA.fill(Qt::white);

    QPainter painter(&noAA);

    // ★ アンチエイリアス完全 OFF
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setRenderHint(QPainter::TextAntialiasing, false);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);

    // Poppler の描画結果をそのまま貼り付ける（AA 無し）
    painter.drawImage(0, 0, img);
    painter.end();

    img = noAA;
*/

    entry.img = img;
    entry.valid = true;
    return entry.img;
}

/*
QImage CompareEngine::renderPageCached(const PdfPage &page, double dpi)
{
    qDebug() << "[renderPageCached] START docId=" << page.docId()
             << "index=" << page.index() << "dpi=" << dpi;
    // ★ dpi を整数化（ハッシュ安定化）
    int dpiTimes10 = static_cast<int>(dpi * 10.0 + 0.5);
    // ★ キャッシュキー生成
    PageKey key{
        page.docId(),
        page.index(),
        dpiTimes10,
        static_cast<int>(_compareMode),
        static_cast<int>(_drawMode)
    };
    auto &entry = m_renderCache[key];

    if (entry.valid)
        return entry.img;

    qDebug() << "[renderPageCached] m_doc1 =" << (void*)m_doc1;
    qDebug() << "[renderPageCached] m_doc2 =" << (void*)m_doc2;
    if (m_doc1)
        qDebug() << "[renderPageCached] m_doc1->docId() =" << m_doc1->docId();
    if (m_doc2)
        qDebug() << "[renderPageCached] m_doc2->docId() =" << m_doc2->docId();

    // ★ PdfDocument を docId から取得
    const PdfDocument* doc = nullptr;
    if (m_doc1 && page.docId() == m_doc1->docId())
        doc = m_doc1;
    else if (m_doc2 && page.docId() == m_doc2->docId())
        doc = m_doc2;

    if (!doc)
        return QImage();



    //Poppler::Page *p = page.raw();
    // ★ Poppler::Page を Document から取り直す
    auto p = doc->rawPage(page.index());
    qDebug() << "[renderPageCached] raw=" << (void*)p.get();
    if (!p)
        return QImage();


    QImage img = p->renderToImage(dpi, dpi);
    qDebug() << "[strictVisualDiffRects] returned img1";
    if (img.isNull()) {
        const double scale = dpi / 72.0;
        const QSizeF pageSizePt = p->pageSizeF();
        const int w = qMax(1, qRound(pageSizePt.width() * scale));
        const int h = qMax(1, qRound(pageSizePt.height() * scale));
        img = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::white);
    }

    entry.img = img;
    entry.valid = true;
    return entry.img;
}*/


//--------------------------------------
// キャッシュクリア
//--------------------------------------

void CompareEngine::clearAllCaches()
{
    m_renderCache.clear();
    //m_textCache.clear();
    m_diffCache.clear();
}

void CompareEngine::clearDocCaches(int docId)
{
    for (auto it = m_renderCache.begin(); it != m_renderCache.end(); ) {
        if (it.key().docId == docId)
            it = m_renderCache.erase(it);
        else
            ++it;
    }

    for (auto it = m_textCache.begin(); it != m_textCache.end(); ) {
        if (it.key().docId == docId)
            it = m_textCache.erase(it);
        else
            ++it;
    }

    for (auto it = m_diffCache.begin(); it != m_diffCache.end(); ) {
        if (it.key().docId1 == docId || it.key().docId2 == docId)
            it = m_diffCache.erase(it);
        else
            ++it;
    }
}

//--------------------------------------
// テキスト抽出キャッシュ
//--------------------------------------

QList<TextBox>& CompareEngine::extractTextBoxesCached(const PdfPage &page)
{
    TextKey key{ page.docId(), page.index() };
    auto &entry = m_textCache[key];

    if (entry.valid)
        return entry.boxes;

    QList<TextBox> boxes;
    boxes.reserve(256);

    // 1. Poppler から TextBox 抽出
    TextBoxList pdfBoxes = getTextBoxes(page);

    for (const auto &tb : pdfBoxes) {

        if (!tb)
            continue;

        Poppler::TextBox* raw = tb->raw();
        if (!raw)
            continue;

        QString text = raw->text().trimmed();
        if (text.isEmpty())
            continue;

        TextBox box;
        box.text = text;
        box.bbox = raw->boundingBox();
        boxes.append(box);
    }

    // 2. y → x の順でソート（行マージはしない）
    std::sort(boxes.begin(), boxes.end(),
              [](const TextBox &a, const TextBox &b) {
                  if (qAbs(a.bbox.y() - b.bbox.y()) < 1.0)
                      return a.bbox.x() < b.bbox.x();
                  return a.bbox.y() < b.bbox.y();
              });

    // ★ 行マージは削除する（ここが重要）

    entry.boxes = boxes;
    entry.valid = true;
    return entry.boxes;
}



//--------------------------------------
// 座標変換
//--------------------------------------

QRect CompareEngine::rectPdfToPixelsFast(const QRectF &r, double dpi)
{
    const double scale = dpi / 72.0;
    return QRect(
        int(r.x() * scale),
        int(r.y() * scale),
        int(r.width() * scale),
        int(r.height() * scale)
        );
}

QRectF CompareEngine::rectPixelsToPdfFast(const QRect &r,
                                          const QSize &imageSize,
                                          double dpi) const
{
    Q_UNUSED(imageSize);

    if (dpi <= 0.0)
        return QRectF();

    const double scale = 72.0 / dpi;

    const double xPt = r.x() * scale;
    const double yPt = r.y() * scale;
    const double wPt = r.width() * scale;
    const double hPt = r.height() * scale;

    return QRectF(xPt, yPt, wPt, hPt);
}


//--------------------------------------
// マージン計算（現状は未使用なのでフルページ）
//--------------------------------------

QRectF CompareEngine::pointRectForMargins(const QSize &size) const
{
    Q_UNUSED(_marginsEnabled);
    Q_UNUSED(_topMargin);
    Q_UNUSED(_bottomMargin);
    Q_UNUSED(_leftMargin);
    Q_UNUSED(_rightMargin);

    return QRectF(0, 0, size.width(), size.height());
}

QRect CompareEngine::pixelRectForMargins(const QSize &size) const
{
    Q_UNUSED(_marginsEnabled);
    Q_UNUSED(_topMargin);
    Q_UNUSED(_bottomMargin);
    Q_UNUSED(_leftMargin);
    Q_UNUSED(_rightMargin);

    return QRect(0, 0, size.width(), size.height());
}

//--------------------------------------
// ビュー用レンダリング
//--------------------------------------

QImage CompareEngine::renderPageForView(const PdfPage &page, double dpi)
{

    return renderPageCached(page, dpi);
}


void CompareEngine::alignImageSizes(QImage &img1, QImage &img2)
{
    int w = qMin(img1.width(),  img2.width());
    int h = qMin(img1.height(), img2.height());

    if (img1.size() != QSize(w, h))
        img1 = img1.scaled(w, h, Qt::IgnoreAspectRatio, Qt::FastTransformation);

    if (img2.size() != QSize(w, h))
        img2 = img2.scaled(w, h, Qt::IgnoreAspectRatio, Qt::FastTransformation);
}


QList<QRect> CompareEngine::normalizeRectsByMode(
    const QList<QRect> &rects,
    CompareMode mode)
{
    if (rects.isEmpty())
        return {};

    int xTol = 0;
    int yTol = 0;

    switch (mode) {
    case CompareMode::CompareVisual:
    case CompareMode::CompareFastVisual:
        xTol = 12;   // Visual 用：強め
        yTol = 4;
        break;

    case CompareMode::CompareCharacters:
    case CompareMode::CompareWords:
    case CompareMode::CompareFastText:
        xTol = 2;    // Text 用：弱め
        yTol = 1;
        break;

    default:
        xTol = 2;
        yTol = 1;
        break;
    }

    return normalizeRectsWithTol(rects, xTol, yTol);
}
// -------------------------------------------------------------
// 2. 矩形マージ（VisualDiff / TextDiff 共通）
// -------------------------------------------------------------
//共通マージ処理
QList<QRect> CompareEngine::normalizeRectsWithTol(
    const QList<QRect> &rects, int xTol, int yTol)
{
    if (rects.isEmpty())
        return {};

    QList<QRect> sorted = rects;
    std::sort(sorted.begin(), sorted.end(),
              [](const QRect &a, const QRect &b) {
                  if (a.top() == b.top())
                      return a.left() < b.left();
                  return a.top() < b.top();
              });

    QList<QRect> merged;
    QRect current = sorted.first();

    for (int i = 1; i < sorted.size(); ++i) {
        const QRect &r = sorted[i];

        bool sameRow = std::abs(current.top() - r.top()) <= yTol;
        bool closeX  = r.left() <= current.right() + xTol;

        if (sameRow && closeX) {
            current = current.united(r);
        } else {
            merged.append(current);
            current = r;
        }
    }

    merged.append(current);
    return merged;
}

