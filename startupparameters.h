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


#ifndef STARTUPPARAMETERS_H
#define STARTUPPARAMETERS_H

#include <QString>
#include "drawmode.h"
#include "comparemode.h"
#include "showmode.h"
#include "generic.hpp"

class Status ;

//---------------------------------------------
// 返却形式
//---------------------------------------------
enum EReturnType {
    ReturnOnlyCode,
    ReturnCodeAndDescritpion
};


class StartupParameters
{
    QDateTime _startTime;
    int _pages;
    QList<int> _page1_index;
    QList<int> _page2_index;
    QString _pagesRange1;
    QString _pagesRange2;
    bool _isBatch;
    EReturnType _returnType;
    bool _enablePDFDiff;
    bool _pdfDiffAllPages ;
    QString _pdfDiffFilePath;
    QString _file1;
    QString _file2;
    CompareMode _comparisonMode = CompareMode::CompareVisual;
    QString _xmlResultFile;
    bool _useXmlResult;
    QString _key;
    QString _settingsFile;
    bool _compareFonts;
    PdfDrawMode m_pdfMode = PdfDrawMode::PdfSideBySide;
    ShowMode m_showMode = ShowMode::Highlighting;
    QString m_outputFile;


public:
    StartupParameters();
    ~StartupParameters();

    static const QString BatchExtended ;
    static const QString Batch;

    bool parseArgument(const QString &arg, Status *status);
    bool validate(Status *status);

    const static int AllPages = -1 ;


    EReturnType returnType() const;
    void setReturnType(const EReturnType &returnType);
    bool isBatch() const;
    void setIsBatch(bool isBatch);
    QString file1() const;
    void setFile1(const QString &file1);
    QString file2() const;
    void setFile2(const QString &file2);

    int pages() const;
    void setPages(int pages);
    QList<int> page1_index() const;
    void setPage1_index(QList<int> page1_index);
    QList<int> page2_index() const;
    void setPage2_index(QList<int> page2_index);
    QString pagesRange1() const;
    QString pagesRange2() const;
    bool enablePDFDiff() const;
    void setEnablePDFDiff(bool enablePDFDiff);
    QString pdfDiffFilePath() const;
    void setPdfDiffFilePath(const QString &pdfDiffFilePath);
    CompareMode comparisonMode() const;
    void setComparisonMode(const CompareMode &comparisonMode);
    bool useXMLResultFile() const;
    QString XMLResultFilePath() const;
    QString key() const;
    QDateTime startTime() const;
    void setStartTime(const QDateTime &startTime);
    QString settingsFile() const;
    void setSettingsFile(const QString &settingsFile);
    bool isCompareFonts();
    PdfDrawMode pdfDrawMode() const { return m_pdfMode; }
    void setPdfDrawMode(PdfDrawMode mode) { m_pdfMode = mode; }
    ShowMode showMode() const { return m_showMode; }
    void setShowMode(ShowMode showmode) { m_showMode = showmode; }
    void setOutputFile(const QString &file) { m_outputFile = file; }
    QString outputFile() const { return m_outputFile; }
    QList<int> parsePageRangeString(const QString& range,
                                    int totalPages,
                                    bool* okOut = nullptr) const;
    int drawMode = 0;          // SideBySide / DiffOnly / Overlay
    int showModeValue = 0;     // Difference / Exclusion / XOR / Highlighting
    int zoom = 100;

    bool marginsEnabled = false;
    int topMargin = 0;
    int bottomMargin = 0;
    int leftMargin = 0;
    int rightMargin = 0;

    bool zoningEnabled = false;
    int columns = 1;
    int toleranceR = 8;
    int toleranceY = 10;
    bool showZones = false;

    bool highlightEnabled = true;
};

#endif // STARTUPPARAMETERS_H
