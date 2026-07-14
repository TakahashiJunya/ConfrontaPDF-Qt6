#ifndef COMPAREMODE_H
#define COMPAREMODE_H

#include <QDebug>
//---------------------------------------------/
//比較モード
//---------------------------------------------/
enum class CompareMode {
    // GUI（MainWindow）用の高速比較モード
    CompareFastVisual,
    CompareFastText,

    // CLI（BatchCompare）用の厳密比較モード
    CompareVisual,
    CompareCharacters,
    CompareWords

};


inline QDebug operator<<(QDebug dbg, CompareMode mode)
{
    switch (mode) {
    case CompareMode::CompareFastVisual:
        dbg << "CompareFastVisual";
        break;
    case CompareMode::CompareFastText:
        dbg << "CompareFastVisual";
        break;
    case CompareMode::CompareVisual:
        dbg << "CompareVisual";
        break;
    case CompareMode::CompareCharacters:
        dbg << "CompareCharacters";
        break;
    case CompareMode::CompareWords:
        dbg << "CompareWords";
        break;
    }
    return dbg;
}

#endif // COMPAREMODE_H
