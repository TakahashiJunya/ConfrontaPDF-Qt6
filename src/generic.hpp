#ifndef GENERIC_HPP
#define GENERIC_HPP

#if defined(USE_QT6)
#include <poppler-qt6.h>
#else
#include <poppler-qt5.h>
#endif

#include <QMetaType>
#include <QPair>
#include <QPixmap>
#include <QSet>

class QColor;
class QMimeData;
class QRectF;

// ★ 新しいクラスを前方宣言
class PdfDocument;
class PdfPage;
class PdfTextBox;

// ★ TextBoxList は PdfTextBox の QList
using TextBoxList = QList<std::shared_ptr<PdfTextBox>>;


enum Debug { DebugOff, DebugShowTexts, DebugShowTextsAndYX };

const int POINTS_PER_INCH = 72;

typedef QSet<int> Ranges;
typedef QPair<Ranges, Ranges> RangesPair;

struct PagePair
{
    PagePair(int l=-1, int r=-1, bool v=false)
        : left(l), right(r), hasVisualDifference(v) {}

    bool isNull() { return left == -1 || right == -1; }

    int left;
    int right;
    bool hasVisualDifference;
};
Q_DECLARE_METATYPE(PagePair)

inline const QChar canonicalizedCharacter(const QChar &in)
{
    QChar out = in;
    const ushort c = in.unicode();
    switch (c) {
    case 0x93: out = QChar(0x201C); break;
    case 0x94: out = QChar(0x201D); break;
    case 0xAD:
    case 0x2D:
    case 0x2010:
    case 0x2011:
    case 0x2043: out = '-'; break;
    }
    return out;
}

void scaleRect(int dpi, QRectF *rect);
int pointValueForPixelOffset(const double dpi, int px);
int pixelOffsetForPointValue(const double dpi, int pt);
QRectF rectForMargins(const int width, const int height, const int top,
                      const int bottom, const int left, const int right);
Ranges unorderedRange(int end, int start=0);

QPixmap colorSwatch(const QColor &color);
QPixmap brushSwatch(const Qt::BrushStyle style, const QColor &color);
QPixmap penStyleSwatch(const Qt::PenStyle style, const QColor &color);

// ★ PdfPage を受け取り、PdfTextBox のリストを返す
const TextBoxList getTextBoxes(const PdfPage& page, const QRectF &rect = QRect());
const TextBoxList getTextBoxes(const PdfPage &page, const QRectF &rect, bool splitCharacters);

const QString strippedFilename(const QString &filename);
const QStringList droppedFilenames(const QMimeData *mimeData);
const QRectF resizeRect(const QRectF &pageRect, const QSize &pixmapSize);

#endif // GENERIC_HPP
