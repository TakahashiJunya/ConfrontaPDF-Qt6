#include "pure_diff_text.h"
#include <QtMath>
#include <algorithm>
#include <QSet>


// -------------------------------------------------------------
// 基本構造体は pure_diff_text.h 側で宣言されている前提
// struct TextBox { QRectF bbox; QString text; };
// struct TextLine { QRectF bbox; QList<TextBox> boxes; };
// struct TextDiff { QRectF boundingBox; QString text; };
// -------------------------------------------------------------

// -------------------------------------------------------------
// 1. 行クラスタリング（TextBox → TextLine）
// -------------------------------------------------------------

static bool isSameLine(const TextBox& a, const TextBox& b)
{
    const QRectF& ra = a.bbox;
    const QRectF& rb = b.bbox;

    double dyTop = std::abs(ra.top() - rb.top());

    // 1. 絶対差（帳票・表形式 PDF に強い）
    //    給与明細・請求書・帳票は 1〜3px のズレが普通
    if (dyTop <= 3.0)
        return true;

    // 2. 相対差（文章 PDF に強い）
    //    行の高さが違っても、40% 以内なら同じ行
    double h = std::min(ra.height(), rb.height());
    if (dyTop <= h * 0.45)
        return true;

    // 3. 下端の差（フォントが違う PDF に強い）
    double dyBottom = std::abs(ra.bottom() - rb.bottom());
    if (dyBottom <= h * 0.45)
        return true;

    return false;
}
// bbox の y を補正する（行基準化）
void normalizeTextBoxLines(QList<TextBox>& boxes)
{
    if (boxes.isEmpty())
        return;

    // y でソート
    std::sort(boxes.begin(), boxes.end(),
              [](const TextBox& a, const TextBox& b) {
                  return a.bbox.top() < b.bbox.top();
              });

    double currentY = boxes.first().bbox.top();
    const double threshold = 6.0; // ★明細は 5〜7px 揺れる

    for (TextBox& tb : boxes) {
        double dy = std::abs(tb.bbox.top() - currentY);

        if (dy <= threshold) {
            // 同じ行 → top/bottom 両方揃える（★重要）
            double h = tb.bbox.height();
            tb.bbox.setTop(currentY);
            tb.bbox.setBottom(currentY + h);
        } else {
            // 新しい行
            currentY = tb.bbox.top();
        }
    }
}



QList<TextLine> clusterTextLines(const QList<TextBox>& boxes)
{
    QList<TextLine> lines;
    if (boxes.isEmpty())
        return lines;

    // 1. y（top）でソート
    QList<TextBox> sorted = boxes;
    std::sort(sorted.begin(), sorted.end(),
              [](const TextBox& a, const TextBox& b) {
                  if (a.bbox.top() == b.bbox.top())
                      return a.bbox.left() < b.bbox.left();
                  return a.bbox.top() < b.bbox.top();
              });

    // 2. 上から順に行を作る
    TextLine current;
    current.boxes.append(sorted.first());
    current.bbox = sorted.first().bbox;

    for (int i = 1; i < sorted.size(); ++i) {
        const TextBox& tb = sorted[i];
        const TextBox& last = current.boxes.last();

        if (isSameLine(last, tb)) {
            // 同じ行に追加
            current.boxes.append(tb);
            current.bbox = current.bbox.united(tb.bbox);
        } else {
            // 新しい行として確定
            // 行内を x でソート
            std::sort(current.boxes.begin(), current.boxes.end(),
                      [](const TextBox& a, const TextBox& b) {
                          return a.bbox.left() < b.bbox.left();
                      });
            lines.append(current);

            // 新しい行を開始
            current.boxes.clear();
            current.boxes.append(tb);
            current.bbox = tb.bbox;
        }
    }

    // 最後の行を追加
    std::sort(current.boxes.begin(), current.boxes.end(),
              [](const TextBox& a, const TextBox& b) {
                  return a.bbox.left() < b.bbox.left();
              });
    lines.append(current);

    return lines;
}


// -------------------------------------------------------------
// 2. 行ハッシュ（FastText / strictText 共通）
// -------------------------------------------------------------

uint64_t hashLine(const TextLine& line)
{
    QString concat;
    concat.reserve(line.boxes.size() * 8);
    for (const TextBox& b : line.boxes)
        concat += b.text;
    return qHash(concat);
}

