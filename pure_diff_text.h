#ifndef PURE_DIFF_TEXT_H
#define PURE_DIFF_TEXT_H
#pragma once
#include <QList>
#include <QPair>
#include <QSet>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QRectF>
#include <stdint.h>

// -------------------------------------------------------------
// 基本構造体
// -------------------------------------------------------------

struct TextBox
{
    QRectF bbox;
    QString text;
};

struct TextLine
{
    QRectF bbox;
    QList<TextBox> boxes;
};

struct TextDiff
{
    QRectF boundingBox;
    QString text; // FastText では未使用
};

// -------------------------------------------------------------
// 行クラスタリング（TextBox → TextLine）
// -------------------------------------------------------------
QList<TextLine> clusterTextLines(const QList<TextBox>& boxes);

void normalizeTextBoxLines(QList<TextBox>& boxes);

// -------------------------------------------------------------
// 行ハッシュ（FastText / strictText 共通）
// -------------------------------------------------------------
uint64_t hashLine(const TextLine& line);

// -------------------------------------------------------------
// FastText（高速テキスト差分）
// -------------------------------------------------------------
QList<TextDiff> computeTextDiffFast(const QList<TextBox>& t1,
                                    const QList<TextBox>& t2);

// -------------------------------------------------------------
// strictText（Characters / Words）用の前処理
// -------------------------------------------------------------
QString strictTextFromLine(const TextLine& line);
QStringList strictWordsFromLine(const TextLine& line);

// -------------------------------------------------------------
// strictText（Characters / Words）用 LCS 差分
// -------------------------------------------------------------
QList<int> computeLcsDiffCharacters(const QString& s1,
                                    const QString& s2);

QList<int> computeLcsDiffWords(const QStringList& w1,
                               const QStringList& w2);

// -------------------------------------------------------------
// Hirschberg LCS（内部実装だが CompareEngine からも使えるよう公開）
// -------------------------------------------------------------
QList<int> hirschbergLcsCharacters(const QString& s1,
                                   const QString& s2);

QList<int> hirschbergLcsWords(const QStringList& w1,
                              const QStringList& w2);


// -------------------------------------------------------------
//  strictText 用：Characters / Words LCS 前処理
// -------------------------------------------------------------

bool hasCommonWords(const QStringList& a, const QStringList& b);
bool hasCommonCharacters(const QString& a, const QString& b);

#endif PURE_DIFF_TEXT_H
