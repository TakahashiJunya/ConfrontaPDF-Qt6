#include "pdfdocument.h"

PdfDocument::PdfDocument(std::unique_ptr<Poppler::Document> doc, int docId)
    : m_doc(std::move(doc))
    , m_docId(docId)
{
    // m_pages は廃止したので何もしない
}
PdfPage PdfDocument::page(int index) const
{
    return PdfPage(this, m_docId, index);
}


std::unique_ptr<Poppler::Page> PdfDocument::rawPage(int index) const
{
    if (!m_doc)
        return nullptr;
    return m_doc->page(index);
}


void PdfDocument::setRenderHint(Poppler::Document::RenderHint hint, bool on) const{
    if (m_doc)
        m_doc->setRenderHint(hint, on);
}


int PdfDocument::pageCount() const
{
    return m_doc ? m_doc->numPages() : 0;
}

QStringList PdfDocument::infoKeys() const {
    return m_doc ? m_doc->infoKeys() : QStringList();
}

QString PdfDocument::info(const QString& key) const {
    return m_doc ? m_doc->info(key) : QString();
}

QDateTime PdfDocument::date(const QString& key) const {
    return m_doc ? m_doc->date(key) : QDateTime();
}





Poppler::Document::PdfVersion PdfDocument::getPdfVersion() const
{
    if (!m_doc)
        return Poppler::Document::PdfVersion{0, 0};
    return m_doc->getPdfVersion();
}

QList<Poppler::FontInfo> PdfDocument::fonts() const
{
    if (!m_doc)
        return QList<Poppler::FontInfo>();
    return m_doc->fonts();
}
