#ifndef COMPAREENGINE_H
#define COMPAREENGINE_H

#include <QPainterPath>
#include "differencetype.h"
#include "startupparameters.h"
#include "compareresults.h"
#include "pdfpage.h"
#include <QImage>
#include <QList>
#include <QRectF>
#include <QCache>
#include "pure_diff.h"
#include "pure_diff_text.h"
#include "comparepageresult.hpp"
//#include <tesseract/baseapi.h>
//#include <leptonica/allheaders.h>

// キャッシュ用 キー  単ページ画像キャッシュ（QImage）
struct PageKey
{
    int docId;
    int pageIndex;
    int dpiTimes10;

    // CompareEngine の比較モード
    int compareMode;     // Appearance / Characters / Words

    // GUI の描画モード（SideBySide / DiffOnly / Overlay）
    int drawMode;

    // GUI の show モード（Difference / Exclusion / XOR / Highlighting）画像合成
    int showMode;

    // Zoom（%）
    int zoom;

    // Margins
    bool marginsEnabled;
    int topMargin;
    int bottomMargin;
    int leftMargin;
    int rightMargin;

    // Zoning
    bool zoningEnabled;
    int columns;
    int toleranceR;
    int toleranceY;
    bool showZones;

    // Highlight
    bool highlightEnabled;

    bool operator==(const PageKey &o) const noexcept {
        return docId == o.docId &&
               pageIndex == o.pageIndex &&
               dpiTimes10 == o.dpiTimes10 &&
               compareMode == o.compareMode &&
               drawMode == o.drawMode &&
               showMode == o.showMode &&
               zoom == o.zoom &&
               marginsEnabled == o.marginsEnabled &&
               topMargin == o.topMargin &&
               bottomMargin == o.bottomMargin &&
               leftMargin == o.leftMargin &&
               rightMargin == o.rightMargin &&
               zoningEnabled == o.zoningEnabled &&
               columns == o.columns &&
               toleranceR == o.toleranceR &&
               toleranceY == o.toleranceY &&
               showZones == o.showZones &&
               highlightEnabled == o.highlightEnabled;
    }
};


inline uint qHash(const PageKey &k, uint seed = 0) noexcept
{
    return qHashMulti(seed,
                      k.docId,
                      k.pageIndex,
                      k.dpiTimes10,
                      k.compareMode,
                      k.drawMode,
                      k.showMode,
                      k.zoom,
                      k.marginsEnabled,
                      k.topMargin,
                      k.bottomMargin,
                      k.leftMargin,
                      k.rightMargin,
                      k.zoningEnabled,
                      k.columns,
                      k.toleranceR,
                      k.toleranceY,
                      k.showZones,
                      k.highlightEnabled
                      );
}


// 抽出テキストキャッシュ 単ページテキストキャッシュ
struct TextKey {
    int docId;
    int pageIndex;
    int compareMode;

    bool operator==(const TextKey &o) const noexcept {
        return docId == o.docId &&
               pageIndex == o.pageIndex &&
               compareMode == o.compareMode;
    }
};

inline size_t qHash(const TextKey &k, uint seed = 0) {
    return qHash(k.docId, seed)
           ^ qHash(k.pageIndex)
           ^ qHash(k.compareMode);
}

// 差分キャッシュ  2ページ間の差分結果（矩形リスト）
struct PagePairKey {
    int docId1;
    int pageIndex1;
    int docId2;
    int pageIndex2;
    int dpiTimes10;     // ★ double → int に変換
    int compareMode;    // ★ 追加
    //int drawMode;       // ★ 追加

    bool operator<(const PagePairKey &o) const {
        if (docId1 != o.docId1) return docId1 < o.docId1;
        if (pageIndex1 != o.pageIndex1) return pageIndex1 < o.pageIndex1;
        if (docId2 != o.docId2) return docId2 < o.docId2;
        if (pageIndex2 != o.pageIndex2) return pageIndex2 < o.pageIndex2;
        if (dpiTimes10 != o.dpiTimes10) return dpiTimes10 < o.dpiTimes10;
        return compareMode < o.compareMode;
        //return drawMode < o.drawMode;
    }
};
inline size_t qHash(const PagePairKey &k, uint seed = 0)
{
    return qHash(k.docId1, seed)
           ^ qHash(k.pageIndex1)
           ^ qHash(k.docId2)
           ^ qHash(k.pageIndex2)
           ^ qHash(k.dpiTimes10)
           ^ qHash(k.compareMode);
}

// エントリ
struct RenderEntry {
    bool valid = false;
    QImage img;
};


struct DiffEntry {
    bool valid = false;
    QList<QRectF> visual;
    QList<QRectF> text;
    QList<QRectF> merged;
    double usedDpi = 0.0;
};

struct TextEntry {
    QList<TextBox> boxes;
    bool valid = false;
};


class CompareEngine {


public:
    CompareEngine();
    ~CompareEngine();
    CompareEngine(double dpi, double tolR_pt, double smallRectThresholdPt);
    explicit CompareEngine(Debug debug);
    std::function<void(int current, int total)> progressCallback;
    void setStartupParameters(const StartupParameters* params);

    //
    // 設定（StartupParameters から渡す）
    void setComparisonMode(CompareMode mode);

    void setMarginsEnabled(bool enabled);
    void setMargins(int top, int bottom, int left, int right);

    void setZoning(bool enabled, int columns, int tolR, int tolY);

