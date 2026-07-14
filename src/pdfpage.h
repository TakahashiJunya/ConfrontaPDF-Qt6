// pdfpage.h
#ifndef PDFPAGE_H
#define PDFPAGE_H

#pragma once
#include <poppler-qt6.h>
#include <memory>
#include <QImage>



class PdfDocument;

class PdfPage
{
public:
    // 通常のページ
    //PdfPage(std::unique_ptr<Poppler::Page> page, int docId, int pageIndex);
    PdfPage(const PdfDocument* doc, int docId, int pageIndex);

    // 空ページ（null ページ）
    //PdfPage(std::nullptr_t, int docId, int pageIndex);

    // コピー・ムーブ禁止（寿命を PdfDocument に固定する）
    //PdfPage(const PdfPage&) = delete;
    //PdfPage& operator=(const PdfPage&) = delete;
    //PdfPage(PdfPage&&) = delete;
    //PdfPage& operator=(PdfPage&&) = delete;

    //Poppler::Page* operator->() const { return m_page.get(); }
    //Poppler::Page* raw() const { return m_page.get(); }

    int docId() const { return m_docId; }
    int index() const { return m_pageIndex; }
    const PdfDocument* doc() const { return m_doc; }

    //bool isNull() const { return m_page == nullptr; }

    QImage renderToImage(int xDpi, int yDpi) const;

private:
    //std::unique_ptr<Poppler::Page> m_page;
    const PdfDocument* m_doc;  // ★ Document への参照
    int m_docId = -1;
    int m_pageIndex = -1;
};

#endif // PDFPAGE_H
