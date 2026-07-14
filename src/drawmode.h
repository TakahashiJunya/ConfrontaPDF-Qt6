#ifndef DRAWMODE_H
#define DRAWMODE_H

//---------------------------------------------
// 描画モード（GUI/CLI 共通）
//---------------------------------------------
enum class PdfDrawMode {
    PdfSideBySide,   // 並列表示
    PdfOverlay,      // 重ね合わせ表示
    PdfDiffOnly,         // 差分表示
    PdfNormal          // 並列表示差分なし
};

#endif // DRAWMODE_H
