#ifndef PDFTEXTBOX_H
#define PDFTEXTBOX_H

#pragma once
#include <memory>
#include <poppler-qt6.h>
#include <QString>
#include <QRectF>

// Poppler::TextBox のラッパー（docId と pageIndex を保持）
class PdfTextBox
{
public:
    // 通常のテキストボックス
    // Poppler 由来の TextBox
    PdfTextBox(std::unique_ptr<Poppler::TextBox> box,
               int docId,
               int pageIndex)
        : m_box(std::move(box)),
        m_docId(docId),
        m_pageIndex(pageIndex)
    {
        if (m_box) {
            m_text = m_box->text();
            m_bbox = m_box->boundingBox();
        }
    }

    // 空のテキストボックス（null）
    PdfTextBox(std::nullptr_t,
               int docId,
               int pageIndex)
        : m_box(nullptr),
        m_docId(docId),
        m_pageIndex(pageIndex)
    {}

    // ムーブコンストラクタ
    PdfTextBox(PdfTextBox&& other) noexcept
        : m_box(std::move(other.m_box))
        , m_docId(other.m_docId)
        , m_pageIndex(other.m_pageIndex)
    {
        other.m_docId = -1;
        other.m_pageIndex = -1;
    }

    // ムーブ代入
    PdfTextBox& operator=(PdfTextBox&& other) noexcept
    {
        if (this != &other) {
            m_box = std::move(other.m_box);
            m_docId = other.m_docId;
            m_pageIndex = other.m_pageIndex;

            other.m_docId = -1;
            other.m_pageIndex = -1;
        }
        return *this;
    }
    // Characters モード用（手動生成）
    PdfTextBox(const QString& text,
               const QRectF& bbox,
               int docId,
               int pageIndex)
        : m_box(nullptr),
        m_docId(docId),
        m_pageIndex(pageIndex),
        m_text(text),
        m_bbox(bbox)
    {
    }


    // 既存コード移行用（後で raw() に統一可能）
    Poppler::TextBox* operator->() const { return m_box.get(); }

    Poppler::TextBox* raw() const { return m_box.get(); }

    bool isNull() const { return m_box == nullptr; }

    int docId() const { return m_docId; }
    int pageIndex() const { return m_pageIndex; }

    QString text() const {
        return m_text;
    }

    QRectF boundingBox() const {
        return m_bbox;
    }

    QRectF charBoundingBox(int index) const {
        return m_box ? m_box->charBoundingBox(index) : QRectF();
    }


private:
    std::unique_ptr<Poppler::TextBox> m_box;  // Poppler 由来なら非 null
    QString m_text;                           // Characters モード用
    QRectF m_bbox;                            // Characters モード用
    int m_docId;
    int m_pageIndex;
};

#endif // PDFTEXTBOX_H
