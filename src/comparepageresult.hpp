#ifndef COMPAREPAGERESULT_H
#define COMPAREPAGERESULT_H

#include <QImage>
#include <QRectF>
#include <QList>

class ComparePageResult
{
public:
    int leftPageIndex = -1;   // 0-based
    int rightPageIndex = -1;  // 0-based

    QImage leftImage;
    QImage rightImage;

    QList<QRectF> visualDiffRects;
    QList<QRectF> textDiffRects;
    QList<QRectF> mergedRects;

    bool hasVisualDiff = false;
    bool hasTextDiff = false;

    ComparePageResult() = default;
    double usedDpi = 0.0;
};

#endif // COMPAREPAGERESULT_H