    void setZoomPercent(int percent);
    void setOverlap(int overlap);
    void setOpacity(int opacity);
    void setSquareSize(int size);
    void setRuleWidth(double width);
    void setDocuments(const PdfDocument* doc1, const PdfDocument* doc2);
    static QRect rectPdfToPixelsFast(const QRectF &r, double dpi);



    //
    // 文書全体の比較（GUI/CLI 共通）
    //
    CompareResults compareDocuments(PdfDocument &pdf1,
                                    PdfDocument &pdf2,
                                    QList<int> page_index1,
                                    QList<int> page_index2,
                                    int pageCount);

    //
    // 単ページ比較（GUI のインタラクティブ比較でも使う）
    //
    DifferenceType comparePagePair(const PdfPage &page1, const PdfPage &page2);


    // キャッシュ
    // renderPageCached, extractTextBoxesCached, comparePageDiff などで利用
    void clearAllCaches();
    void clearDocCaches(int docId);


    QList<TextBox>& extractTextBoxesCached(const PdfPage &page);

    ComparePageResult comparePageDiff(const PdfPage &p1,
                                      const PdfPage &p2);
    ComparePageResult comparePageDiff(const PdfPage &p1,
                                      const PdfPage &p2,
                                      double dpi);
    // ページペアの差分有無（CLI 用）
    DifferenceType comparePagePair(const PdfPage &page1,
                                   const PdfPage &page2,
                                   double dpi);



    // 視覚差分（高速・GUI 用）
    QList<QRectF> fastVisualDiffRects(const PdfPage &page1,
                                      const PdfPage &page2,
                                      double dpi);



    // テキスト差分（高速・GUI 用）
    QList<QRectF> fastTextDiffRects(const PdfPage &page1,
                                    const PdfPage &page2);

    // 結果を描画するだけ
    QImage renderPageForView(const PdfPage &page, double dpi);

    void setSideBySideMode(bool b) { m_sideBySide = b; }

    using DiffFunc = QList<QRect>(*)(const QImage&, const QImage&);
    std::atomic_bool cancelRequested = false;


private:
    bool m_sideBySide = true;
    // 視覚差分（厳密）
    static QList<QRect> computeVisualDiffRectsStrict(
        const QImage& img1, const QImage& img2);


    QList<QRectF> strictVisualDiffRects(const PdfPage &page1,
                                        const PdfPage &page2,
                                        double dpi);

    // テキスト差分（厳密）
    QList<QRectF> computeCharacterDiffRects(
        const PdfPage &p1, const PdfPage &p2, double dpi);
    QList<QRectF> strictTextDiffRects(const PdfPage &page1,
                                      const PdfPage &page2,
                                      double dpi);

    QList<QRectF> strictTextDiffRects(const PdfPage &page1,
                                      const PdfPage &page2) const;


    DifferenceType getTheDifference(const PdfPage &page1,
                                const PdfPage &page2) const;

    QRectF pointRectForMargins(const QSize &size) const;
    QRect pixelRectForMargins(const QSize &size) const;


    QList<QRectF> mergeRects(const QList<QRectF>& visual,
                             const QList<QRectF>& text);

    // ページレンダリング（キャッシュ付き）
    QImage renderPageCached(const PdfPage &page, double dpi);

    // ピクセル座標 → PDF 座標変換
    QRectF rectPixelsToPdfFast(const QRect &r,
                               const QSize &imageSize,
                               double dpi) const;


    QList<TextDiff> computeTextDiffFastLines(
        const QList<TextLine>& a,
        const QList<TextLine>& b);

    void alignImageSizes(QImage &img1, QImage &img2);

    QList<QRect> normalizeRectsByMode(
        const QList<QRect> &rects,
        CompareMode mode);

    QList<QRect> normalizeRectsWithTol(
        const QList<QRect> &rects, int xTol, int yTol);

    QList<TextBox> getCharacters(const QList<TextBox>& wordBoxes);
    QList<TextBox> mergeWordBoxesByDistance(const QList<TextBox>& boxes);
    QList<TextBox> sortAndMergeWordBoxes(const QList<TextBox>& boxes);
    const StartupParameters* _startupParameters = nullptr;


private:
    Debug _debug;

    double _currentDpi = 72.0;

    // CompareMode に変更
    CompareMode _compareMode;

    bool _marginsEnabled;
    int _topMargin;
    int _bottomMargin;
    int _leftMargin;
    int _rightMargin;

    bool _zoningEnabled;
    int _columns;
    int _tolR;
    int _tolY;

    int _zoomPercent;
    int _overlap;
    int _opacity;
    int _squareSize;
    double _ruleWidth;

    QList<QRect> computeVisualDiffRectsFast(const QImage &img1,
                                            const QImage &img2);

    static QList<QRect> computeVisualDiffRectsFast_scalar(
        const QImage& img1, const QImage& img2);

    static QList<QRect> computeVisualDiffRectsFast_sse2(
        const QImage& img1, const QImage& img2);

    static QList<QRect> computeVisualDiffRectsFast_avx2(
        const QImage& img1, const QImage& img2);


    inline static DiffFunc s_diffFunc = nullptr;

    QHash<PageKey, RenderEntry> m_renderCache;
    QHash<TextKey,  TextEntry>  m_textCache;
    QMap<PagePairKey, DiffEntry> m_diffCache;

    const PdfDocument* m_doc1 = nullptr;
    const PdfDocument* m_doc2 = nullptr;

    std::map<std::pair<int,int>, std::unique_ptr<Poppler::Page>> m_pageCache;
};

#endif // COMPAREENGINE_H
