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

#include "startupparameters.h"
#include "utils.h"
#include "comparemode.h"
#include "status.h"
#include <QRegularExpression>

StartupParameters::StartupParameters()
{
    _startTime = QDateTime::currentDateTime();
    _pages = AllPages ;
    _pagesRange1 = "1" ;
    _pagesRange2 = "1" ;
    _isBatch = false ;
    _returnType = ReturnOnlyCode ;
    _enablePDFDiff = false ;
    _pdfDiffAllPages = false ;
    _useXmlResult = false;
    _compareFonts = false;

}

StartupParameters::~StartupParameters()
{
}

const QString StartupParameters::BatchExtended = "--batch" ;
const QString StartupParameters::Batch = "-b" ;
static const QString OutType = "--outType=" ;
static const QString Pages = "--pages=" ;
static const QString StartPage1 = "--pages1=";
static const QString StartPage2 = "--pages2=";
static const QString PDFDiffPath = "--pdfdiff=";
static const QString XMLResultFile = "--xmlResult=";
static const QString Key = "--key=";
static const QString SettingsFile = "--settings=";
static const QString CompareFonts = "--compareFonts";
static const QString DrawMode = "--mode=";
static const QString CompareFastVisualArg = "--fastVisual";
static const QString CompareFastTextlArg = "--fastText";
static const QString CompareVisualArg = "--visual";
static const QString CompareCharactersArg = "--characters";
static const QString CompareWordsArg = "--words";

bool StartupParameters::parseArgument(const QString &arg, Status *status)
{
    bool error = false ;
    if( ( arg == BatchExtended) || (arg == Batch) ) {
        _isBatch = true ;
    } else if( arg.startsWith(OutType)) {
        _returnType = Utils::validateReturnType(arg.mid(OutType.length()), _returnType, &error);
        status->setParamError(error, OutType);
    } else if( arg.startsWith(Pages)) {
        _pages = Utils::validateInt(arg.mid(Pages.length()), _pages, &error );
        if( _pages < -1 ) {
            error = true ;
        }
        status->setParamError(error, Pages);
    } else if( arg.startsWith(StartPage1)) {
        _pagesRange1 = arg.mid(QString("--pages1=").length());

        status->setParamError(error, StartPage1);
    } else if( arg.startsWith(StartPage2)) {
        _pagesRange2 = arg.mid(QString("--pages2=").length());

        status->setParamError(error, StartPage2);
    } else if( arg.startsWith(PDFDiffPath)) {
        _pdfDiffFilePath = arg.mid(PDFDiffPath.length());
        if(!_pdfDiffFilePath.isEmpty() ) {
            _enablePDFDiff = true ;
        } else {
          error = true ;
        }
        status->setParamError(error, PDFDiffPath);
    } else if( arg.startsWith(XMLResultFile)) {
        _xmlResultFile = arg.mid(XMLResultFile.length());
        if(!_xmlResultFile.isEmpty() ) {
            _useXmlResult = true ;
        } else {
            error = true ;
        }
        status->setParamError(error, XMLResultFile);
    } else if( arg.startsWith(Key)) {
        _key = arg.mid(Key.length());
    } else if( arg.startsWith(SettingsFile)) {
        _settingsFile = arg.mid(SettingsFile.length());
        if(_settingsFile.isEmpty() ) {
            error = true ;
        }
        status->setParamError(error, SettingsFile);
    } else if( arg.startsWith(CompareFonts)) {
        _compareFonts = true;
    } else if (arg == CompareFastVisualArg || arg == "-f") {
        _comparisonMode = CompareMode::CompareFastVisual;
    } else if (arg == CompareFastTextlArg || arg == "-t") {
        _comparisonMode = CompareMode::CompareFastText;
    } else if (arg == CompareVisualArg || arg == "-v") {
        _comparisonMode = CompareMode::CompareVisual;
    } else if (arg == CompareCharactersArg || arg == "-c") {
        _comparisonMode = CompareMode::CompareCharacters;
    } else if (arg == CompareWordsArg || arg == "-w") {
        _comparisonMode = CompareMode::CompareWords;
    } else if (arg.startsWith(DrawMode)) {
        QString mode = arg.mid(DrawMode.length()).toLower();

        if (mode == "overlay") {
            m_pdfMode = PdfDrawMode::PdfOverlay;
        }
        else if (mode == "diff") {
            m_pdfMode = PdfDrawMode::PdfDiffOnly;
        }
        else if (mode == "side" || mode == "side-by-side") {
            m_pdfMode = PdfDrawMode::PdfSideBySide;
        }
        else {
            error = true;
        }

        status->setParamError(error, DrawMode);

    } else {
        return false;
    }
    return true ;
}


