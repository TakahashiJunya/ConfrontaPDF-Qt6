/*
    Copyright © 2008-13 Qtrac Ltd. All rights reserved.
    This program or module is free software: you can redistribute it
    and/or modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, either version 2 of
    the License, or (at your option) any later version. This program is
    distributed in the hope that it will be useful, but WITHOUT ANY
    WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
    for more details.
*/
#include <QtWidgets/QStyleFactory>
#include "mainwindow.hpp"
#include <QApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTextStream>
#include <QTranslator>
#include "aboutform.hpp"
#include "commandlinemanager.h"
#include <QPalette>
#include <QDir>
#include <QStandardPaths>
#include <QDirIterator>
#include <QProcessEnvironment>

class CliNotifier : public CompareNotifier {
public:
    void writeError(const QString &text) override {
        qWarning() << text;
    }
    void writeLine(const QString &text) override {
        qDebug() << text;
    }
    void setOverrideCursor() override {}
    void setRestoreCursor() override {}
    void processEvents() override {}
    void setStatusLabel(const QString &text) override {
        qDebug() << text;
    }
    void messageBox(const QString &text) override {
        qWarning() << text;
    }
};
/*
static QString preparePopplerData()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                   + "/poppler_data";

    QDir().mkpath(base + "/cidToUnicode");
    QDir().mkpath(base + "/cMap");
    QDir().mkpath(base + "/nameToUnicode");
    QDir().mkpath(base + "/unicodeMap");

    auto extractDir = [&](const QString &prefix, const QString &target){
        QDirIterator it(prefix, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QString resPath = it.next();
            if (QFileInfo(resPath).isFile()) {
                QString rel = resPath.mid(prefix.length());
                QString outPath = target + rel;
                QDir().mkpath(QFileInfo(outPath).absolutePath());
                QFile::remove(outPath);
                QFile::copy(resPath, outPath);
            }
        }
    };

    extractDir(":/poppler/cidToUnicode", base + "/cidToUnicode");
    extractDir(":/poppler/cMap", base + "/cMap");
    extractDir(":/poppler/nameToUnicode", base + "/nameToUnicode");
    extractDir(":/poppler/unicodeMap", base + "/unicodeMap");

    return base;
}
*/

