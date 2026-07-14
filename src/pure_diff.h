#ifndef PURE_DIFF_H
#define PURE_DIFF_H

#pragma once
#include <QImage>
#include <QRect>
#include <QList>
#include <QSize>

/**
 * @brief 2つの画像の高速ピクセル差分を抽出する純粋関数
 *
 * img1 と img2 のピクセルを走査し、異なる行を 1px 高の QRect として返す。
 * CompareEngine に依存しない純粋関数。
 */
QList<QRect> computeVisualDiffRectsFast(const QImage &img1,
                                        const QImage &img2);




#endif // PURE_DIFF_H
