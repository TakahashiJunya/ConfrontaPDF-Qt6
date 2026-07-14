#include "pdfpage.h"
#include <QImage>
#include "pdfdocument.h"

PdfPage::PdfPage(const PdfDocument* doc, int docId, int pageIndex)
    : m_doc(doc), m_docId(docId), m_pageIndex(pageIndex)
{
}

QImage PdfPage::renderToImage(int xDpi, int yDpi) const
{
    auto page = m_doc->rawPage(m_pageIndex);  // ★ 毎回取り直す
    if (!page)
        return QImage();

    return page->renderToImage(xDpi, yDpi);
}