int main(int argc, char *argv[])
{

    QApplication app(argc, argv);
    StartupParameters startupParameters;

    // fontconfig のデバッグログを有効化
    qputenv("FONTCONFIG_PATH",  QCoreApplication::applicationDirPath().toUtf8());

    qputenv("FONTCONFIG_FILE",  "fonts.conf");
    qputenv("FC_DEBUG", "4");
    qDebug() << "=== Fontconfig Environment Variables ===";
    qDebug() << "FONTCONFIG_PATH =" << qgetenv("FONTCONFIG_PATH");
    qDebug() << "FONTCONFIG_FILE =" << qgetenv("FONTCONFIG_FILE");
    qDebug() << "XDG_DATA_HOME   =" << qgetenv("XDG_DATA_HOME");
    qDebug() << "XDG_DATA_DIRS   =" << qgetenv("XDG_DATA_DIRS");
    qDebug() << "FC_DEBUG        =" << qgetenv("FC_DEBUG");
    qDebug() << "========================================";

    QFont::insertSubstitution("Helvetica", "Meiryo");
    QFont::insertSubstitution("Arial", "Meiryo");
    QFont::insertSubstitution("Times", "Meiryo");
    QFont::insertSubstitution("Courier", "Meiryo");
    QFont::insertSubstitution("Sans", "Meiryo");
    QFont::insertSubstitution("Serif", "Meiryo");
    QFont::insertSubstitution("Monospace", "Meiryo");



    //qputenv("POPPLER_DATADIR", "C:/PC処理/PC_共通PG/confrontapdf-Qt6-msvc/poppler_data");
    qputenv("POPPLER_DATA", QCoreApplication::applicationDirPath().toUtf8() + "/share/poppler");
    qputenv("POPPLER_DATADIR", QCoreApplication::applicationDirPath().toUtf8() + "/share/poppler");
    qDebug() << "POPPLER_DATA =" << qgetenv("POPPLER_DATA");
    qDebug() << "POPPLER_DATADIR =" << qgetenv("POPPLER_DATADIR");
    qputenv("POPPLER_DEBUG", "yes");

    QApplication::setStyle(QStyleFactory::create("Fusion"));


    QPalette darkPalette;
    QColor windowColor(60, 60, 60);
    QColor baseColor(45, 45, 45);
    QColor buttonColor(70, 70, 70);
    QColor highlightColor(0, 120, 215);

    darkPalette.setColor(QPalette::Window, windowColor);
    darkPalette.setColor(QPalette::WindowText, Qt::white);
    darkPalette.setColor(QPalette::Base, baseColor);
    darkPalette.setColor(QPalette::AlternateBase, windowColor);
    darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
    darkPalette.setColor(QPalette::ToolTipText, Qt::white);
    darkPalette.setColor(QPalette::Text, Qt::white);
    darkPalette.setColor(QPalette::Button, buttonColor);
    darkPalette.setColor(QPalette::ButtonText, Qt::white);
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, highlightColor);
    darkPalette.setColor(QPalette::Highlight, highlightColor);
    darkPalette.setColor(QPalette::HighlightedText, Qt::white);

    darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(127, 127, 127));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(127, 127, 127));

    QApplication::setPalette(darkPalette);

    app.setOrganizationName("ConfrontaPDF");
    app.setOrganizationDomain("ConfrontaPDF");
    app.setApplicationName(AboutForm::ProgramName);
    app.setWindowIcon(QIcon(":images/icon.png"));
    qRegisterMetaType<PagePair>("PagePair");

    QTextStream out(stdout);
    QStringList args = app.arguments().mid(1);
    QSettings settings;
    //InitialComparisonMode comparisonMode = static_cast<
    //    InitialComparisonMode>(settings.value("InitialComparisonMode",
    //                                          static_cast<int>(InitialComparisonMode::CompareWords)).toInt());
    const QString LanguageOption = "--language=";
    QString filename1;
    QString filename2;
    QString language = QLocale::system().name();
    bool optionsOK = true;
    Debug debug = DebugOff;
    Status status ;
    bool seenCompareType = false;
    QStringList errors;

    foreach (const QString arg, args) {
        if (optionsOK && (arg == "--fastVisual" || arg == "-f")) {
            //comparisonMode = ComparefastVisual;
            startupParameters.parseArgument(arg, &status);
            seenCompareType = true ;
        } else if (optionsOK && (arg == "--fastText" || arg == "-t")) {
            //comparisonMode = ComparefastText;
            startupParameters.parseArgument(arg, &status);
            seenCompareType = true ;
        } else if (optionsOK && (arg == "--visual" || arg == "-v")) {
            //comparisonMode = CompareVisual;
            startupParameters.parseArgument(arg, &status);
            seenCompareType = true ;
        } else if (optionsOK && (arg == "--characters" || arg == "-c")) {
            //comparisonMode = CompareCharacters;
            startupParameters.parseArgument(arg, &status);
            seenCompareType = true ;
        } else if (optionsOK && (arg == "--words" || arg == "-w")) {
            //comparisonMode = CompareWords;
            startupParameters.parseArgument(arg, &status);
            seenCompareType = true ;
        } else if (optionsOK && arg.startsWith(LanguageOption))
            language = arg.mid(LanguageOption.length());
        else if (optionsOK && (arg == "--help" || arg == "-h")) {
            out << "usage: confrontapdf ...\n";
            return 0;
        }else if (optionsOK && (arg.startsWith("-o="))) {
            QString out;

            out = arg.mid(3); // "-o=xxx.pdf"

            startupParameters.setOutputFile(out);
            startupParameters.setIsBatch(true);
        }
        else if (optionsOK && (arg == "--debug" || arg == "--debug=1" ||
                               arg == "--debug1"))
            ;
        else if (optionsOK && (arg == "--debug=2" || arg == "--debug2"))
            debug = DebugShowTexts;
        else if (optionsOK && (arg == "--debug=3" || arg == "--debug3"))
            debug = DebugShowTextsAndYX;
        else if (optionsOK && arg == "--") {
            optionsOK = false;
        } else if (optionsOK && startupParameters.parseArgument(arg, &status) ) {
            ;
        } else if (filename1.isEmpty() && arg.toLower().endsWith(".pdf")) {
            filename1 = arg;
            startupParameters.setFile1(filename1);
        } else if (filename2.isEmpty() && arg.toLower().endsWith(".pdf")) {
            filename2 = arg;
            startupParameters.setFile2(filename2);
        } else {
            errors << arg ;
        }
    }

    if(!startupParameters.isBatch()) {
        QTranslator qtTranslator;
        if (!qtTranslator.load("qt_" + language,
                               QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
            qDebug() << "Could not load Qt translation for" << language;
        }
        app.installTranslator(&qtTranslator);
        QTranslator appTranslator;
        if (!appTranslator.load("confrontapdf_" + language, ":/")) {
            qDebug() << "Could not load app translation for" << language;
        }
        app.installTranslator(&appTranslator);
    }

    if( errors.count() > 0 ) {
        if( startupParameters.isBatch() ) {
            status.setParamError( true, errors.first());
            return status.returnOp(startupParameters.returnType(), &startupParameters);
        } else {
            foreach( QString str, errors ) {
                out << QObject::tr("unrecognized argument '") << str << "'\n";
            }
        }
    }

    //if( startupParameters.isBatch() && !seenCompareType ) {
    //    startupParameters.setComparisonMode(CompareAppearance);
    //}

    if( status.isError() ) {
        return status.returnOp(startupParameters.returnType(), &startupParameters);
    }

    qDebug() << "[MAIN] Raw arguments:" << QCoreApplication::arguments();
    qDebug() << "[MAIN] isCLIMode =" << startupParameters.isBatch();
    qDebug() << "[MAIN] comparisonMode =" << startupParameters.comparisonMode();

    qDebug() << "[MAIN] output =" << startupParameters.outputFile();


    if(!startupParameters.isBatch()) {
        MainWindow window(debug,
                          language.left(2), &startupParameters, &status );
        window.show();
        app.exec();
        return 0;
    } else {
        // --- CLI モード（差分 PDF 生成） ---
        if (!startupParameters.validate(&status)) {
            return status.returnOp(startupParameters.returnType(), &startupParameters);
        }

        QString outFile = startupParameters.outputFile();
        if (outFile.isEmpty()) {
            qWarning() << "Output file not specified. Use -o <file.pdf>";
            return 1;
        }

        // ★ GUI を表示しない MainWindow を内部的に使う
        MainWindow window(debug,
                          language.left(2), &startupParameters, &status);

        // PDF をロード
        window.loadPdfsForCli(startupParameters.file1(),
                              startupParameters.file2());


        // ★ 全ページ比較（GUI の ALL 比較と同じ）（compareAllPages() を内部で呼ぶ）
        window.compareAllPagesForCli();

        // ★ 全ページの差分結果を取得
        const CompareResults &results = window.compareResultsAll();

        qInfo() << "results.count() = " << results.count();

        // ★ 差分ゼロ判定（全ページ）
        if (results.count() == 0) {
            qInfo() << "No differences found. PDF was not created.";
            return 1;   // ← 差分ゼロ exit code
        }

        // 差分 PDF を保存（GUI と同じロジック）
        PdfDrawMode drawMode = startupParameters.pdfDrawMode();
        if (!window.saveAsPdfCli(startupParameters.file1(),
                                 startupParameters.file2(),
                                 outFile,
                                 drawMode)) {
            qWarning() << "Failed to generate diff PDF.";
            return 2;
        }

        qDebug() << "Saved diff PDF to:" << outFile;
        return 0;
    }
        /*
        // --- CLI モード（差分 PDF 生成） ---
        if (!startupParameters.validate(&status)) {
            return status.returnOp(startupParameters.returnType(), &startupParameters);
        }

        QString outFile = startupParameters.outputFile();
        if (outFile.isEmpty()) {
            qWarning() << "Output file not specified. Use -o <file.pdf>";
            return 1;
        }

        CliNotifier cliNotifier;
        // ★ PDF diff を有効化
        startupParameters.setEnablePDFDiff(true);
        startupParameters.setPdfDiffFilePath(outFile);


        // ★ BatchCompare を使う（GUI を使わない）
        BatchCompare batch(debug,
                           &startupParameters, &status);

        // ★ CLI 用 Notifier（最低限でOK）
        batch.setNotifier(&cliNotifier);

        // ★ これだけで比較＋PDF 出力まで全部やってくれる
        batch.batchOperation();

        if (status.isError()) {
            qWarning() << "Failed to generate diff PDF.";
            return 1;
        }

        qDebug() << "Saved diff PDF to:" << outFile;
        return 0;
    }*/


    /*もともとオリジナルのコマンドライン部分
    } else {
        if( !startupParameters.validate(&status) ) {
            return status.returnOp(startupParameters.returnType(), &startupParameters);
        }
        CommandLineManager manager(debug, comparisonMode, filename1, filename2,
                                   &startupParameters, &status );
        manager.batchOperation();
        return status.returnOp(startupParameters.returnType(), &startupParameters, manager.getCompare() );
    }*/
}
