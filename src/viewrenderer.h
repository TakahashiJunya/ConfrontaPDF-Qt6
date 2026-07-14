#ifndef VIEWRENDERER_H
#define VIEWRENDERER_H

#pragma once
#include "PdfDocument.h"
#include "PdfPage.h"
#include "compare_engine.h"

struct RenderResult {
    QPixmap left;
    QPixmap right;
    ComparePageResult pageCompareResult;
};


class ViewRenderer
{
public:
    ViewRenderer(CompareEngine &engine,
                 const PdfDocument &left,
                 const PdfDocument &right);

    void setDocuments(const PdfDocument &left, const PdfDocument &right);


    RenderResult render(const PagePair &pair, double dpi);
    void setPdfDrawMode(PdfDrawMode mode) { m_pdfDrawMode = mode; }



private:
    RenderResult renderNormal(const PdfPage &p1, const PdfPage &p2, double dpi);
    RenderResult renderSideBySide(const PdfPage &p1, const PdfPage &p2, double dpi);
    RenderResult renderOverlay(const PdfPage &p1, const PdfPage &p2, double dpi);
    RenderResult renderOverlayWithDiff(const PdfPage &p1, const PdfPage &p2, double dpi);
    RenderResult renderDiffOnly(const PdfPage &p1, const PdfPage &p2, double dpi);

    QPixmap renderSinglePage(const PdfPage &page, double dpi);

private:
    CompareEngine &_engine;
    const PdfDocument* _left = nullptr;
    const PdfDocument* _right = nullptr;

    PdfDrawMode m_pdfDrawMode = PdfDrawMode::PdfSideBySide;

};

#endif
