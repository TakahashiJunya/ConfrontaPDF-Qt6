#include "viewrenderer.h"
#include "compareresults.h"
#include "pdfdocument.h"
#include "pdfpage.h"
#include "drawmode.h"

#include <QPainter>

ViewRenderer::ViewRenderer(CompareEngine &engine,
                           const PdfDocument &left,
                           const PdfDocument &right)
    : _engine(engine),
    _left(&left),
    _right(&right)
{}

void ViewRenderer::setDocuments(const PdfDocument &left, const PdfDocument &right)
{
    _left = &left;
    _right = &right;
    _engine.setDocuments(&left, &right);
}



RenderResult
ViewRenderer::render(const PagePair &pair, double dpi)
{
    if (!_left || !_right) {
        qDebug() << "ViewRenderer: documents not set!";
        return { QPixmap(), QPixmap() };
    }

    const PdfPage& p1 = _left->page(pair.left);
    const PdfPage& p2 = _right->page(pair.right);

    qDebug() << "m_pdfDrawMode = " << static_cast<int>(m_pdfDrawMode);
    qDebug() << "pair.left = " << pair.left << "pair.right = " << pair.right;
    switch (m_pdfDrawMode) {

    case PdfDrawMode::PdfOverlay:
        return renderOverlayWithDiff(p1, p2, dpi);

    case PdfDrawMode::PdfDiffOnly:
        return renderDiffOnly(p1, p2, dpi);

    case PdfDrawMode::PdfNormal:
        return renderNormal(p1, p2, dpi);


    case PdfDrawMode::PdfSideBySide:
    default:
        return renderSideBySide(p1, p2, dpi);
    }
}


RenderResult
ViewRenderer::renderNormal(const PdfPage &p1, const PdfPage &p2, double dpi)
{
    ComparePageResult diff = _engine.comparePageDiff(p1, p2, dpi);
    QImage img1 = _engine.renderPageForView(p1, dpi);
    QImage img2 = _engine.renderPageForView(p2, dpi);

    RenderResult result;
    result.left = QPixmap::fromImage(img1);
    result.right = QPixmap::fromImage(img2);
    result.pageCompareResult = diff;

    return result;

}

RenderResult
ViewRenderer::renderSideBySide(const PdfPage &p1, const PdfPage &p2, double dpi)
{
    ComparePageResult diff = _engine.comparePageDiff(p1, p2, dpi);

    QImage img1 = _engine.renderPageForView(p1, dpi);
    QImage img2 = _engine.renderPageForView(p2, dpi);

    QPixmap pix1 = QPixmap::fromImage(img1);
    QPixmap pix2 = QPixmap::fromImage(img2);

    QPainter p1p(&pix1);
    QPainter p2p(&pix2);

    QColor color(255, 0, 0, 80);
    p1p.setBrush(color);
    p2p.setBrush(color);
    p1p.setPen(Qt::NoPen);
    p2p.setPen(Qt::NoPen);

    for (const QRectF &r : diff.mergedRects) {
        QRect px = CompareEngine::rectPdfToPixelsFast(r, dpi);
        p1p.drawRect(px);
        p2p.drawRect(px);
    }

    RenderResult result;
    result.left = pix1;
    result.right = pix2;
    result.pageCompareResult = diff;

    return result;
}



RenderResult
ViewRenderer::renderOverlay(const PdfPage &p1, const PdfPage &p2, double dpi)
{
    QImage img1 = _engine.renderPageForView(p1, dpi);
    QImage img2 = _engine.renderPageForView(p2, dpi);

    QPixmap pix(img1.size());
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.drawImage(0, 0, img1);
    p.setOpacity(0.5);
    p.drawImage(0, 0, img2);

    RenderResult result;
    result.left = pix;
    result.right = QPixmap();

    return result;
}

RenderResult
ViewRenderer::renderOverlayWithDiff(const PdfPage &p1, const PdfPage &p2, double dpi)
{
    // 1. 生画像をレンダリング（Overlay と同じ）
    QImage img1 = _engine.renderPageForView(p1, dpi);
    QImage img2 = _engine.renderPageForView(p2, dpi);

    // 2. 差分情報を取得（CompareEngine の結果）
    ComparePageResult diff = _engine.comparePageDiff(p1, p2, dpi);

    // 3. Overlay を作成
    QPixmap overlay(img1.size());
    overlay.fill(Qt::transparent);

    QPainter p(&overlay);
    p.drawImage(0, 0, img1);
    p.setOpacity(0.5);
    p.drawImage(0, 0, img2);

    // 4. Overlay の上に DiffRect を描画
    p.setOpacity(1.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 0, 0, 80)); // 半透明赤

    for (const QRectF &r : diff.mergedRects) {
        QRect px = CompareEngine::rectPdfToPixelsFast(r, dpi);
        p.drawRect(px);
    }

    RenderResult result;
    result.left = overlay;
    result.right = QPixmap(); // 右側は空
    result.pageCompareResult = diff;

    return result;
}

RenderResult
ViewRenderer::renderDiffOnly(const PdfPage &p1, const PdfPage &p2, double dpi)
{
    ComparePageResult diff = _engine.comparePageDiff(p1, p2, dpi);

    QImage tmp = _engine.renderPageForView(p1, dpi);
    QSize pageSizePx = tmp.size();

    QPixmap pix1(pageSizePx);
    QPixmap pix2(pageSizePx);
    pix1.fill(Qt::white);
    pix2.fill(Qt::white);

    QPainter p1p(&pix1);
    QPainter p2p(&pix2);

    QColor color(255, 0, 0, 80);
    p1p.setBrush(color);
    p2p.setBrush(color);
    p1p.setPen(Qt::NoPen);
    p2p.setPen(Qt::NoPen);

    for (const QRectF &r : diff.mergedRects) {
        QRect px = CompareEngine::rectPdfToPixelsFast(r, dpi);
        p1p.drawRect(px);
        p2p.drawRect(px);
    }

    RenderResult result;
    result.left = pix1;
    result.right = pix2;
    result.pageCompareResult = diff;

    return result;
}


QPixmap ViewRenderer::renderSinglePage(const PdfPage &page, double dpi)
{
    // CompareEngine から QImage を取得
    QImage img = _engine.renderPageForView(page, dpi);

    if (img.isNull())
        return QPixmap();

    return QPixmap::fromImage(img);
}