// -------------------------------------------------------------
// 3. FastText 用：行単位の高速差分
// -------------------------------------------------------------

QList<TextDiff> computeTextDiffFast(const QList<TextBox>& t1,
                                    const QList<TextBox>& t2)
{
    QList<TextDiff> result;

    QList<TextLine> lines1 = clusterTextLines(t1);
    QList<TextLine> lines2 = clusterTextLines(t2);

    const int n = lines1.size();
    const int m = lines2.size();
    const int maxLines = std::max(n, m);

    for (int i = 0; i < maxLines; ++i) {
        const TextLine* l1 = (i < n ? &lines1[i] : nullptr);
        const TextLine* l2 = (i < m ? &lines2[i] : nullptr);

        if (!l1 || !l2) {
            const TextLine* diff = l1 ? l1 : l2;
            TextDiff d;
            d.boundingBox = diff->bbox;
            result.append(d);
            continue;
        }

        if (hashLine(*l1) != hashLine(*l2)) {
            TextDiff d;
            d.boundingBox = l1->bbox.united(l2->bbox);
            result.append(d);
        }
    }

    return result;
}

// -------------------------------------------------------------
// 4. strictText 用：Characters / Words LCS 前処理
// -------------------------------------------------------------

bool hasCommonCharacters(const QString& a, const QString& b)
{
    QSet<QChar> setA;
    for (QChar c : a)
        setA.insert(c);

    for (QChar c : b)
        if (setA.contains(c))
            return true;

    return false;
}

bool hasCommonWords(const QStringList& a, const QStringList& b)
{
    QSet<QString> setA(a.begin(), a.end());
    for (const QString& w : b)
        if (setA.contains(w))
            return true;
    return false;
}
/*
QString strictTextFromLine(const TextLine& line)
{
    QString out;
    for (const TextBox& b : line.boxes)
        for (QChar ch : b.text)
            out += ch;   // 1文字ずつ追加
    return out;
}*/

QStringList strictWordsFromLine(const TextLine& line)
{
    QStringList out;
    for (const TextBox& b : line.boxes)
        out.append(b.text);
    return out;
}

// -------------------------------------------------------------
// 5. Hirschberg LCS（Characters）
// -------------------------------------------------------------

static QVector<int> lcsLengthForward(const QString& a, const QString& b)
{
    const int n = a.size();
    const int m = b.size();

    QVector<int> prev(m + 1), curr(m + 1);

    for (int i = 1; i <= n; ++i) {
        curr[0] = 0;
        for (int j = 1; j <= m; ++j) {
            if (a[i - 1] == b[j - 1])
                curr[j] = prev[j - 1] + 1;
            else
                curr[j] = qMax(prev[j], curr[j - 1]);
        }
        prev.swap(curr);
    }
    return prev;
}

static QVector<int> lcsLengthBackward(const QString& a, const QString& b)
{
    const int n = a.size();
    const int m = b.size();

    QVector<int> prev(m + 1), curr(m + 1);

    for (int i = n - 1; i >= 0; --i) {
        curr[m] = 0;
        for (int j = m - 1; j >= 0; --j) {
            if (a[i] == b[j])
                curr[j] = prev[j + 1] + 1;
            else
                curr[j] = qMax(prev[j], curr[j + 1]);
        }
        prev.swap(curr);
    }
    return prev;
}

static void hirschbergCharsRec(const QString& a, const QString& b,
                               int a0, int a1, int b0, int b1,
                               QList<int>& out)
{
    const int n = a1 - a0;
    const int m = b1 - b0;

    if (n == 0 || m == 0)
        return;

    if (n == 1) {
        for (int j = b0; j < b1; ++j) {
            if (a[a0] == b[j]) {
                out.append(a0);
                break;
            }
        }
        return;
    }

    const int mid = a0 + n / 2;

    QString aLeft  = a.mid(a0, mid - a0);
    QString aRight = a.mid(mid, a1 - mid);
    QString bSub   = b.mid(b0, b1 - b0);

    QVector<int> L1 = lcsLengthForward(aLeft, bSub);
    QVector<int> L2 = lcsLengthBackward(aRight, bSub);

    int split = 0;
    int best  = -1;
    for (int j = 0; j <= b1 - b0; ++j) {
        int val = L1[j] + L2[j];
        if (val > best) {
            best = val;
            split = j;
        }
    }

    hirschbergCharsRec(a, b, a0, mid, b0, b0 + split, out);
    hirschbergCharsRec(a, b, mid, a1, b0 + split, b1, out);
}