bool StartupParameters::validate(Status *status)
{
    qDebug() << "[PARAM] validate() called";
    if( _isBatch ) {
        if( _file1.isEmpty() ) {
            status->setParamError(true, QObject::tr("file 1 missing"));
            return false;
        }
        if( _file2.isEmpty() ) {
            status->setParamError(true, QObject::tr("file 2 missing"));
            return false;
        }
        if( _file2 == _file1 ) {
            status->setStatusWithDescription(ErrorSameFile, QObject::tr("file: '%1'").arg(_file1));
            return false;
        }
    }
    return true;
}

QList<int> StartupParameters::parsePageRangeString(
    const QString& range,
    int totalPages,
    bool* okOut) const
{
    QList<int> pages;
    bool ok = true;

    QString s = range;
    s = s.replace(QRegularExpression("\\s+"), "");
    QStringList list = s.split(",");

    for (const QString& token : list) {

        int hyphen = token.indexOf("-");
        bool ok1, ok2;

        if (hyphen > -1) {
            int p1 = token.left(hyphen).toInt(&ok1);
            int p2 = token.mid(hyphen + 1).toInt(&ok2);

            if (!ok1 || !ok2 || p1 < 1 || p2 < p1) {
                ok = false;
                break;
            }

            for (int p = p1; p <= p2; ++p) {
                if (p > totalPages) break;
                pages.append(p - 1);
            }
        }
        else {
            int p = token.toInt(&ok1);
            if (!ok1 || p < 1 || p > totalPages) {
                ok = false;
                break;
            }
            pages.append(p - 1);
        }
    }

    if (okOut)
        *okOut = ok;

    return pages;
}


EReturnType StartupParameters::returnType() const
{
    return _returnType;
}

void StartupParameters::setReturnType(const EReturnType &returnType)
{
    _returnType = returnType;
}

bool StartupParameters::isBatch() const
{
    return _isBatch;
}

void StartupParameters::setIsBatch(bool isBatch)
{
    _isBatch = isBatch;
}

QString StartupParameters::file1() const
{
    return _file1;
}

void StartupParameters::setFile1(const QString &file1)
{
    _file1 = file1;
}

QString StartupParameters::file2() const
{
    return _file2;
}

void StartupParameters::setFile2(const QString &file2)
{
    _file2 = file2;
}

int StartupParameters::pages() const
{
    return _pages;
}

void StartupParameters::setPages(int pages)
{
    _pages = pages;
}

QList<int> StartupParameters::page1_index() const
{
    return _page1_index;
}

void StartupParameters::setPage1_index(QList<int> page1_index)
{
    _page1_index = page1_index;
}

QList<int> StartupParameters::page2_index() const
{
    return _page2_index;
}

void StartupParameters::setPage2_index(QList<int> page2_index)
{
    _page2_index = page2_index;
}

QString StartupParameters::pagesRange1() const
{
    return _pagesRange1;
}

QString StartupParameters::pagesRange2() const
{
    return _pagesRange2;
}

bool StartupParameters::enablePDFDiff() const
{
    return _enablePDFDiff;
}

void StartupParameters::setEnablePDFDiff(bool enablePDFDiff)
{
    _enablePDFDiff = enablePDFDiff;
}

QString StartupParameters::pdfDiffFilePath() const
{
    return _pdfDiffFilePath;
}

void StartupParameters::setPdfDiffFilePath(const QString &pdfDiffFilePath)
{
    _pdfDiffFilePath = pdfDiffFilePath;
}

CompareMode StartupParameters::comparisonMode() const
{
    return _comparisonMode;
}

void StartupParameters::setComparisonMode(const CompareMode &comparisonMode)
{
    _comparisonMode = comparisonMode;
}

bool StartupParameters::useXMLResultFile() const
{
    return _useXmlResult;
}

QString StartupParameters::XMLResultFilePath() const
{
    return _xmlResultFile;
}

QString StartupParameters::key() const
{
    return _key;
}

QDateTime StartupParameters::startTime() const
{
    return _startTime;
}

void StartupParameters::setStartTime(const QDateTime &startTime)
{
    _startTime = startTime;
}

QString StartupParameters::settingsFile() const
{
    return _settingsFile;
}

void StartupParameters::setSettingsFile(const QString &settingsFile)
{
    _settingsFile = settingsFile;
}

bool StartupParameters::isCompareFonts()
{
    return _compareFonts ;
}
