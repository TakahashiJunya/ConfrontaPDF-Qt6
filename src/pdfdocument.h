// pdfdocument.h
#ifndef PDFDOCUMENT_H
#define PDFDOCUMENT_H

#pragma once
#include <memory>
#include <vector>
#include <poppler-qt6.h>
#include "PdfPage.h"

class PdfPage;

class PdfDocument
{
public:
    PdfDocument() = default;

    PdfDocument(std::unique_ptr<Poppler::Document> doc, int docId);

    PdfDocument(PdfDocument&&) noexcept = default;
    PdfDocument& operator=(PdfDocument&&) noexcept = default;

    PdfDocument(const PdfDocument&) = delete;
    PdfDocument& operator=(const PdfDocument&) = delete;

    int docId() const { return m_docId; }
    Poppler::Document* raw() const { return m_doc.get(); }

    //PdfPage page(int index);
    PdfPage page(int index) const;

    int pageCount() const;

    // ★ Poppler::Page を直接返す（毎回取り直す）
    std::unique_ptr<Poppler::Page> rawPage(int index) const;

    // RenderHint 設定
    void setRenderHint(Poppler::Document::RenderHint hint, bool on = true) const;
    QStringList infoKeys() const;
    QString info(const QString& key) const;
    QDateTime date(const QString& key) const;
    Poppler::Document::PdfVersion getPdfVersion() const;
    QList<Poppler::FontInfo> fonts() const;


private:
    int m_docId = -1;
    std::unique_ptr<Poppler::Document> m_doc;
    //std::vector<std::unique_ptr<PdfPage>> m_pages;
};

#endif // PDFDOCUMENT_H
