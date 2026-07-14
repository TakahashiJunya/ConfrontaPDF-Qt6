#ifndef DIFFERENCETYPE_H
#define DIFFERENCETYPE_H

// PDF 比較結果の種類を表す列挙型。
// CompareEngine と GUI（MainWindow）の両方で共通利用する。
enum class DifferenceType {
    NoDifference,        // 差分なし
    TextualDifference,   // テキスト差分あり
    VisualDifference,     // 視覚差分あり
    BothDifference       // テキスト,視覚両方差分あり
};

#endif // DIFFERENCETYPE_H