QList<int> hirschbergLcsCharacters(const QString& s1, const QString& s2)
{
    QList<int> indices;
    hirschbergCharsRec(s1, s2, 0, s1.size(), 0, s2.size(), indices);
    std::sort(indices.begin(), indices.end());
    return indices;
}

// -------------------------------------------------------------
// 6. Hirschberg LCS（Words）
// -------------------------------------------------------------

static QVector<int> lcsLengthForwardWords(const QStringList& a, const QStringList& b)
{
    const int n = a.size();
    const int m = b.size();

    QVector<int> prev(m + 1), curr(m + 1);

    for (int i = 1; i <= n; ++i) {
        curr[0] = 0;
        for (int j = 1; j <= m; ++j) {
            if (a[i - 1] == b[j - 1])
                curr[j] = prev[j - 1] + 1;
            else
                curr[j] = qMax(prev[j], curr[j - 1]);
        }
        prev.swap(curr);
    }
    return prev;
}

static QVector<int> lcsLengthBackwardWords(const QStringList& a, const QStringList& b)
{
    const int n = a.size();
    const int m = b.size();

    QVector<int> prev(m + 1), curr(m + 1);

    for (int i = n - 1; i >= 0; --i) {
        curr[m] = 0;
        for (int j = m - 1; j >= 0; --j) {
            if (a[i] == b[j])
                curr[j] = prev[j + 1] + 1;
            else
                curr[j] = qMax(prev[j], curr[j + 1]);
        }
        prev.swap(curr);
    }
    return prev;
}

static void hirschbergWordsRec(const QStringList& a, const QStringList& b,
                               int a0, int a1, int b0, int b1,
                               QList<int>& out)
{
    const int n = a1 - a0;
    const int m = b1 - b0;

    if (n == 0 || m == 0)
        return;

    if (n == 1) {
        for (int j = b0; j < b1; ++j) {
            if (a[a0] == b[j]) {
                out.append(a0);
                break;
            }
        }
        return;
    }

    const int mid = a0 + n / 2;

    QStringList aLeft  = a.mid(a0, mid - a0);
    QStringList aRight = a.mid(mid, a1 - mid);
    QStringList bSub   = b.mid(b0, b1 - b0);

    QVector<int> L1 = lcsLengthForwardWords(aLeft, bSub);
    QVector<int> L2 = lcsLengthBackwardWords(aRight, bSub);

    int split = 0;
    int best  = -1;
    for (int j = 0; j <= b1 - b0; ++j) {
        int val = L1[j] + L2[j];
        if (val > best) {
            best = val;
            split = j;
        }
    }

    hirschbergWordsRec(a, b, a0, mid, b0, b0 + split, out);
    hirschbergWordsRec(a, b, mid, a1, b0 + split, b1, out);
}

QList<int> hirschbergLcsWords(const QStringList& w1, const QStringList& w2)
{
    QList<int> indices;
    hirschbergWordsRec(w1, w2, 0, w1.size(), 0, w2.size(), indices);
    std::sort(indices.begin(), indices.end());
    return indices;
}

// -------------------------------------------------------------
// 7. strictText 用：差分 index を返すラッパ
// -------------------------------------------------------------

QList<int> computeLcsDiffCharacters(const QString& s1, const QString& s2)
{
    QList<int> diff;

    if (!hasCommonCharacters(s1, s2)) {
        for (int i = 0; i < s1.size(); ++i)
            diff.append(i);
        return diff;
    }

    QList<int> lcs = hirschbergLcsCharacters(s1, s2);
    QSet<int> lcsSet(lcs.begin(), lcs.end());

    for (int i = 0; i < s1.size(); ++i)
        if (!lcsSet.contains(i))
            diff.append(i);

    return diff;
}

QList<int> computeLcsDiffWords(const QStringList& w1, const QStringList& w2)
{
    QList<int> diff;

    if (!hasCommonWords(w1, w2)) {
        for (int i = 0; i < w1.size(); ++i)
            diff.append(i);
        return diff;
    }

    QList<int> lcs = hirschbergLcsWords(w1, w2);
    QSet<int> lcsSet(lcs.begin(), lcs.end());

    for (int i = 0; i < w1.size(); ++i)
        if (!lcsSet.contains(i))
            diff.append(i);

    return diff;
}



