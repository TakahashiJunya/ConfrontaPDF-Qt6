/*
    Copyright © 2026 Junya Takahashi. All rights reserved.
    This program or module is free software: you can redistribute it
    and/or modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, either version 2 of
    the License, or (at your option) any later version. This program is
    distributed in the hope that it will be useful, but WITHOUT ANY
    WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
    for more details.
*/


#ifndef COMPARERESULTS_H
#define COMPARERESULTS_H

#include "generic.hpp"
#include "comparepageresult.hpp"

class CompareResults
{

public:

    CompareResults();
    CompareResults(const CompareResults &other);
    ~CompareResults();
    int total() const;
    void setTotal(int total);
    int count() const;
    void incCount();
    // ---------------------------------------------------------
    // 差分ページ一覧（GUI の ComboBox 用）
    // ---------------------------------------------------------
    QList<PagePair> &differences();
    const QList<PagePair>& differences() const { return _differences; }

    // ---------------------------------------------------------
    // ページごとの詳細結果
    // ---------------------------------------------------------
    QList<ComparePageResult> pages;

private:
    int _total;                   // 比較したページ数
    int _count;                   // 差分があったページ数
    QList<PagePair> _differences; // 差分ページ一覧
};

#endif // COMPARERESULTS_H
