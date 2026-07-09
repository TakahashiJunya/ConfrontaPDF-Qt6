#ifndef SHOWMODE_H
#define SHOWMODE_H

//---------------------------------------------/
//  描画ブレンドモード
//---------------------------------------------/
enum class ShowMode {
    Highlighting,       // 0
    NotSrcXorDest,      // 1
    Difference,         // 2
    Exclusion,          // 3
    SrcXorDest          // 4
};
#endif // SHOWMODE_H
