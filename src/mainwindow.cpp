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
#include "aboutform.hpp"
#include "helpform.hpp"
#include "label.hpp"
#include "lineedit.hpp"
#include "optionsform.hpp"
#include "mainwindow.hpp"
#include "status.h"
#include "utils.h"
#include "viewrenderer.h"
#include "PdfTextBox.h"
#include "textitem.hpp"


#ifdef DEBUG
#include <QtDebug>
#endif


#ifdef DEBUG
#include <QtDebug>
#endif
#include <QApplication>
#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDockWidget>
#include <QEvent>
#include <QFileDialog>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPixmapCache>
#include <QPlainTextEdit>
#include <QtPrintSupport/QPrinter>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QUrl>
#include <QRegularExpression>
#include <QElapsedTimer>
#include <QPainterPath>
#include <QSettings>
#include <QToolButton>
#include <QMenu>
#include <QListView>
#include <QStandardItemModel>

MainWindow::MainWindow(const Debug debug,
        const QString &language, StartupParameters *startupParameters, Status *status, QWidget *parent)
    : QMainWindow(parent),
    m_pdf1(nullptr, 0),
    m_pdf2(nullptr, 1),
    controlDockArea(Qt::RightDockWidgetArea),
    actionDockArea(Qt::RightDockWidgetArea),
    marginsDockArea(Qt::RightDockWidgetArea), zoningDockArea(Qt::RightDockWidgetArea),
    logDockArea(Qt::RightDockWidgetArea), cancel(false), saveAll(true),
    savePages(SaveBothPages),
    language(language),
    debug(debug),
    aboutForm(0), helpForm(0), m_viewRenderer(_engine, m_pdf1, m_pdf2)
{
    _startupParameters = startupParameters ;
    _engine.setStartupParameters(_startupParameters);
    CompareMode currentCompareIndex = startupParameters->comparisonMode();
    ShowMode currentShowBlendIndex = startupParameters->showMode();

    _status = status ;
    QPainterPath _highlight1;
    QPainterPath _highlight2;
    currentPath = QDir::homePath();
    QSettings settings;
    pen.setStyle(Qt::NoPen);
    pen.setColor(Qt::red);
    pen = settings.value("Outline", pen).value<QPen>();
    brush.setColor(pen.color());
    brush.setStyle(Qt::SolidPattern);
    brush = settings.value("Fill", brush).value<QBrush>();
    showToolTips = settings.value("ShowToolTips", true).toBool();
    combineTextHighlighting = settings.value("CombineTextHighlighting",
            true).toBool();
    QPixmapCache::setCacheLimit(1000 *
            qBound(1, settings.value("CacheSizeMB", 25).toInt(), 100));

    createWidgets(startupParameters->file1(), startupParameters->file2());
    createCentralArea();
    createDockWidgets();
    createConnections();

    restoreGeometry(settings.value("MainWindow/Geometry").toByteArray());
    restoreState(settings.value("MainWindow/State").toByteArray());
    controlDockLocationChanged(static_cast<Qt::DockWidgetArea>(
                settings.value("MainWindow/ControlDockArea",
                        static_cast<int>(controlDockArea)).toInt()));
    actionDockLocationChanged(static_cast<Qt::DockWidgetArea>(
                settings.value("MainWindow/ActionDockArea",
                        static_cast<int>(actionDockArea)).toInt()));
    zoningDockLocationChanged(static_cast<Qt::DockWidgetArea>(
                settings.value("MainWindow/ZoningDockArea",
                        static_cast<int>(zoningDockArea)).toInt()));
    marginsDockLocationChanged(static_cast<Qt::DockWidgetArea>(
                settings.value("MainWindow/MarginsDockArea",
                        static_cast<int>(marginsDockArea)).toInt()));
    controlDockWidget->resize(controlDockWidget->minimumSizeHint());
    actionDockWidget->resize(actionDockWidget->minimumSizeHint());
    zoningDockWidget->resize(zoningDockWidget->minimumSizeHint());
    marginsDockWidget->resize(marginsDockWidget->minimumSizeHint());
    //logDockWidget->resize(logDockWidget->minimumSizeHint());

    setWindowTitle(AboutForm::ProgramName);
    setWindowIcon(QIcon(":/resources/images/icon.png"));
    compareComboBox->setCurrentIndex(static_cast<int>(startupParameters->comparisonMode()));
    QMetaObject::invokeMethod(this, "initialize", Qt::QueuedConnection,
    Q_ARG(QString, startupParameters->file1()),
    Q_ARG(QString, startupParameters->file2()));
}


void MainWindow::createWidgets(const QString &filename1,
                               const QString &filename2)
{
    setFile1Button = new QPushButton(tr("File #&1..."));
    setFile1Button->setToolTip(tr("<p>Choose the first (left hand) file "
                "to be compared."));
    filename1LineEdit = new LineEdit;
    filename1LineEdit->setToolTip(tr("The first (left hand) file."));
    filename1LineEdit->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    filename1LineEdit->setMinimumWidth(100);
    filename1LineEdit->setText(filename1);
    setFile2Button = new QPushButton(tr("File #&2..."));
    setFile2Button->setToolTip(tr("<p>Choose the second (right hand) file "
                "to be compared."));
    filename2LineEdit = new LineEdit;
    filename2LineEdit->setToolTip(tr("The second (right hand) file."));
    filename2LineEdit->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    filename2LineEdit->setMinimumWidth(100);
    filename2LineEdit->setText(filename2);
    comparePages1Label = new QLabel(tr("Pa&ges:"));
    pages1LineEdit = new QLineEdit;
    comparePages1Label->setBuddy(pages1LineEdit);
    pages1LineEdit->setToolTip(tr("<p>Pages can be specified using ranges "
                "such as 1-10, and multiple ranges can be used, e.g., "
                "1-10, 12-15, 20, 22, 35-39. This makes it "
                "straighforward to compare similar documents where one "
                "has one or more additional pages.<p>For example, if "
                "file1.pdf has pages 1-30 and file2.pdf has pages 1-31 "
                "with the extra page being page 14, the two page ranges "
                "would be set to 1-30 for file1.pdf and 1-13, 15-31 for "
                "file2.pdf."));
    comparePages2Label = new QLabel(tr("&Pages:"));
    pages2LineEdit = new QLineEdit;
    comparePages2Label->setBuddy(pages2LineEdit);
    pages2LineEdit->setToolTip(pages1LineEdit->toolTip());
    compareButton = new QToolButton(this);
    compareButton->setText("Single &Compare");
    compareButton->setPopupMode(QToolButton::MenuButtonPopup);
    compareButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    compareButton->setEnabled(false);
    compareButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    // ★ SplitButton の本質：本体クリックとメニューを分離
    compareButton->setPopupMode(QToolButton::MenuButtonPopup);
    compareButton->setToolTip(tr("<p>Click to compare (or re-compare) "
                "the documents&mdash;or to cancel a comparison that's "
                "in progress."));
    compareMenu = new QMenu(compareButton);

    actCompareCurrent = compareMenu->addAction("Compare Current Page");
    actCompareAll     = compareMenu->addAction("Compare All Pages");
    compareButton->setDefaultAction(actCompareCurrent);
    compareButton->setMenu(compareMenu);
    compareComboBox = new QComboBox;
    compareComboBox->addItems(QStringList() << tr("FastVisual") << tr("FastText")
             << tr("Visual") << tr("Characters") << tr("Words"));
    compareComboBox->setToolTip(
            tr("<p>If the <b>Words</b> comparison "
               "mode is chosen, then each page's text is compared "
               "word by word (best for alphabetic languages like "
               "English). "
               "If the <b>Characters</b> comparison mode is chosen, "
               "then each page's text is compared character by "
               "character (best for logographic languages like Chinese "
               "and Japanese). "
               "If the <b>Appearance</b> comparison mode is chosen "
               "then each page's visual appearance is compared. "
               "Comparing appearance can be slow for large documents "
               "and can also produce false positives&mdash;but is "
               "absolutely precise."));
    compareLabel = new QLabel(tr("Co&mpare:"));
    compareLabel->setBuddy(compareComboBox);

    pdfDrawModeLabel = new QLabel(tr("&Draw:"));
    pdfDrawModeComboBox = new QComboBox;

    pdfDrawModeComboBox->addItem(tr("Side-by-side"));
    pdfDrawModeComboBox->addItem(tr("Overlay"));
    pdfDrawModeComboBox->addItem(tr("Diff only"));
    pdfDrawModeComboBox->addItem(tr("Normal"));

    pdfDrawModeLabel->setBuddy(pdfDrawModeComboBox);

    pdfDrawModeComboBox->setToolTip(
        tr("<p>Select how the pages should be displayed:<br>"
           "<b>Side-by-side</b>: Show both pages next to each other.<br>"
           "<b>Overlay</b>: Blend the two pages on top of each other.<br>"
           "<b>Diff only</b>: Show only the differences.<br>"
           "<b>Normal</b>: Show only the first page."));

    viewDiffLabel = new QLabel(tr("&View:"));
    viewDiffLabel->setToolTip(tr("<p>Shows each pair of pages which "
                "are different. The comparison is textual unless the "
                "<b>Appearance</b> comparison mode is chosen, in "
                "which case the comparison is done visually. "
                "Visual differences can occur if a paragraph is "
                "formated differently or if an embedded diagram or "
                "image has changed."));
    viewDiffComboBox = new QComboBox;
    // ★ まずモデルを作る
    QStandardItemModel* model = new QStandardItemModel(viewDiffComboBox);
    viewDiffLabel->setBuddy(viewDiffComboBox);
    viewDiffComboBox->setToolTip(viewDiffLabel->toolTip());
    showLabel = new QLabel(tr("S&how:"));
    showLabel->setToolTip(tr("<p>In show <b>Highlighting</b> mode the "
                "pages are shown side by side with their differences "
                "highlighted. All the other modes are composition "
                "modes which show the first PDF as-is and the "
                "composition (blend) of the two PDFs."));
    // ★ QComboBox の内部ビューを QListView に変更
    QListView* diffView = new QListView(viewDiffComboBox);
    diffView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    diffView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    viewDiffComboBox->setModel(model);
    // ★ QComboBox にビューをセット
    viewDiffComboBox->setView(diffView);
    diffView->setMinimumHeight(100);   // ドロップダウンの高さ
    diffView->setMaximumHeight(800);
    diffView->setSpacing(2);
    viewDiffComboBox->setMaxVisibleItems(20);

    //viewDiffComboBox->addItem(tr("(Not viewing)"));
    // ★ editable を OFF にする（重要）
    viewDiffComboBox->setEditable(false);

    // ★ スタイルシートは一旦外す（重要）
    viewDiffComboBox->setStyleSheet("");
    model->appendRow(new QStandardItem("(Not viewing)"));


    showComboBox = new QComboBox;
    showComboBox->addItem(tr("%1Highlighting%2")
            .arg(QChar(0xAB)).arg(QChar(0xBB)), -1);
    showComboBox->addItem(tr("Not Src Xor Dest"),
            QPainter::RasterOp_NotSourceXorDestination);
    showComboBox->addItem(tr("Difference"),
            QPainter::CompositionMode_Difference);
    showComboBox->addItem(tr("Exclusion"),
            QPainter::CompositionMode_Exclusion);
    showComboBox->addItem(tr("Src Xor Dest"),
            QPainter::RasterOp_SourceXorDestination);
    showLabel->setBuddy(showComboBox);
    showComboBox->setToolTip(showLabel->toolTip());
    previousButton = new QPushButton(tr("Previo&us"));
    previousButton->setToolTip(
            "<p>Navigate to the previous pair of pages.");

#if QT_VERSION >= 0x040600
    previousButton->setIcon(QIcon(":/resources/images/left.png"));
#endif
    nextButton = new QPushButton(tr("Ne&xt"));
    nextButton->setToolTip("<p>Navigate to the next pair of pages.");
#if QT_VERSION >= 0x040600
    nextButton->setIcon(QIcon(":/resources/images/right.png"));
#endif
    zoomLabel = new QLabel(tr("&Zoom:"));
    zoomLabel->setToolTip(tr("<p>Determines the scale at which the "
                "pages are shown."));
    zoomSpinBox = new QSpinBox;
    zoomLabel->setBuddy(zoomSpinBox);
    zoomSpinBox->setRange(20, 800);
    zoomSpinBox->setSuffix(tr(" %"));
    zoomSpinBox->setSingleStep(5);
    QSettings settings;
    zoomSpinBox->setValue(settings.value("Zoom", 100).toInt());
    zoomSpinBox->setToolTip(zoomLabel->toolTip());
    zoningGroupBox = new QGroupBox(tr("Zo&ning"));
    zoningGroupBox->setToolTip(tr("<p>Zoning is a computationally "
                "expensive experimental mode that can reduce or "
                "eliminate false positives particularly for pages "
                "that have tables or that mix alphabetic and "
                "logographic languages&mdash;it can also increase "
                "false positives! Zoning only applies to text "
                "comparisons."));
    zoningGroupBox->setCheckable(true);
    zoningGroupBox->setChecked(false);
    columnsLabel = new QLabel(tr("Co&lumns:"));
    columnsSpinBox = new QSpinBox;
    columnsSpinBox->setRange(1, 16);
    columnsSpinBox->setValue(settings.value("Columns", 1).toInt());
    columnsSpinBox->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    columnsSpinBox->setToolTip(tr("<p>Use this to tell %1 how "
                "many columns the page has; this should improve the "
                "zoning.").arg(AboutForm::ProgramName));
    columnsLabel->setBuddy(columnsSpinBox);
    toleranceRLabel = new QLabel(tr("Tolerance/&R:"));
    toleranceRSpinBox = new QSpinBox;
    toleranceRSpinBox->setRange(4, 144);
    toleranceRSpinBox->setValue(settings.value("Tolerance/R", 8).toInt());
    toleranceRSpinBox->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    toleranceRSpinBox->setToolTip(tr("<p>This is the maximum distance  "
                "between text (word) rectangles for the rectangles to "
                "appear in the same zone."));
    toleranceRLabel->setBuddy(toleranceRSpinBox);
    toleranceYLabel = new QLabel(tr("Tolerance/&Y:"));
    toleranceYSpinBox = new QSpinBox;
    toleranceYSpinBox->setRange(0, 32);
    toleranceYSpinBox->setValue(settings.value("Tolerance/Y", 10).toInt());
    toleranceYSpinBox->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    toleranceYSpinBox->setToolTip(tr("<p>Text position <i>y</i> "
                "coordinates are rounded to the nearest Tolerance/Y "
                "value when zoning."));
    toleranceYLabel->setBuddy(toleranceYSpinBox);
    showZonesCheckBox = new QCheckBox(tr("Sho&w Zones"));
    showZonesCheckBox->setToolTip(tr("<p>This shows the zones that are "
                "being used and may be helpful when adjusting "
                "tolerances. (Its original purpose was for debugging.)"));
    marginsGroupBox = new QGroupBox(tr("&Exclude Margins"));
    marginsGroupBox->setToolTip(tr("<p>If this is checked, anything "
                "outside non-zero margins is ignored when comparing."));
    marginsGroupBox->setCheckable(true);
    marginsGroupBox->setChecked(settings.value("Margins/Exclude",
                false).toBool());
    topMarginLabel = new QLabel(tr("&Top:"));
    topMarginSpinBox = new QSpinBox;
    topMarginSpinBox->setSuffix(" pt");
    topMarginSpinBox->setValue(settings.value("Margins/Top", 0).toInt());
    topMarginSpinBox->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    topMarginSpinBox->setToolTip(tr("<p>The top margin in points. "
                "Anything above this will be ignored."));
    topMarginLabel->setBuddy(topMarginSpinBox);
    bottomMarginLabel = new QLabel(tr("&Bottom:"));
    bottomMarginSpinBox = new QSpinBox;
    bottomMarginSpinBox->setSuffix(" pt");
    bottomMarginSpinBox->setValue(settings.value("Margins/Bottom", 0)
            .toInt());
    bottomMarginSpinBox->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    bottomMarginSpinBox->setToolTip(tr("<p>The bottom margin in points. "
                "Anything below this will be ignored."));
    bottomMarginLabel->setBuddy(bottomMarginSpinBox);
    leftMarginLabel = new QLabel(tr("Le&ft:"));
    leftMarginSpinBox = new QSpinBox;
    leftMarginSpinBox->setSuffix(" pt");
    leftMarginSpinBox->setValue(settings.value("Margins/Left", 0).toInt());
    leftMarginSpinBox->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    leftMarginSpinBox->setToolTip(tr("<p>The left margin in points. "
                "Anything left of this will be ignored."));
    leftMarginLabel->setBuddy(leftMarginSpinBox);
    rightMarginLabel = new QLabel(tr("R&ight:"));
    rightMarginSpinBox = new QSpinBox;
    rightMarginSpinBox->setSuffix(" pt");
    rightMarginSpinBox->setValue(settings.value("Margins/Right", 0)
            .toInt());
    rightMarginSpinBox->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    rightMarginSpinBox->setToolTip(tr("<p>The right margin in points. "
                "Anything right of this will be ignored."));
    rightMarginLabel->setBuddy(rightMarginSpinBox);
    statusLabel = new QLabel(tr("Choose files..."));
    statusLabel->setFrameStyle(QFrame::StyledPanel|QFrame::Sunken);
    statusLabel->setMaximumHeight(statusLabel->minimumSizeHint().height());
    optionsButton = new QPushButton(tr("&Options..."));
    optionsButton->setToolTip(tr("Click to customize the application."));
    saveButton = new QPushButton(tr("&Save As..."));
    saveButton->setToolTip(tr("Save the differences."));
    helpButton = new QPushButton(tr("Help"));
    helpButton->setShortcut(tr("F1"));
    helpButton->setToolTip(tr("Click for basic help."));
    aboutButton = new QPushButton(tr("&About"));
    aboutButton->setToolTip(tr("Click for copyright and credits."));
    quitButton = new QPushButton(tr("&Quit"));
    quitButton->setToolTip(tr("Click to terminate the application."));
    page1Label = new Label;
    page1Label->setAlignment(Qt::AlignTop|Qt::AlignLeft);
    page1Label->setToolTip(tr("<p>Shows the first (left hand) document's "
                "page that corresponds to the page shown in the "
                "View Difference combobox."));
    page2Label = new Label;
    page2Label->setAlignment(Qt::AlignTop|Qt::AlignLeft);
    page2Label->setToolTip(tr("<p>Shows the second (right hand) "
                "document's page that corresponds to the page shown in "
                "the View Difference combobox."));
    logEdit = new QPlainTextEdit;

    QList<QWidget*> widgets;
    widgets << setFile1Button << filename1LineEdit << pages1LineEdit
            << page1Label << setFile2Button << filename2LineEdit
            << pages2LineEdit << page2Label << compareButton
            << compareComboBox << pdfDrawModeLabel << pdfDrawModeComboBox
            << viewDiffLabel << viewDiffComboBox
            << showLabel << showComboBox << zoomLabel << zoomSpinBox
            << optionsButton << zoningGroupBox << columnsLabel
            << columnsSpinBox << toleranceRLabel << toleranceRSpinBox
            << toleranceYLabel << toleranceYSpinBox << marginsGroupBox
            << topMarginLabel << topMarginSpinBox << bottomMarginSpinBox
            << bottomMarginLabel << leftMarginLabel << leftMarginSpinBox
            << rightMarginLabel << rightMarginSpinBox << saveButton
            << helpButton << aboutButton << quitButton << logEdit
            << previousButton << nextButton << showZonesCheckBox;
    foreach (QWidget *widget, widgets)
        if (!widget->toolTip().isEmpty())
            widget->installEventFilter(this);
}


void MainWindow::createCentralArea()
{
    QHBoxLayout *topLeftLayout = new QHBoxLayout;
    topLeftLayout->addWidget(setFile1Button);
    topLeftLayout->addWidget(filename1LineEdit, 3);
    topLeftLayout->addWidget(comparePages1Label);
    topLeftLayout->addWidget(pages1LineEdit, 2);
    area1 = new QScrollArea;
    area1->setWidget(page1Label);
    area1->setWidgetResizable(true);
    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addLayout(topLeftLayout);
    leftLayout->addWidget(area1, 1);
    QWidget *leftWidget = new QWidget;
    leftWidget->setLayout(leftLayout);

    QHBoxLayout *topRightLayout = new QHBoxLayout;
    topRightLayout->addWidget(setFile2Button);
    topRightLayout->addWidget(filename2LineEdit, 3);
    topRightLayout->addWidget(comparePages2Label);
    topRightLayout->addWidget(pages2LineEdit, 2);
    area2 = new QScrollArea;
    area2->setWidget(page2Label);
    area2->setWidgetResizable(true);
    QVBoxLayout *rightLayout = new QVBoxLayout;
    rightLayout->addLayout(topRightLayout);
    rightLayout->addWidget(area2, 1);
    QWidget *rightWidget = new QWidget;
    rightWidget->setLayout(rightLayout);

    splitter = new QSplitter(Qt::Horizontal);
    splitter->addWidget(leftWidget);
    splitter->addWidget(rightWidget);
    QSettings settings;
    splitter->restoreState(settings.value("MainWindow/ViewSplitter")
            .toByteArray());

    setCentralWidget(splitter);
}


void MainWindow::createDockWidgets()
{
    setTabPosition(Qt::LeftDockWidgetArea|Qt::RightDockWidgetArea,
            QTabWidget::North);
    setTabPosition(Qt::TopDockWidgetArea|Qt::BottomDockWidgetArea,
            QTabWidget::West);
    QDockWidget::DockWidgetFeatures features =
            QDockWidget::DockWidgetMovable|
            QDockWidget::DockWidgetFloatable;

    controlDockWidget = new QDockWidget(tr("Controls"), this);
    controlDockWidget->setObjectName("Controls");
    controlDockWidget->setFeatures(features);
    controlLayout = new QBoxLayout(QBoxLayout::TopToBottom);
    compareLayout = new QHBoxLayout;
    compareLayout->addWidget(compareLabel);
    compareLayout->addWidget(compareComboBox, 1);
    controlLayout->addLayout(compareLayout);

    QHBoxLayout *drawLayout = new QHBoxLayout;
    drawLayout->addWidget(pdfDrawModeLabel);
    drawLayout->addWidget(pdfDrawModeComboBox, 1);
    controlLayout->addLayout(drawLayout);

    QHBoxLayout *viewLayout = new QHBoxLayout;
    viewLayout->addWidget(viewDiffLabel);
    viewLayout->addWidget(viewDiffComboBox, 1);
    controlLayout->addLayout(viewLayout);
    QHBoxLayout *showLayout = new QHBoxLayout;
    showLayout->addWidget(showLabel);
    showLayout->addWidget(showComboBox, 1);
    controlLayout->addLayout(showLayout);
    QHBoxLayout *navigationLayout = new QHBoxLayout;
    navigationLayout->addWidget(previousButton);
    navigationLayout->addWidget(nextButton);
    controlLayout->addLayout(navigationLayout);
    QHBoxLayout *zoomLayout = new QHBoxLayout;
    zoomLayout->addWidget(zoomLabel);
    zoomLayout->addWidget(zoomSpinBox);
    controlLayout->addLayout(zoomLayout);
    controlLayout->addWidget(statusLabel);
    controlLayout->addStretch();
    QWidget *widget = new QWidget;
    widget->setLayout(controlLayout);
    controlDockWidget->setWidget(widget);
    addDockWidget(controlDockArea, controlDockWidget);

    actionDockWidget = new QDockWidget(tr("Actions"), this);
    actionDockWidget->setObjectName("Actions");
    actionDockWidget->setFeatures(features);
    actionLayout = new QBoxLayout(QBoxLayout::TopToBottom);
    actionLayout->addWidget(compareButton);
    QHBoxLayout *optionLayout = new QHBoxLayout;
    optionLayout->addWidget(optionsButton);
    optionLayout->addWidget(saveButton);
    actionLayout->addLayout(optionLayout);
    QHBoxLayout *helpLayout = new QHBoxLayout;
    helpLayout->addWidget(helpButton);
    helpLayout->addWidget(aboutButton);
    actionLayout->addLayout(helpLayout);
    actionLayout->addWidget(quitButton);
    actionLayout->addStretch();
    widget = new QWidget;
    widget->setLayout(actionLayout);
    actionDockWidget->setWidget(widget);
    addDockWidget(actionDockArea, actionDockWidget);

    marginsDockWidget = new QDockWidget(tr("Margins"), this);
    marginsDockWidget->setObjectName("Margins");
    marginsDockWidget->setFeatures(features|
                                  QDockWidget::DockWidgetClosable);
    marginsLayout = new QBoxLayout(QBoxLayout::TopToBottom);
    QHBoxLayout *topMarginLayout = new QHBoxLayout;
    topMarginLayout->addWidget(topMarginLabel);
    topMarginLayout->addWidget(topMarginSpinBox);
    marginsLayout->addLayout(topMarginLayout);
    QHBoxLayout *bottomMarginLayout = new QHBoxLayout;
    bottomMarginLayout->addWidget(bottomMarginLabel);
    bottomMarginLayout->addWidget(bottomMarginSpinBox);
    marginsLayout->addLayout(bottomMarginLayout);
    QHBoxLayout *leftMarginLayout = new QHBoxLayout;
    leftMarginLayout->addWidget(leftMarginLabel);
    leftMarginLayout->addWidget(leftMarginSpinBox);
    marginsLayout->addLayout(leftMarginLayout);
    QHBoxLayout *rightMarginLayout = new QHBoxLayout;
    rightMarginLayout->addWidget(rightMarginLabel);
    rightMarginLayout->addWidget(rightMarginSpinBox);
    marginsLayout->addLayout(rightMarginLayout);
    marginsLayout->addStretch();
    marginsGroupBox->setLayout(marginsLayout);
    marginsDockWidget->setWidget(marginsGroupBox);
    addDockWidget(marginsDockArea, marginsDockWidget);

    zoningDockWidget = new QDockWidget(tr("Zoning"), this);
    zoningDockWidget->setObjectName("Zoning");
    zoningDockWidget->setFeatures(features|
                                  QDockWidget::DockWidgetClosable);
    zoningLayout = new QBoxLayout(QBoxLayout::TopToBottom);
    QHBoxLayout *columnLayout = new QHBoxLayout;
    columnLayout->addWidget(columnsLabel);
    columnLayout->addWidget(columnsSpinBox);
    zoningLayout->addLayout(columnLayout);
    QHBoxLayout *toleranceLayout1 = new QHBoxLayout;
    toleranceLayout1->addWidget(toleranceRLabel);
    toleranceLayout1->addWidget(toleranceRSpinBox);
    zoningLayout->addLayout(toleranceLayout1);
    QHBoxLayout *toleranceLayout2 = new QHBoxLayout;
    toleranceLayout2->addWidget(toleranceYLabel);
    toleranceLayout2->addWidget(toleranceYSpinBox);
    zoningLayout->addLayout(toleranceLayout2);
    zoningLayout->addWidget(showZonesCheckBox);
    zoningLayout->addStretch();
    zoningGroupBox->setLayout(zoningLayout);
    zoningDockWidget->setWidget(zoningGroupBox);
    addDockWidget(zoningDockArea, zoningDockWidget);

    logDockWidget = new QDockWidget(tr("Log"), this);
    logDockWidget->setObjectName("Log");
    logDockWidget->setFeatures(features|QDockWidget::DockWidgetClosable);
    logDockWidget->setWidget(logEdit);
    addDockWidget(Qt::RightDockWidgetArea, logDockWidget);

    tabifyDockWidget(marginsDockWidget, controlDockWidget);
    tabifyDockWidget(logDockWidget, zoningDockWidget);
    tabifyDockWidget(zoningDockWidget, actionDockWidget);
}


void MainWindow::createConnections()
{
    connect(area1->verticalScrollBar(), SIGNAL(valueChanged(int)),
            area2->verticalScrollBar(), SLOT(setValue(int)));
    connect(area2->verticalScrollBar(), SIGNAL(valueChanged(int)),
            area1->verticalScrollBar(), SLOT(setValue(int)));
    connect(area1->horizontalScrollBar(), SIGNAL(valueChanged(int)),
            area2->horizontalScrollBar(), SLOT(setValue(int)));
    connect(area2->horizontalScrollBar(), SIGNAL(valueChanged(int)),
            area1->horizontalScrollBar(), SLOT(setValue(int)));

    connect(filename1LineEdit, SIGNAL(textEdited(const QString&)),
            this, SLOT(updateUi()));
    connect(filename1LineEdit,
            SIGNAL(filenamesDropped(const QStringList&)),
            this, SLOT(setFiles1(const QStringList&)));
    connect(filename2LineEdit, SIGNAL(textEdited(const QString&)),
            this, SLOT(updateUi()));
    connect(filename2LineEdit,
            SIGNAL(filenamesDropped(const QStringList&)),
            this, SLOT(setFiles2(const QStringList&)));

    connect(page1Label, SIGNAL(filenamesDropped(const QStringList&)),
            this, SLOT(setFiles1(const QStringList&)));
    connect(page2Label, SIGNAL(filenamesDropped(const QStringList&)),
            this, SLOT(setFiles2(const QStringList&)));


    connect(compareComboBox, SIGNAL(currentIndexChanged(int)),
            this, SLOT(on_compareModeComboBox_currentIndexChanged(int)));

    connect(pdfDrawModeComboBox, SIGNAL(currentIndexChanged(int)),
            this, SLOT(on_pdfDrawModeComboBox_currentIndexChanged(int)));


    connect(viewDiffComboBox, SIGNAL(currentIndexChanged(int)),
            this, SLOT(updateViews(int)));
    connect(viewDiffComboBox, SIGNAL(currentIndexChanged(int)),
            this, SLOT(updateUi()));

    connect(showComboBox, SIGNAL(currentIndexChanged(int)),
            this, SLOT(updateViews()));
    connect(previousButton, SIGNAL(clicked()),
            this, SLOT(previousPages()));
    connect(nextButton, SIGNAL(clicked()), this, SLOT(nextPages()));
    connect(setFile1Button, SIGNAL(clicked()), this, SLOT(setFile1()));
    connect(setFile2Button, SIGNAL(clicked()), this, SLOT(setFile2()));

    // SplitButton 本体クリック → defaultAction を実行
    connect(compareButton, &QToolButton::clicked, this, [this]() {
        if (_isAllCompareRunning) {
            // ★ Cancel モード
            _engine.cancelRequested = true;
            //statusLabel->setText("Cancelling...");
            return;
        }

        QAction* act = compareButton->defaultAction();
        if (!act) return;

        if (act == actCompareCurrent)
            compare();             // ★ 直接呼ぶ
        else if (act == actCompareAll)
            compareAllPages();     // ★ 直接呼ぶ
    });

    // Compare Current（メニュー選択）
    connect(actCompareCurrent, &QAction::triggered, this, [this]() {
        QSignalBlocker b(actCompareCurrent);   // ★ 自動 triggered 防止
        compareButton->setDefaultAction(actCompareCurrent);
    });

    // Compare All（メニュー選択）
    connect(actCompareAll, &QAction::triggered, this, [this]() {
        QSignalBlocker b(actCompareAll);       // ★ 自動 triggered 防止
        compareButton->setDefaultAction(actCompareAll);
    });

    // ★ QAction の triggered に比較処理を接続（唯一の比較処理入口）
    //connect(actCompareCurrent, &QAction::triggered, this, &MainWindow::compare);
    //connect(actCompareAll,     &QAction::triggered, this, &MainWindow::compareAllPages);


    connect(zoomSpinBox, SIGNAL(valueChanged(int)),
            this, SLOT(updateDpi()));
    connect(zoningGroupBox, SIGNAL(toggled(bool)),
            this, SLOT(updateViews()));
    connect(zoningGroupBox, SIGNAL(toggled(bool)),
            this, SLOT(updateViews()));
    connect(columnsSpinBox, SIGNAL(valueChanged(int)),
            this, SLOT(updateDpi()));
    connect(toleranceRSpinBox, SIGNAL(valueChanged(int)),
            this, SLOT(updateDpi()));
    connect(toleranceYSpinBox, SIGNAL(valueChanged(int)),
            this, SLOT(updateDpi()));
    connect(showZonesCheckBox, SIGNAL(toggled(bool)),
            this, SLOT(updateViews()));
    connect(marginsGroupBox, SIGNAL(toggled(bool)),
            this, SLOT(updateUi()));
    connect(marginsGroupBox, SIGNAL(toggled(bool)),
            this, SLOT(updateViews()));
    connect(leftMarginSpinBox, SIGNAL(valueChanged(int)),
            this, SLOT(updateViews()));
    connect(rightMarginSpinBox, SIGNAL(valueChanged(int)),
            this, SLOT(updateViews()));
    connect(topMarginSpinBox, SIGNAL(valueChanged(int)),
            this, SLOT(updateViews()));
    connect(bottomMarginSpinBox, SIGNAL(valueChanged(int)),
            this, SLOT(updateViews()));
    connect(page1Label, SIGNAL(clicked(const QPoint&)),
            this, SLOT(setAMargin(const QPoint&)));
    connect(page2Label, SIGNAL(clicked(const QPoint&)),
            this, SLOT(setAMargin(const QPoint&)));

    connect(optionsButton, SIGNAL(clicked()), this, SLOT(options()));
    connect(saveButton, SIGNAL(clicked()), this, SLOT(save()));
    connect(helpButton, SIGNAL(clicked()), this, SLOT(help()));
    connect(aboutButton, SIGNAL(clicked()), this, SLOT(about()));
    connect(quitButton, SIGNAL(clicked()), this, SLOT(close()));

    connect(controlDockWidget,
            SIGNAL(dockLocationChanged(Qt::DockWidgetArea)),
            this, SLOT(controlDockLocationChanged(Qt::DockWidgetArea)));
    connect(actionDockWidget,
            SIGNAL(dockLocationChanged(Qt::DockWidgetArea)),
            this, SLOT(actionDockLocationChanged(Qt::DockWidgetArea)));
    connect(zoningDockWidget,
            SIGNAL(dockLocationChanged(Qt::DockWidgetArea)),
            this, SLOT(zoningDockLocationChanged(Qt::DockWidgetArea)));
    connect(marginsDockWidget,
            SIGNAL(dockLocationChanged(Qt::DockWidgetArea)),
            this, SLOT(marginsDockLocationChanged(Qt::DockWidgetArea)));
    connect(controlDockWidget, SIGNAL(topLevelChanged(bool)),
            this, SLOT(controlTopLevelChanged(bool)));
    connect(actionDockWidget, SIGNAL(topLevelChanged(bool)),
            this, SLOT(actionTopLevelChanged(bool)));
    connect(zoningDockWidget, SIGNAL(topLevelChanged(bool)),
            this, SLOT(zoningTopLevelChanged(bool)));
    connect(marginsDockWidget, SIGNAL(topLevelChanged(bool)),
            this, SLOT(marginsTopLevelChanged(bool)));
    connect(logDockWidget, SIGNAL(topLevelChanged(bool)),
            this, SLOT(logTopLevelChanged(bool)));
    connect(pages1LineEdit, &QLineEdit::editingFinished, this, [this]() {
        _engine.clearAllCaches();
    });

    connect(pages2LineEdit, &QLineEdit::editingFinished, this, [this]() {
        _engine.clearAllCaches();
    });
}


void MainWindow::initialize(const QString &filename1,
                            const QString &filename2)
{
    if (!filename1.isEmpty()) {
        setFile1(filename1);
        setFile2Button->setFocus();
        if (!filename2.isEmpty()) {
            setFile2(filename2);
            compare();
        }
    }
    else
        updateUi();
}


void MainWindow::updateUi()
{
    if (!viewDiffComboBox || !previousButton || !nextButton)
        return;

    currentCompareIndex = static_cast<CompareMode>(compareComboBox->currentIndex());
    compareButton->setEnabled(!filename1LineEdit->text().isEmpty() &&
                              !filename2LineEdit->text().isEmpty());
    saveButton->setEnabled(viewDiffComboBox->count() >= 1);
    if (!showZonesCheckBox->isEnabled())
        showZonesCheckBox->setChecked(false);
    if (currentCompareIndex != CompareMode::CompareFastVisual)
        showComboBox->setCurrentIndex(0);
    showComboBox->setEnabled(currentCompareIndex ==
                             CompareMode::CompareFastVisual);
    QPushButton *button = qobject_cast<QPushButton*>(focusWidget());
    bool enableNavigationButton = (button == previousButton ||
                                   button == nextButton);
    if (_sessionMode == CompareSessionMode::SinglePage) {

        previousButton->setEnabled(currentIndex > 0);
        nextButton->setEnabled(currentIndex < leftPagesIndex.size() - 1);
    }
    if (_sessionMode == CompareSessionMode::AllPages) {
        previousButton->setEnabled(viewDiffComboBox->count() > 1 &&
                viewDiffComboBox->currentIndex() > 0);
        nextButton->setEnabled(viewDiffComboBox->count() > 1 &&
                viewDiffComboBox->currentIndex() + 1 <
                viewDiffComboBox->count());
    }
    if (enableNavigationButton && !(previousButton->isEnabled() &&
                                    nextButton->isEnabled())) {
        if (previousButton->isEnabled())
            previousButton->setFocus();
        else
            nextButton->setFocus();
    }
    if (marginsGroupBox->isChecked()) {
        page1Label->setCursor(Qt::PointingHandCursor);
        page2Label->setCursor(Qt::PointingHandCursor);
    }
    else {
        page1Label->setCursor(Qt::ArrowCursor);
        page2Label->setCursor(Qt::ArrowCursor);
    }
    currentShowCompareIndex = showComboBox->currentIndex();

    m_viewRenderer.setPdfDrawMode(
        static_cast<PdfDrawMode>(pdfDrawModeComboBox->currentIndex())
        );
    // ★ StartupParameters に GUI の状態を反映
    _startupParameters->drawMode = pdfDrawModeComboBox->currentData().toInt();
    _startupParameters->showModeValue = showComboBox->currentData().toInt();
    _startupParameters->zoom = zoomSpinBox->value();

    _startupParameters->marginsEnabled = marginsGroupBox->isChecked();
    _startupParameters->topMargin = topMarginSpinBox->value();
    _startupParameters->bottomMargin = bottomMarginSpinBox->value();
    _startupParameters->leftMargin = leftMarginSpinBox->value();
    _startupParameters->rightMargin = rightMarginSpinBox->value();

    _startupParameters->zoningEnabled = zoningGroupBox->isChecked();
    _startupParameters->columns = columnsSpinBox->value();
    _startupParameters->toleranceR = toleranceRSpinBox->value();
    _startupParameters->toleranceY = toleranceYSpinBox->value();
    _startupParameters->showZones = showZonesCheckBox->isChecked();

    _startupParameters->highlightEnabled = true; // Highlighting モード
}


void MainWindow::controlDockLocationChanged(Qt::DockWidgetArea area)
{
    if (area == Qt::TopDockWidgetArea ||
        area == Qt::BottomDockWidgetArea) {
        controlLayout->setDirection(QBoxLayout::LeftToRight);
    }
    else {
        controlLayout->setDirection(QBoxLayout::TopToBottom);
    }
    controlDockArea = area;
}


void MainWindow::actionDockLocationChanged(Qt::DockWidgetArea area)
{
    if (area == Qt::TopDockWidgetArea ||
        area == Qt::BottomDockWidgetArea)
        actionLayout->setDirection(QBoxLayout::LeftToRight);
    else
        actionLayout->setDirection(QBoxLayout::TopToBottom);
    actionDockArea = area;
}


void MainWindow::zoningDockLocationChanged(Qt::DockWidgetArea area)
{
    if (area == Qt::TopDockWidgetArea ||
        area == Qt::BottomDockWidgetArea)
        zoningLayout->setDirection(QBoxLayout::LeftToRight);
    else
        zoningLayout->setDirection(QBoxLayout::TopToBottom);
    zoningDockArea = area;
}


void MainWindow::marginsDockLocationChanged(Qt::DockWidgetArea area)
{
    if (area == Qt::TopDockWidgetArea ||
        area == Qt::BottomDockWidgetArea)
        marginsLayout->setDirection(QBoxLayout::LeftToRight);
    else
        marginsLayout->setDirection(QBoxLayout::TopToBottom);
    marginsDockArea = area;
}


void MainWindow::controlTopLevelChanged(bool floating)
{
    controlLayout->setDirection(floating ? QBoxLayout::TopToBottom
                                         : QBoxLayout::LeftToRight);
    if (QWidget *widget = static_cast<QWidget*>(controlLayout->parent()))
        widget->setFixedSize(floating ? widget->minimumSizeHint()
                : QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX));
    controlDockWidget->setWindowTitle(floating ? tr("%1 — Controls").arg(AboutForm::ProgramName)
                                               : tr("Controls"));
}


void MainWindow::actionTopLevelChanged(bool floating)
{
    actionLayout->setDirection(floating ? QBoxLayout::TopToBottom
                                        : QBoxLayout::LeftToRight);
    if (QWidget *widget = static_cast<QWidget*>(actionLayout->parent()))
        widget->setFixedSize(floating ? widget->minimumSizeHint()
                : QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX));
    actionDockWidget->setWindowTitle(floating ? tr("%1 — Actions").arg(AboutForm::ProgramName)
                                              : tr("Actions"));
}


void MainWindow::zoningTopLevelChanged(bool floating)
{
    zoningLayout->setDirection(floating ? QBoxLayout::TopToBottom
                                        : QBoxLayout::LeftToRight);
    if (QWidget *widget = static_cast<QWidget*>(zoningLayout->parent()))
        widget->setFixedSize(floating ? widget->minimumSizeHint()
                : QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX));
    zoningDockWidget->setWindowTitle(floating ? tr("%1 — Zoning").arg(AboutForm::ProgramName)
                                              : tr("Zoning"));
}


void MainWindow::marginsTopLevelChanged(bool floating)
{
    marginsLayout->setDirection(floating ? QBoxLayout::TopToBottom
                                        : QBoxLayout::LeftToRight);
    if (QWidget *widget = static_cast<QWidget*>(marginsLayout->parent()))
        widget->setFixedSize(floating ? widget->minimumSizeHint()
                : QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX));
    marginsDockWidget->setWindowTitle(floating ? tr("%1 — Margins").arg(AboutForm::ProgramName)
                                              : tr("Margins"));
}


void MainWindow::logTopLevelChanged(bool floating)
{
    logDockWidget->setWindowTitle(floating ? tr("%1 — Log").arg(AboutForm::ProgramName)
                                           : tr("Log"));
}


void MainWindow::previousPages()
{
    if (_sessionMode == CompareSessionMode::SinglePage) {

        currentIndex--;

        if (currentIndex < 0)
            currentIndex = 0;


        showPage(leftPagesIndex[currentIndex], rightPagesIndex[currentIndex]);
        // ★ viewDiffComboBox は「現在の比較ページ表示」だけ
        viewDiffComboBox->blockSignals(true);
        viewDiffComboBox->clear();
        viewDiffComboBox->addItem(
            QString("L%1 - R%2").arg(leftPagesIndex[currentIndex]+1).arg(rightPagesIndex[currentIndex]+1)
            );
        viewDiffComboBox->setCurrentIndex(0);
        viewDiffComboBox->blockSignals(false);
        saveButton->setEnabled(true);
        return;
    }

    if (_sessionMode == CompareSessionMode::AllPages) {
        int idx = viewDiffComboBox->currentIndex();
        if (idx > 0){
            viewDiffComboBox->setCurrentIndex(idx - 1);
            updateViews(idx - 1);
        }
    }
}


void MainWindow::nextPages()
{
    qDebug() << "nextPages: sessionMode=" << static_cast<int>(_sessionMode);
    qDebug() << "[nextPages] combo model ptr =" << viewDiffComboBox->model();

    if (_sessionMode == CompareSessionMode::SinglePage) {

        currentIndex++;

        if (currentIndex >= leftPagesIndex.size())
            currentIndex = leftPagesIndex.size() - 1;
        if (currentIndex >= rightPagesIndex.size())
            currentIndex = rightPagesIndex.size() - 1;

        showPage(leftPagesIndex[currentIndex], rightPagesIndex[currentIndex]);
        //
        // ★ viewDiffComboBox は「現在の比較ページ表示」だけ
        viewDiffComboBox->blockSignals(true);
        viewDiffComboBox->clear();
        viewDiffComboBox->addItem(
            QString("L%1 - R%2").arg(leftPagesIndex[currentIndex]+1).arg(rightPagesIndex[currentIndex]+1)
            );
        viewDiffComboBox->setCurrentIndex(0);
        viewDiffComboBox->blockSignals(false);
        saveButton->setEnabled(true);
        return;
    }

    if (_sessionMode == CompareSessionMode::AllPages) {
        qDebug() << "[nextPages] combo count =" << viewDiffComboBox->count();
        int idx = viewDiffComboBox->currentIndex();
        if (idx < viewDiffComboBox->count() - 1){
            viewDiffComboBox->setCurrentIndex(idx + 1);
            updateViews(idx + 1);
        }
    }
}

// 単ページ比較用
void MainWindow::compare()
{
    if (compareButton->text() == tr("&Cancel")) {
        cancel = true;
        compareButton->setText(tr("&Compare"));
        compareButton->setEnabled(true);
        return;
    }

    cancel = false;

    _startupParameters->setFile1(filename1LineEdit->text());
    m_pdf1 = getPdf(_startupParameters->file1());
    if (!m_pdf1.raw()) return;

    _startupParameters->setFile2(filename2LineEdit->text());
    m_pdf2 = getPdf(_startupParameters->file2());
    if (!m_pdf2.raw()) return;

    PdfDocument& pdf1 = m_pdf1;
    PdfDocument& pdf2 = m_pdf2;

    pdf1.setRenderHint(Poppler::Document::Antialiasing, true);
    pdf1.setRenderHint(Poppler::Document::TextAntialiasing, true);

    pdf2.setRenderHint(Poppler::Document::Antialiasing, true);
    pdf2.setRenderHint(Poppler::Document::TextAntialiasing, true);


    _sessionMode = CompareSessionMode::SinglePage;

    bool ok1, ok2;

    leftPagesIndex  = _startupParameters->parsePageRangeString(
        pages1LineEdit->text(),
        pdf1.pageCount(),
        &ok1);

    rightPagesIndex = _startupParameters->parsePageRangeString(
        pages2LineEdit->text(),
        pdf2.pageCount(),
        &ok2);

    // ★ 空なら 0 ページ扱い
    if (leftPagesIndex.isEmpty())  leftPagesIndex.append(0);
    if (rightPagesIndex.isEmpty()) rightPagesIndex.append(0);

    currentIndex = 0;

    int leftIndex  = leftPagesIndex[currentIndex];
    int rightIndex = rightPagesIndex[currentIndex];

    // ★ 単ページ比較では comparePrepareUi() を呼ばない
    // comparePrepareUi();

    QElapsedTimer timer;
    timer.start();

    //CompareEngine _engine;
    _engine.setDocuments(&pdf1, &pdf2);
    _engine.setComparisonMode(_startupParameters->comparisonMode());


    // ★ 単ページ比較
    PdfPage leftPage  = pdf1.page(leftIndex);
    PdfPage rightPage = pdf2.page(rightIndex);

    m_comparePageResult = _engine.comparePageDiff(leftPage, rightPage);

    //populatePixmapsDiff(m_comparePageResult);

    viewDiffComboBox->blockSignals(true);
    viewDiffComboBox->clear();
    viewDiffComboBox->addItem(QString("L%1 - R%2").arg(leftIndex+1).arg(rightIndex+1));
    viewDiffComboBox->setCurrentIndex(0);

    viewDiffComboBox->blockSignals(false);

    // ★ ViewRenderer にドキュメントを設定
    m_viewRenderer.setDocuments(pdf1, pdf2);
    m_viewRenderer.setPdfDrawMode(_startupParameters->pdfDrawMode());

    updateDpi();
    // ★ showPage を直接呼ぶ（updateViews は All Compare 用）
    showPage(leftIndex, rightIndex);

    // 実行時間表示
    if (timer.elapsed() > 1000)
        writeLine(tr("Completed in %1 seconds.")
                      .arg(timer.elapsed() / 1000.0, 0, 'f', 2));


    // ボタン状態
    compareButton->setText(tr("Single &Compare"));
    saveButton->setEnabled(true);
    //updateUiSinglePage(m_comparePageResult, timer.elapsed());
}



// 単ページ,全ページ表示用
void MainWindow::showPage(int page1Index, int page2Index)
{
    qDebug() << "showPage: sessionMode=" << static_cast<int>(_sessionMode);
    qDebug() << "showPage CALLED FROM:" << Q_FUNC_INFO;
    qDebug() << "showPage called";
    if (!m_pdf1.raw() || !m_pdf2.raw())
        return;

    PagePair pair(page1Index, page2Index);

    RenderResult r = m_viewRenderer.render(pair, m_dpi);

    page1Label->setPixmap(r.left);
    page2Label->setPixmap(r.right);

    // ★ 単ページ比較時だけステータスバーを更新する
    if (_sessionMode != CompareSessionMode::AllPages) {

        if (!r.pageCompareResult.hasVisualDiff && !r.pageCompareResult.hasTextDiff) {
            statusLabel->setText("0 differ 1/1 compared");
            writeLine(tr("This page appears to be the same."));
            const QString message1(
                tr("<p style='font-size: x-large; color: #33CCFF'>"
                   "Page %1 appears to be the same.</p>")
                    .arg(page1Index + 1)
                );
            const QString message2(
                tr("<p style='font-size: x-large; color: #33CCFF'>"
                   "Page %1 appears to be the same.</p>")
                    .arg(page2Index + 1)
                );
            page1Label->setText(message1);
            page2Label->setText(message2);
        } else {
            writeLine(tr("<font color=brown>Differences found on this page.</font>"));
            statusLabel->setText("1 differ 1/1 compared");
        }

        statusLabel->setText(
            tr("Showing page %1 ↔ %2")
                .arg(page1Index + 1)
                .arg(page2Index + 1)
            );
    }

    updateUi();
}



// 全ページ表示用
void MainWindow::updateViews(int index)
{
    qDebug() << "updateViews(" << index << ")";
    qDebug() << "updateViews: sessionMode=" << static_cast<int>(_sessionMode);
    qDebug() << "[updateViews] itemData =" << viewDiffComboBox->itemData(index);
    qDebug() << "[updateViews] combo model ptr =" << viewDiffComboBox->model();

    // index = -1 のときは ComboBox の現在値を使う
    if (index < 0)
        index = viewDiffComboBox->currentIndex();

    // PagePair を取得（ページ番号だけ）
    //PagePair pair = viewDiffComboBox->itemData(index).value<PagePair>();
    PagePair pair = viewDiffComboBox->itemData(index, Qt::UserRole).value<PagePair>();
    qDebug() << "pair.left=" << pair.left << " pair.right=" << pair.right;
    if (pair.isNull())
        return;

    // ★ FastVisual のときは 48dpi、Strict のときは 72/96/144dpi
    //double dpi = m_comparePageResult.usedDpi;
    // ViewRenderer に描画を委譲
    RenderResult r = m_viewRenderer.render(pair, m_dpi);

    // GUI に反映
    page1Label->setPixmap(r.left);
    page2Label->setPixmap(r.right);

}


void MainWindow::updateDpi()
{
    // FastVisual のときは DPI を固定（軽量化）
    if (currentCompareIndex == static_cast<CompareMode>(CompareMode::CompareFastVisual)) {
        m_dpi = 48.0;   // FastVisual 専用
        zoomSpinBox->setValue(67);
        zoomSpinBox->setEnabled(false);
    } else {
        double screenDpi = this->logicalDpiX();
        // ズームは百分率なので /100.0
        m_dpi = screenDpi * (zoomSpinBox->value() / 100.0);
        zoomSpinBox->setEnabled(true);
    }

    _engine.clearAllCaches();   // DPI が変わったらキャッシュ無効化

    //updateViews();              // 再描画
}


const QPair<QString, QString> MainWindow::cacheKeys(const int index,
        const PagePair &pair) const
{
    int comparisonMode;
    comparisonMode = static_cast<int>(currentShowCompareIndex);

    QString zoning;
    if (zoningGroupBox->isChecked())
        zoning = QString("%1:%2:%3").arg(columnsSpinBox->value())
                .arg(toleranceRSpinBox->value())
                .arg(toleranceYSpinBox->value());
    QString margins;
    if (marginsGroupBox->isChecked())
        margins = QString("%1:%2:%3:%4").arg(topMarginSpinBox->value())
                .arg(bottomMarginSpinBox->value())
                .arg(leftMarginSpinBox->value())
                .arg(rightMarginSpinBox->value());
    const QString key = QString("%1:%2:%3:%4:%5").arg(index)
            .arg(zoomSpinBox->value()).arg(comparisonMode).arg(zoning)
            .arg(margins);
    const QString key1 = QString("1:%1:%2:%3").arg(key).arg(pair.left)
            .arg(filename1LineEdit->text());
    const QString key2 = QString("2:%1:%2:%3").arg(key).arg(pair.right)
            .arg(filename2LineEdit->text());
    return qMakePair(key1, key2);
}




QRect MainWindow::pixelRectForMargins(const QSize &size)
{
    const int DPI = static_cast<int>(POINTS_PER_INCH *
                (zoomSpinBox->value() / 100.0));
    int top = pixelOffsetForPointValue(DPI, topMarginSpinBox->value());
    int left = pixelOffsetForPointValue(DPI, leftMarginSpinBox->value());
    int right = pixelOffsetForPointValue(DPI, rightMarginSpinBox->value());
    int bottom = pixelOffsetForPointValue(DPI,
            bottomMarginSpinBox->value());
    return QRect(QPoint(left, top),
                 QPoint(size.width() - right, size.height() - bottom));
}


void MainWindow::paintOnImage(const QPainterPath &path, QImage *image)
{
    QPen pen_(pen);
    QBrush brush_(brush);
    QColor color = pen.color();
    QSettings settings;
    const qreal Alpha = settings.value("Opacity", 13).toInt() / 100.0;
    color.setAlphaF(Alpha);
    pen_.setColor(color);
    brush_.setColor(color);

    QPainter painter(image);
    // ★ 改善：アンチエイリアスを強化
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // ★ 改善：高 DPI で線が細すぎる問題を解消
    const qreal dpiScale =
        image->dotsPerMeterX() / (72.0 * 39.37); // px per point
    pen_.setWidthF(qMax<qreal>(pen_.widthF(), dpiScale * pen_.widthF()));


    painter.setPen(pen_);
    painter.setBrush(brush_);

    const int SQUARE_SIZE = settings.value("SquareSize", 10).toInt();
    const double RULE_WIDTH = settings.value("RuleWidth", 1.5).toDouble();
    QRectF rect = path.boundingRect();
    if (rect.width() < SQUARE_SIZE && rect.height() < SQUARE_SIZE) {
        rect.setHeight(SQUARE_SIZE);
        rect.setWidth(SQUARE_SIZE);
        painter.drawRect(rect);
        if (!qFuzzyCompare(RULE_WIDTH, 0.0)) {
            // ★ 改善：縦線も DPI 対応
            QPen rulePen(pen_.color());
            rulePen.setWidthF(qMax<qreal>(1.0, dpiScale * RULE_WIDTH));
            painter.setPen(rulePen);
            painter.drawRect(0, rect.y(), RULE_WIDTH, rect.height());
        }
    }
    else {
        QPainterPath path_(path);
        path_.setFillRule(Qt::WindingFill);
        painter.drawPath(path_);
        if (!qFuzzyCompare(RULE_WIDTH, 0.0)) {
            QPen rulePen(pen.color());
            rulePen.setWidthF(qMax<qreal>(1.0, dpiScale * RULE_WIDTH));
            painter.setPen(rulePen);
            QList<QPolygonF> polygons = path_.toFillPolygons();
            foreach (const QPolygonF &polygon, polygons) {
                const QRectF rect = polygon.boundingRect();
                painter.drawRect(0, rect.y(), RULE_WIDTH, rect.height());
            }
        }
    }
    painter.end();
}


void MainWindow::closeEvent(QCloseEvent*)
{
    QSettings settings;
    settings.setValue("MainWindow/Geometry", saveGeometry());
    settings.setValue("MainWindow/State", saveState());
    settings.setValue("MainWindow/ControlDockArea",
                      static_cast<int>(controlDockArea));
    settings.setValue("MainWindow/ActionDockArea",
                      static_cast<int>(actionDockArea));
    settings.setValue("MainWindow/ZoningDockArea",
                      static_cast<int>(zoningDockArea));
    settings.setValue("MainWindow/MarginsDockArea",
                      static_cast<int>(marginsDockArea));
    settings.setValue("MainWindow/LogDockArea",
                      static_cast<int>(logDockArea));
    settings.setValue("MainWindow/ViewSplitter", splitter->saveState());
    settings.setValue("ShowToolTips", showToolTips);
    settings.setValue("CombineTextHighlighting", combineTextHighlighting);
    settings.setValue("Zoom", zoomSpinBox->value());
    settings.setValue("Columns", columnsSpinBox->value());
    settings.setValue("Tolerance/R", toleranceRSpinBox->value());
    settings.setValue("Tolerance/Y", toleranceYSpinBox->value());
    settings.setValue("Outline", pen);
    settings.setValue("Fill", brush);
    settings.setValue("InitialComparisonMode",
                      compareComboBox->currentIndex());
    settings.setValue("Margins/Exclude", marginsGroupBox->isChecked());
    settings.setValue("Margins/Left", leftMarginSpinBox->value());
    settings.setValue("Margins/Right", rightMarginSpinBox->value());
    settings.setValue("Margins/Top", topMarginSpinBox->value());
    settings.setValue("Margins/Bottom", bottomMarginSpinBox->value());
    QMainWindow::close();
}


bool MainWindow::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::ToolTip && !showToolTips)
        return true;
    return QMainWindow::eventFilter(object, event);
}

QString MainWindow::finalFileName(const QString &filename)
{
    return filename;
}

void MainWindow::setFiles1(const QStringList &filenames)
{
    if (filenames.count() && !filenames.at(0).isEmpty()) {
        setFile1(finalFileName(filenames.at(0)));
        if (filenames.count() > 1 && !filenames.at(1).isEmpty())
            setFile2(finalFileName(filenames.at(1)));
    }
}


void MainWindow::setFiles2(const QStringList &filenames)
{
    if (filenames.count() && !filenames.at(0).isEmpty()) {
        setFile2(finalFileName(filenames.at(0)));
        if (filenames.count() > 1 && !filenames.at(1).isEmpty())
            setFile1(finalFileName(filenames.at(1)));
    }
}


void MainWindow::setFile1(QString filename)
{
    if (filename.isEmpty())
        filename = QFileDialog::getOpenFileName(this,
                tr("%1 — Choose File #1").arg(AboutForm::ProgramName), currentPath,
                tr("PDF files (*.pdf)"));
    if (!filename.isEmpty()) {
        if (filename == filename2LineEdit->text()) {
            QMessageBox::warning(this, tr("%1 — Error").arg(AboutForm::ProgramName),
                    tr("Cannot compare a file to itself."));
            return;
        }
        filename1LineEdit->setText(filename);
        if (!filename2LineEdit->text().isEmpty())
            page1Label->setText(tr("<p style='font-size: xx-large;"
                    "color: #33CCFF'>%1: Click Compare<br>"
                    "or change File #2.</p>").arg(AboutForm::ProgramName));
        else
            page1Label->setText(tr("<p style='font-size: xx-large;"
                    "color: #33CCFF'>%1: Choose File #2.</p>").arg(AboutForm::ProgramName));
        page2Label->clear();
        updateUi();
        int page_count = writeFileInfo(filename);
        pages1LineEdit->setText(tr("1-%1").arg(page_count));
        currentPath = QFileInfo(filename).canonicalPath();
        setFile2Button->setFocus();
        if (filename2LineEdit->text().isEmpty())
            statusLabel->setText(tr("Choose second file"));
        else
            statusLabel->setText(tr("Ready to compare"));
    }
}


void MainWindow::setFile2(QString filename)
{
    if (filename.isEmpty())
        filename = QFileDialog::getOpenFileName(this,
                tr("%1 — Choose File #2").arg(AboutForm::ProgramName), currentPath,
                tr("PDF files (*.pdf)"));
    if (!filename.isEmpty()) {
        if (filename == filename1LineEdit->text()) {
            QMessageBox::warning(this, tr("%1 — Error").arg(AboutForm::ProgramName),
                    tr("Cannot compare a file to itself."));
            return;
        }
        filename2LineEdit->setText(filename);
        if (!filename1LineEdit->text().isEmpty())
            page2Label->setText(tr("<p style='font-size: xx-large;"
                    "color: #33CCFF'>%1: Click Compare<br>"
                    "or change File #1.</p>").arg(AboutForm::ProgramName));
        else
            page2Label->setText(tr("<p style='font-size: xx-large;"
                    "color: #33CCFF'>%1: Choose File #1.</p>").arg(AboutForm::ProgramName));
        page1Label->clear();
        updateUi();
        int page_count = writeFileInfo(filename);
        pages2LineEdit->setText(tr("1-%1").arg(page_count));
        currentPath = QFileInfo(filename).canonicalPath();
        compareButton->setFocus();
        if (filename1LineEdit->text().isEmpty())
            statusLabel->setText(tr("Choose first file"));
        else
            statusLabel->setText(tr("Ready to compare"));
    }
}


PdfDocument MainWindow::getPdf(const QString &filename)
{
    // Poppler::Document をロード
    std::unique_ptr<Poppler::Document> popplerDoc(
        Poppler::Document::load(filename)
        );

    if (!popplerDoc) {
        QMessageBox::critical(this,
                              tr("Error"),
                              tr("Cannot load '%1'.").arg(filename));
        return PdfDocument(nullptr, -1);   // 無効な PdfDocument
    }

    // docId を割り当てる（MainWindow 内で static カウンタ）
    static int g_docCounter = 1;
    int docId = g_docCounter++;

    // ★ PdfDocument は unique_ptr を受け取るので、そのまま move する
    PdfDocument pdf(std::move(popplerDoc), docId);

    // バッチモードでなければロックチェック
    if (!_startupParameters->isBatch()) {

        if (!pdf.raw()) {
            QMessageBox::warning(this,
                                 tr("%1 — Error").arg(AboutForm::ProgramName),
                                 tr("Cannot load '%1'.").arg(filename));
            return PdfDocument(nullptr, -1);
        }

        if (pdf.raw()->isLocked()) {
            QMessageBox::warning(this,
                                 tr("%1 — Error").arg(AboutForm::ProgramName),
                                 tr("Cannot read a locked PDF ('%1').").arg(filename));
            return PdfDocument(nullptr, -1);
        }
    }

    return pdf;
}

// pdfファイル情報取得 ページ数返却
int MainWindow::writeFileInfo(const QString &filename)
{
    int page_count = 0;

    // どちらの PDF を更新するか判定
    if (filename == filename1LineEdit->text()) {
        m_pdf1 = getPdf(filename);
    } else {
        m_pdf2 = getPdf(filename);
    }

    // 正しい PDF をローカル変数 pdf にセット
    PdfDocument &pdf = (filename == filename1LineEdit->text()) ? m_pdf1 : m_pdf2;

    // PDF が読み込めていない場合
    if (!pdf.raw())
        return page_count;

    // --- PDF 情報の表示 ---
    writeLine(tr("<b>%1</b>").arg(filename));

    for (const QString &key : pdf.raw()->infoKeys()) {
        if (key == "CreationDate" || key == "ModDate")
            continue;
        writeLine(tr("%1: %2.").arg(key).arg(pdf.raw()->info(key)));
    }

    QDateTime created  = pdf.raw()->date("CreationDate");
    QDateTime modified = pdf.raw()->date("ModDate");

    if (created != modified)
        writeLine(tr("Created: %1, last modified %2.")
                      .arg(created.toString())
                      .arg(modified.toString()));
    else
        writeLine(tr("Created: %1.").arg(created.toString()));

    // --- ページ数 ---
    page_count = pdf.raw()->numPages();
    writeLine(tr("Page count: %1.").arg(page_count));

    // --- ページサイズ（1ページ目） ---
    if (page_count > 0) {
        const double PointToMM = 0.3527777777;

        PdfPage page1 = pdf.page(0);
        auto raw = pdf.rawPage(page1.index());  // ★ Document から Page を取り直す

        if (raw) {
            QSize size = raw->pageSize();

            writeLine(tr("Page size: %1pt x %2pt (%3mm x %4mm).")
                          .arg(size.width()).arg(size.height())
                          .arg(qRound(size.width()  * PointToMM))
                          .arg(qRound(size.height() * PointToMM)));

            // マージン設定 UI の範囲をページサイズに合わせる
            topMarginSpinBox->setRange(0, (size.height() / 2) - 10);
            bottomMarginSpinBox->setRange(0, (size.height() / 2) - 10);
            leftMarginSpinBox->setRange(0, (size.width() / 2) - 10);
            rightMarginSpinBox->setRange(0, (size.width() / 2) - 10);
        }
    }

    return page_count;
}


void MainWindow::writeLine(const QString &text)
{
    logEdit->appendHtml(text);
    logEdit->ensureCursorVisible();
}


void MainWindow::writeError(const QString &text)
{
    logEdit->appendHtml(tr("<font color=red>%1</font>").arg(text));
    logEdit->ensureCursorVisible();
}


void MainWindow::on_compareModeComboBox_currentIndexChanged(int index)
{
    // 1. モードを更新
    currentCompareIndex = static_cast<CompareMode>(index);
    _startupParameters->setComparisonMode(static_cast<CompareMode>(index));
    _engine.setComparisonMode(static_cast<CompareMode>(index));
    _engine.clearAllCaches();
    // 2. UI を初期化しない（updateUi() / updateViews() を呼ばない）
    //    → これを呼ぶと結果が消える
    // ★ ファイルが両方セットされていないなら compare() しない
    if (filename1LineEdit->text().isEmpty() ||
        filename2LineEdit->text().isEmpty()) {
        return;
    }
    if (currentCompareIndex == CompareMode::CompareFastVisual) {
        zoomSpinBox->setValue(67);
        zoomSpinBox->setEnabled(false);
    }else{
        zoomSpinBox->setEnabled(true);
    }

    // 3. 即時再比較
    if (_sessionMode == CompareSessionMode::AllPages) {
        compareAllPages();
    } else {
        compare();
    }
}

void MainWindow::on_pdfDrawModeComboBox_currentIndexChanged(int index)
{
    // 1. CompareEngine に描画モードを設定
    _startupParameters->setPdfDrawMode(static_cast<PdfDrawMode>(index));

    // 2. updateUi() / updateViews() は呼ばない
    //    → 呼ぶと結果が消える
    // ★ ファイルが両方セットされていないなら compare() しない
    if (filename1LineEdit->text().isEmpty() ||
        filename2LineEdit->text().isEmpty()) {
        return;
    }

    // 3. 即時再コンペア
    if (_sessionMode == CompareSessionMode::AllPages) {
        compareAllPages();
    } else {
        compare();
    }
}

void MainWindow::on_viewDiffComboBox_changed(int index)
{
    //if (_isAllCompareRunning)
    //    return;   // ★ Cancel 中は絶対に動かさない

    updateViews(index);
    updateUi();
}


//使ってない？？
void MainWindow::populatePixmapsDiff(const ComparePageResult& pr)
{
    QImage leftImg  = pr.leftImage;
    QImage rightImg = pr.rightImage;

    if (leftImg.isNull() || rightImg.isNull())
        return;

    QPixmap leftDiff  = QPixmap::fromImage(leftImg);
    QPixmap rightDiff = QPixmap::fromImage(rightImg);

    QPainter pLeft(&leftDiff);
    QPainter pRight(&rightDiff);

    // アンチエイリアスは軽くON（塗りつぶしなので滑らかに）
    pLeft.setRenderHint(QPainter::Antialiasing, true);
    pRight.setRenderHint(QPainter::Antialiasing, true);

    // 枠線なし・淡い塗りつぶし
    pLeft.setPen(Qt::NoPen);
    pRight.setPen(Qt::NoPen);

    // ★ 昔の ConfrontaPDF のような「薄い赤」
    QColor diffColor(255, 0, 0, 60);  // RGBA(赤, 透明度60)
    pLeft.setBrush(diffColor);
    pRight.setBrush(diffColor);

    // mergedRects を塗りつぶし
    for (const QRectF &r : pr.mergedRects) {
        pLeft.drawRect(r);
        pRight.drawRect(r);
    }

    pLeft.end();
    pRight.end();

    page1Label->setPixmap(leftDiff);
    page2Label->setPixmap(rightDiff);

    page1Label->adjustSize();
    page2Label->adjustSize();

    qDebug() << "[populatePixmapsDiff] leftDiff null?" << leftDiff.isNull();
    qDebug() << "[populatePixmapsDiff] page1Label pixmap null?" << page1Label->pixmap().isNull();
}

void MainWindow::compareAllPages()
{
    qDebug() << "compareAllPages CALLED FROM:" << Q_FUNC_INFO;
    qDebug() << "caller:" << sender();
    if (_isAllCompareRunning) {
        qDebug() << "compareAllPages: blocked (already running)";
        return;
    }
    _isAllCompareRunning = true;
    qDebug() << "compareAllPages START: sessionMode=" << static_cast<int>(_sessionMode);
    compareButton->setText("Cancel");
    compareButton->setEnabled(true);
    _engine.cancelRequested = false;
    if (!m_pdf1.raw() || !m_pdf2.raw())
        return;

    updateDpi();
    _sessionMode = CompareSessionMode::AllPages;
    QElapsedTimer timer;
    timer.start();

    _engine.setDocuments(&m_pdf1, &m_pdf2);
    _engine.setComparisonMode(_startupParameters->comparisonMode());
    //engine.setDrawMode(_startupParameters->pdfDrawMode());



    //QList<int> pages1_index = getPageList(1, m_pdf1);
    //QList<int> pages2_index = getPageList(2, m_pdf2);
    QList<int> pages1_index = _startupParameters->parsePageRangeString
                              (pages1LineEdit->text(), m_pdf1.pageCount());
    QList<int> pages2_index = _startupParameters->parsePageRangeString
                              (pages2LineEdit->text(), m_pdf2.pageCount());

    //進捗ステータスバー
    _engine.progressCallback = [this](int current, int total) {
        statusLabel->setText(
            QString("Comparing %1 / %2").arg(current).arg(total)
            );
        QApplication::processEvents();   // ★ UI を更新
    };

    // ★ 全ページ数を決定
    //int total = qMin(m_pdf1.pageCount(), m_pdf2.pageCount());
    int total = qMin(pages1_index.count(), pages2_index.count());

    // ★ ComparePageResult を保持しない軽量版 compareDocuments を呼ぶ
    _compareResultsAll = _engine.compareDocuments(m_pdf1, m_pdf2, pages1_index, pages2_index, total);

    // ★ ここで Cancel を検知して UI を元に戻す
    if (_engine.cancelRequested) {
        _isAllCompareRunning = false;
        compareButton->setText("ALL Compare");
        compareButton->setDefaultAction(actCompareAll);
        compareButton->setEnabled(true);

        //statusLabel->setText("Cancelled.");
        return;   // ★ ここで抜けるのが重要
    }
    // ★ 差分ページ一覧を UI に反映
    compareUpdateUi(_compareResultsAll, timer.elapsed());

    // ★ 差分があれば最初の差分ページを表示
    if (_compareResultsAll.count() > 0) {
        const PagePair& first = _compareResultsAll.differences().first();
        showPage(first.left, first.right);  // 1-based → 0-based
    }
    _engine.progressCallback = nullptr;
    qDebug() << "compareAllPages END: sessionMode=" << static_cast<int>(_sessionMode);
    _isAllCompareRunning = false;
    compareButton->setText("ALL Compare");   // ★ 元の表示に戻す
    compareButton->setDefaultAction(actCompareAll);
    compareButton->setEnabled(true);
}



void MainWindow::comparePrepareUi()
{
    QApplication::setOverrideCursor(QCursor(Qt::WaitCursor));
    compareButton->setText(tr("&Cancel"));
    compareButton->setEnabled(true);
    compareButton->setFocus();
    //viewDiffComboBox->clear();
    //viewDiffComboBox->addItem(tr("(Not viewing)"));
    // ★ addItem() を使わず model を直接操作する
    QStandardItemModel* model =
        qobject_cast<QStandardItemModel*>(viewDiffComboBox->model());

    model->clear();  // まずクリア
    QStandardItem* item = new QStandardItem(tr("(Not viewing)"));
    model->appendRow(item);
    saveButton->setEnabled(false);
    statusLabel->setText(tr("Ready"));
    QApplication::processEvents();
}

// 全ページ比較用Ui更新
void MainWindow::compareUpdateUi(const CompareResults& results, int millisec)
{
    qDebug() << "compareUpdateUi() RUNNING";


    //viewDiffComboBox->clear();
    // ★ QComboBox::clear() を使わない（ビュー破壊を防ぐ）
    QStandardItemModel* model =
        qobject_cast<QStandardItemModel*>(viewDiffComboBox->model());
    model->clear();
    const QList<PagePair> &pairs = results.differences();
    const int differ = results.count();   // ★ 差分ページ数
    const int total  = results.total();   // ★ 比較したページ数

    if (!cancel) {

        // ★ 終了時間表示
        if (millisec > 1000) {
            writeLine(tr("Completed in %1 seconds.")
                          .arg(millisec / 1000.0, 0, 'f', 2));
        }

        // ★ 差分がある場合
        if (differ > 0) {

            for (const PagePair &pair : pairs) {
                QString label = tr("Page %1 ↔ %2")
                                    .arg(pair.left + 1)
                                    .arg(pair.right + 1);

                QStandardItem* item = new QStandardItem(label);
                item->setData(QVariant::fromValue(pair), Qt::UserRole);
                model->appendRow(item);
            }
            QSignalBlocker blocker(viewDiffComboBox);
            viewDiffComboBox->setCurrentIndex(0);

            writeLine(tr("<font color=brown>Files differ on %1 pages "
                         "(%2 page%3 compared).</font>")
                          .arg(differ)
                          .arg(total)
                          .arg(total == 1 ? tr(" was") : tr("s were")));

        }
        else {
            // ★ 差分なし
            writeLine(tr("The PDFs appear to be the same."));
            const QString message(
                tr("<p style='font-size: x-large; color: #33CCFF'>"
                   "%1: The PDFs appear to be the same.</p>")
                    .arg(AboutForm::ProgramName)
                );
            page1Label->setText(message);
            page2Label->setText(message);

            QStandardItem* item = new QStandardItem("(No differences)");
            PagePair dummy;
            dummy.left = -1;
            dummy.right = -1;
            item->setData(QVariant::fromValue(dummy));
            model->appendRow(item);

            viewDiffComboBox->setCurrentIndex(0);
        }
    }

    // ★ Compare ボタンを元に戻す
    compareButton->setText(tr("ALL &Compare"));

    // ★ ステータスバー
    if (differ == 1)
        statusLabel->setText(tr("1 differs %1/%2 compared").arg(total).arg(total));
    else
        statusLabel->setText(tr("%1 differ %2/%3 compared")
                                 .arg(differ).arg(total).arg(total));

    saveButton->setEnabled(true);

    //updateUi();

    if (!cancel)
        viewDiffComboBox->setFocus();

    QApplication::restoreOverrideCursor();
}



DifferenceType MainWindow::getTheDifference(const PdfPage& page1,
                                                    const PdfPage& page2)
{
    //① テキスト比較 テキスト内容が違えば → TextualDifference
    QRectF rect;
    auto raw1 = m_pdf1.rawPage(page1.index());
    auto raw2 = m_pdf2.rawPage(page2.index());
    if (marginsGroupBox->isChecked()){

        if (!raw1)
            rect = pointRectForMargins(raw1->pageSize());
    }
    bool split = (currentCompareIndex == CompareMode::CompareCharacters);
    const TextBoxList list1 = getTextBoxes(page1, rect, split);
    const TextBoxList list2 = getTextBoxes(page2, rect, split);
    if (list1.count() != list2.count())
        return DifferenceType::TextualDifference;

    for (int i = 0; i < list1.count(); ++i) {
        // 1. QSharedPointer が中身を持っているかチェック  isNull()
        if (!list1[i] || !list2[i]) continue;
        // 2. Poppler::TextBox 自体が壊れていないかチェック
        auto* box1 = list1[i]->raw();
        auto* box2 = list2[i]->raw();
        if (box1 && box2) {
            // 2. QSharedPointer 経由で text() を呼ぶ
            if (list1[i]->raw()->text() != list2[i]->raw()->text())
                return DifferenceType::TextualDifference;
        }
    }



//② 見た目（画像）比較 ページを画像としてレンダリング 画像が違えば → VisualDifference
//refactor prima di lanciare
    if (currentCompareIndex == CompareMode::CompareVisual) {
        int x = -1;
        int y = -1;
        int width = -1;
        int height = -1;

        if (marginsGroupBox->isChecked())
            computeImageOffsets(raw1->pageSize(), &x, &y, &width,
                    &height);
        QImage image1 = raw1->renderToImage(POINTS_PER_INCH,
                POINTS_PER_INCH, x, y, width, height);
        QImage image2 = raw2->renderToImage(POINTS_PER_INCH,
                POINTS_PER_INCH, x, y, width, height);

        if (image1.isNull() || image2.isNull()) return DifferenceType::VisualDifference;
        if (image1 != image2)
            return DifferenceType::VisualDifference;
    }
    return DifferenceType::NoDifference;
}


QRectF MainWindow::pointRectForMargins(const QSize &size)
{
    return rectForMargins(size.width(), size.height(),
            topMarginSpinBox->value(), bottomMarginSpinBox->value(),
            leftMarginSpinBox->value(), rightMarginSpinBox->value());
}


void MainWindow::computeImageOffsets(const QSize &size, int *x, int *y,
        int *width, int *height)
{
    const int DPI = static_cast<int>(POINTS_PER_INCH *
                (zoomSpinBox->value() / 100.0));
    *y = pixelOffsetForPointValue(DPI, topMarginSpinBox->value());
    *x = pixelOffsetForPointValue(DPI, leftMarginSpinBox->value());
    *width = pixelOffsetForPointValue(DPI, size.width() -
            (leftMarginSpinBox->value() + rightMarginSpinBox->value()));
    *height = pixelOffsetForPointValue(DPI, size.height() -
            (topMarginSpinBox->value() + bottomMarginSpinBox->value()));
}


void MainWindow::options()
{
    QSettings settings;
    qreal ruleWidth = settings.value("RuleWidth", 1.5).toDouble();
    int cacheSize = QPixmapCache::cacheLimit() / 1000;
    int alpha = settings.value("Opacity", 13).toInt();
    int squareSize = settings.value("SquareSize", 10).toInt();
    OptionsForm form(&pen, &brush, &ruleWidth, &showToolTips,
            &combineTextHighlighting, &cacheSize, &alpha, &squareSize,
            this);
    if (form.exec()) {
        settings.setValue("RuleWidth", ruleWidth);
        settings.setValue("CombineTextHighlighting",
                          combineTextHighlighting);
        settings.setValue("CacheSizeMB", cacheSize);
        settings.setValue("Opacity", alpha);
        settings.setValue("SquareSize", squareSize);
        QPixmapCache::clear();
        QPixmapCache::setCacheLimit(1000 * cacheSize);
        updateViews();
    }
}


void MainWindow::save()
{
    SaveForm form(currentPath, &saveFilename, &saveAll, &savePages, this);
    if (!form.exec())
        return;

    QString filename1 = filename1LineEdit->text();
    PdfDocument pdf1 = getPdf(filename1);
    if (!pdf1.raw())
        return;
    QString filename2 = filename2LineEdit->text();
    PdfDocument pdf2 = getPdf(filename2);
    if (!pdf2.raw())
        return;

    saveButton->setEnabled(false);
    QApplication::processEvents();

    const int originalIndex = viewDiffComboBox->currentIndex();
    int start = originalIndex;
    int end = originalIndex + 1;
    if (saveAll) {
        start = 0;
        end = viewDiffComboBox->count();
    }
    QString header;
    const QChar bullet(0x2022);
    if (savePages == SaveLeftPages)
        header = tr("%4 %1 %2 %1 %3").arg(bullet)
            .arg(filename1)
            .arg(QDate::currentDate().toString(Qt::ISODate)).arg(AboutForm::ProgramName);
    else if (savePages == SaveRightPages)
        header = tr("%4 %1 %2 %1 %3").arg(bullet)
            .arg(filename2)
            .arg(QDate::currentDate().toString(Qt::ISODate)).arg(AboutForm::ProgramName);
    else
        header = tr("%4 %1 %2 vs. %3 %1 %4").arg(bullet)
            .arg(filename1).arg(filename2)
            .arg(QDate::currentDate().toString(Qt::ISODate)).arg(AboutForm::ProgramName);
    if (saveFilename.toLower().endsWith(".pdf"))
        saveAsPdf(start, end, pdf1, pdf2, header);
    else
        saveAsImages(start, end, pdf1, pdf2, header);
    updateViews(originalIndex);
    if (saveFilename.toLower().endsWith(".pdf"))
        writeLine(tr("Saved %1").arg(saveFilename));
    saveButton->setEnabled(true);

}


void MainWindow::saveAsImages(const int start, const int end,
        PdfDocument &pdf1, PdfDocument &pdf2,
        const QString &header)
{

    PdfPage page1(pdf1.page(0));
    auto raw1 = pdf1.rawPage(page1.index());
    if (!raw1)
        return;

    PdfPage page2(pdf2.page(0));
    auto raw2 = pdf2.rawPage(page2.index());
    if (!raw2)
        return;
    int width = 2 * (savePages == SaveBothPages
            ? raw1->pageSize().width() + raw2->pageSize().width()
            : raw1->pageSize().width());
    const int y = fontMetrics().lineSpacing();
    const int height = (2 * raw1->pageSize().height()) - y;
    const int gap = 30;
    const QRect rect(0, 0, width, height);
    if (savePages == SaveBothPages)
        width = (width / 2) - gap;
    const QRect leftRect(0, y, width, height);
    const QRect rightRect(width + gap, y, width, height);
    int count = 0;
    QString imageFilename = saveFilename;
    int i = imageFilename.lastIndexOf(".");
    if (i > -1)
        imageFilename.insert(i, "-%1");
    else
        imageFilename += "-%1.png";
    for (int index = start; index < end; ++index) {
        QImage image(rect.size(), QImage::Format_ARGB32);
        QPainter painter(&image);
        painter.setRenderHints(QPainter::Antialiasing|
                QPainter::TextAntialiasing|QPainter::SmoothPixmapTransform);
        painter.setFont(QFont("Helvetica", 11));
        painter.setPen(Qt::darkCyan);
        painter.fillRect(rect, Qt::white);
        if (!paintSaveAs(&painter, index, pdf1, pdf2, header, rect,
                    leftRect, rightRect))
            continue;
        QString filename = imageFilename;
        filename = filename.arg(++count);
        if (image.save(filename))
            writeLine(tr("Saved %1").arg(filename));
        else
            writeLine(tr("Failed to save %1").arg(filename));
    }
}


void MainWindow::saveAsPdf(const int start, const int end,
        PdfDocument &pdf1, PdfDocument &pdf2,
        const QString &header)
{
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFileName(saveFilename);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setColorMode(QPrinter::Color);
    printer.setCreator(AboutForm::ProgramName);
    printer.setPageOrientation(savePages == SaveBothPages
            ? QPageLayout::Landscape : QPageLayout::Portrait);
    QPainter painter(&printer);
    painter.setRenderHints(QPainter::Antialiasing|
            QPainter::TextAntialiasing|QPainter::SmoothPixmapTransform);
    painter.setFont(QFont("Helvetica", 11));
    painter.setPen(Qt::darkCyan);
    const QRect rect(0, 0, painter.viewport().width(),
                        painter.fontMetrics().height());
    const int y = painter.fontMetrics().lineSpacing();
    const int height = painter.viewport().height() - y;
    const int gap = 30;
    int width = (painter.viewport().width() / 2) - gap;
    if (savePages != SaveBothPages)
        width = painter.viewport().width();
    const QRect leftRect(0, y, width, height);
    const QRect rightRect(width + gap, y, width, height);
    for (int index = start; index < end; ++index) {
        if (!paintSaveAs(&painter, index, pdf1, pdf2, header, rect,
                    leftRect, rightRect))
            continue;
        if (index + 1 < end)
            printer.newPage();
    }
}

bool MainWindow::paintSaveAs(QPainter *painter, const int index,
                             PdfDocument &pdf1, PdfDocument &pdf2,
                             const QString &header,
                             const QRectF &rect,
                             const QRectF &leftRect,
                             const QRectF &rightRect)
{
    // 1. PagePair を取得（オリジナルと同じ）
    PagePair pair;
    if (_sessionMode == CompareSessionMode::SinglePage) {
        pair.left  = leftPagesIndex[currentIndex];
        pair.right = rightPagesIndex[currentIndex];
    } else {
        pair = viewDiffComboBox->itemData(index).value<PagePair>();
    }
    if (pair.isNull())
        return false;

    // 2. PdfPage を取得
    PdfPage page1 = pdf1.page(pair.left);
    PdfPage page2 = pdf2.page(pair.right);
    if (!pdf1.rawPage(page1.index()) || !pdf2.rawPage(page2.index()))
        return false;

    // 3. GUI と同じキャッシュキーで pixmap を取得
    //    （オリジナルの cacheKeys + populatePixmaps と同じ役割）
    const QPair<QString, QString> keys =
        cacheKeys(index, pair);   // まだ残っているならそのまま使う

    const QPair<QPixmap, QPixmap> pixmaps =
        populatePixmaps(pdf1, page1,
                        pdf2, page2,
                        pair.hasVisualDifference,
                        keys.first, keys.second);

    // 4. ヘッダ描画
    painter->drawText(rect, header,
                      QTextOption(Qt::AlignHCenter | Qt::AlignTop));

    // 5. 画像を PDF / PNG に貼る（矩形はすでに画像に描かれている）
    if (savePages == SaveBothPages) {

        QRectF lr = resizeRect(leftRect, pixmaps.first.size());
        painter->drawPixmap(lr.toAlignedRect(), pixmaps.first);

        QRectF rr = resizeRect(rightRect, pixmaps.second.size());
        painter->drawPixmap(rr.toAlignedRect(), pixmaps.second);

        painter->drawRect(rightRect.adjusted(2.5, 2.5, 2.5, 2.5));

    } else if (savePages == SaveLeftPages) {

        QRectF lr = resizeRect(leftRect, pixmaps.first.size());
        painter->drawPixmap(lr.toAlignedRect(), pixmaps.first);

    } else { // SaveRightPages

        QRectF rr = resizeRect(leftRect, pixmaps.second.size());
        painter->drawPixmap(rr.toAlignedRect(), pixmaps.second);
    }

    painter->drawRect(leftRect.adjusted(2.5, 2.5, 2.5, 2.5));

    return true;
}

QPair<QPixmap, QPixmap> MainWindow::populatePixmaps(
    const PdfDocument &pdf1, const PdfPage &page1,
    const PdfDocument &pdf2, const PdfPage &page2,
    bool hasVisualDifference,
    const QString &key1, const QString &key2)
{
    QPixmap pixmap1;
    QPixmap pixmap2;

    // 1. キャッシュチェック（オリジナルと同じ）
    if (QPixmapCache::find(key1, &pixmap1) &&
        QPixmapCache::find(key2, &pixmap2)) {
        return qMakePair(pixmap1, pixmap2);
    }

    // 2. GUI と同じ DPI
    const double dpi = POINTS_PER_INCH * (zoomSpinBox->value() / 100.0);

    // 3. ViewRenderer にドキュメントをセット（重要）
    m_viewRenderer.setDocuments(pdf1, pdf2);

    // 4. PagePair を作る
    PagePair pair;
    pair.left  = page1.index();
    pair.right = page2.index();

    // 5. GUI と同じ描画モードでレンダリング
    RenderResult res = m_viewRenderer.render(pair, dpi);

    // 6. 左右の pixmap を取得
    pixmap1 = res.left;
    pixmap2 = res.right.isNull() ? QPixmap() : res.right;

    // 7. キャッシュに保存
    QPixmapCache::insert(key1, pixmap1);
    QPixmapCache::insert(key2, pixmap2);

    return qMakePair(pixmap1, pixmap2);
}




/*
bool MainWindow::paintSaveAs(QPainter *painter, const int index,
                             PdfDocument &pdf1, PdfDocument &pdf2,
                             const QString &header,
                             const QRectF &rect,
                             const QRectF &leftRect,
                             const QRectF &rightRect)
{
    // 1. PagePair を取得
    PagePair pair;
    if (_sessionMode == CompareSessionMode::SinglePage) {
        pair.left = leftPagesIndex[currentIndex];
        pair.right = rightPagesIndex[currentIndex];
    } else {
        pair = viewDiffComboBox->itemData(index).value<PagePair>();
    }
    if (pair.isNull())
        return false;

    // 2. PdfPage を取得
    PdfPage page1 = pdf1.page(pair.left);
    PdfPage page2 = pdf2.page(pair.right);
    if (!pdf1.rawPage(page1.index()) || !pdf2.rawPage(page2.index()))
        return false;

    // 3. GUI と同じ DPI
    const double dpi = POINTS_PER_INCH * (zoomSpinBox->value() / 100.0);

    // 4. CompareEngine
    _engine.setDocuments(&pdf1, &pdf2);
    _engine.setComparisonMode(_startupParameters->comparisonMode());

    ComparePageResult r = _engine.comparePageDiff(page1, page2, dpi);

    // 5. ヘッダ描画
    painter->drawText(rect, header,
                      QTextOption(Qt::AlignHCenter | Qt::AlignTop));

    // 6. 左右画像（GUI と同じ）
    QPixmap left  = QPixmap::fromImage(r.leftImage);
    QPixmap right = QPixmap::fromImage(r.rightImage);

    // 7. GUI と同じピクセル座標で矩形を描く（ここが最重要）
    {
        QPainter pl(&left);
        pl.setRenderHint(QPainter::Antialiasing, true);
        pl.setPen(Qt::NoPen);
        pl.setBrush(QColor(255, 0, 0, 80));

        for (const QRectF &rc : r.mergedRects) {
            QRect px = CompareEngine::rectPdfToPixelsFast(rc, dpi);
            pl.drawRect(px);
        }
    }
    {
        QPainter pr(&right);
        pr.setRenderHint(QPainter::Antialiasing, true);
        pr.setPen(Qt::NoPen);
        pr.setBrush(QColor(255, 0, 0, 80));

        for (const QRectF &rc : r.mergedRects) {
            QRect px = CompareEngine::rectPdfToPixelsFast(rc, dpi);
            pr.drawRect(px);
        }
    }

    // 8. PDF に貼る（画像と矩形が一体なのでズレない）
    if (savePages == SaveBothPages) {

        QRectF lr = resizeRect(leftRect, left.size());
        painter->drawPixmap(lr.toAlignedRect(), left);

        QRectF rr = resizeRect(rightRect, right.size());
        painter->drawPixmap(rr.toAlignedRect(), right);

        painter->drawRect(rightRect.adjusted(2.5, 2.5, 2.5, 2.5));

    } else if (savePages == SaveLeftPages) {

        QRectF lr = resizeRect(leftRect, left.size());
        painter->drawPixmap(lr.toAlignedRect(), left);

    } else { // SaveRightPages

        QRectF rr = resizeRect(leftRect, right.size());
        painter->drawPixmap(rr.toAlignedRect(), right);
    }

    painter->drawRect(leftRect.adjusted(2.5, 2.5, 2.5, 2.5));

    return true;
}*/

CompareResults MainWindow::compareAllPagesForCli()
{
    // DPI は GUI と同じロジック
    updateDpi();

    // CompareEngine にドキュメントと比較モードを設定
    _engine.setDocuments(&m_pdf1, &m_pdf2);
    _engine.setComparisonMode(_startupParameters->comparisonMode());

    // ★ ページ範囲：StartupParameters の設定を使う
    //QString range1 = _startupParameters->pagesString1();
    //QString range2 = _startupParameters->pagesString2();
    QString range1;
    QString range2;

    //if (range1.isEmpty())
        range1 = QString("1-%1").arg(m_pdf1.pageCount());
    //if (range2.isEmpty())
        range2 = QString("1-%1").arg(m_pdf2.pageCount());

    QList<int> pages1_index =
        _startupParameters->parsePageRangeString(range1, m_pdf1.pageCount());
    QList<int> pages2_index =
        _startupParameters->parsePageRangeString(range2, m_pdf2.pageCount());

    int total = qMin(pages1_index.count(), pages2_index.count());

    qInfo() << "pages1_index =" << pages1_index
            << "pages2_index =" << pages2_index
            << "total =" << total;

    // ★ 全ページ比較（GUI の ALL 比較と同じ）
    _compareResultsAll = _engine.compareDocuments(
        m_pdf1, m_pdf2,
        pages1_index, pages2_index,
        total
        );

    qInfo() << "compareAllPagesForCli: results.count() ="
            << _compareResultsAll.count();

    return _compareResultsAll;
}

bool MainWindow::saveAsPdfCli(const QString &filename1,
                              const QString &filename2,
                              const QString &outFile,
                              PdfDrawMode drawMode)
{
    if (!m_pdf1.raw() || !m_pdf2.raw()) {
        qWarning() << "PDFs not loaded.";
        return false;
    }

    const CompareResults &results = _compareResultsAll;

    if (results.count() == 0) {
        qInfo() << "No differences found.";
        return false;
    }

    // ★ GUI と同じ設定
    saveFilename = outFile;
    //savePages = _startupParameters->savePages();

    m_viewRenderer.setDocuments(m_pdf1, m_pdf2);
    //m_viewRenderer.setDrawMode(drawMode);

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFileName(outFile);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setColorMode(QPrinter::Color);
    printer.setCreator(AboutForm::ProgramName);
    printer.setPageOrientation(savePages == SaveBothPages
                                   ? QPageLayout::Landscape
                                   : QPageLayout::Portrait);

    QPainter painter(&printer);
    painter.setRenderHints(QPainter::Antialiasing |
                           QPainter::TextAntialiasing |
                           QPainter::SmoothPixmapTransform);

    painter.setFont(QFont("Helvetica", 11));
    painter.setPen(Qt::darkCyan);

    const QRect rect(0, 0, painter.viewport().width(),
                     painter.fontMetrics().height());
    const int y = painter.fontMetrics().lineSpacing();
    const int height = painter.viewport().height() - y;
    const int gap = 30;
    int width = (painter.viewport().width() / 2) - gap;
    if (savePages != SaveBothPages)
        width = painter.viewport().width();

    const QRect leftRect(0, y, width, height);
    const QRect rightRect(width + gap, y, width, height);

    const double dpi = POINTS_PER_INCH * (zoomSpinBox->value() / 100.0);

    // ★ 差分ページ一覧（CompareResults::_differences）を使う
    const QList<PagePair> &diffs = results.differences();

    for (int i = 0; i < diffs.count(); ++i) {

        const PagePair &pair = diffs.at(i);

        // ★ GUI と同じ描画（ViewRenderer）
        RenderResult rr = m_viewRenderer.render(pair, dpi);

        painter.drawText(rect, QFileInfo(outFile).fileName(),
                         QTextOption(Qt::AlignHCenter | Qt::AlignTop));

        if (savePages == SaveBothPages) {

            QRectF lr = resizeRect(leftRect, rr.left.size());
            painter.drawPixmap(lr.toAlignedRect(), rr.left);

            QRectF rr2 = resizeRect(rightRect, rr.right.size());
            painter.drawPixmap(rr2.toAlignedRect(), rr.right);

            painter.drawRect(rightRect.adjusted(2.5, 2.5, 2.5, 2.5));

        } else if (savePages == SaveLeftPages) {

            QRectF lr = resizeRect(leftRect, rr.left.size());
            painter.drawPixmap(lr.toAlignedRect(), rr.left);

        } else {

            QRectF rr2 = resizeRect(leftRect, rr.right.size());
            painter.drawPixmap(rr2.toAlignedRect(), rr.right);
        }

        painter.drawRect(leftRect.adjusted(2.5, 2.5, 2.5, 2.5));

        if (i + 1 < diffs.count())
            printer.newPage();
    }

    painter.end();
    return true;
}



/*
CompareResults MainWindow::compareAllPagesForCli()
{
    updateDpi();

    _engine.setDocuments(&m_pdf1, &m_pdf2);
    _engine.setComparisonMode(_startupParameters->comparisonMode());

    // ★ CLI では StartupParameters の値を使う
    QString range1 = QString("1-%1").arg(m_pdf1.pageCount());
    QString range2 = QString("1-%1").arg(m_pdf2.pageCount());
    QList<int> pages1_index = _startupParameters->parsePageRangeString(
        range1, m_pdf1.pageCount());

    QList<int> pages2_index = _startupParameters->parsePageRangeString(
        range2, m_pdf2.pageCount());

    qInfo() << "pages1_index =" << pages1_index << "pages2_index =" << pages2_index;

    int total = qMin(pages1_index.count(), pages2_index.count());

    _compareResultsAll = _engine.compareDocuments(
        m_pdf1, m_pdf2,
        pages1_index, pages2_index,
        total
        );
    return _compareResultsAll;
}


bool MainWindow::saveAsPdfCli(const QString &filename1, const QString &filename2,
                              const QString &outFile, PdfDrawMode drawMode)
{
    // PDF を読み込む
    // ★ MainWindow 内部の pdf1/pdf2 を使う
    if (!m_pdf1.raw() || !m_pdf2.raw()) {
        qWarning() << "PDFs not loaded in MainWindow.";
        return false;
    }

    // ページ数を決定
    int start = 0;
    int end = qMin(m_pdf1.raw()->numPages(), m_pdf2.raw()->numPages());
    if (end <= 0) {
        qWarning() << "No pages to compare.";
        return false;
    }
    // GUI 版 saveAsPdf() が使うメンバ変数を設定
    this->saveFilename = outFile;
    this->savePages = SaveBothPages;   // 左右比較

    // QPrinter を使って PDF を生成
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFileName(outFile);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setColorMode(QPrinter::Color);
    printer.setCreator(AboutForm::ProgramName);
    printer.setPageOrientation(QPageLayout::Landscape);

    QPainter painter(&printer);
    painter.setRenderHints(QPainter::Antialiasing |
                           QPainter::TextAntialiasing |
                           QPainter::SmoothPixmapTransform);

    // 描画領域の設定（GUI 版と同じ）
    painter.setFont(QFont("Helvetica", 11));
    painter.setPen(Qt::darkCyan);

    const QRect rect(0, 0, painter.viewport().width(),
                     painter.fontMetrics().height());
    const int y = painter.fontMetrics().lineSpacing();
    const int height = painter.viewport().height() - y;
    const int gap = 30;
    int width = (painter.viewport().width() / 2) - gap;

    const QRect leftRect(0, y, width, height);
    const QRect rightRect(width + gap, y, width, height);

    // ページごとに描画
    for (int index = start; index < end; ++index) {

        if (!paintSaveAs(&painter, index, m_pdf1, m_pdf2,
                         QFileInfo(outFile).fileName(),
                         rect, leftRect, rightRect)) {
            continue;
        }

        if (index + 1 < end)
            printer.newPage();
    }

    painter.end();
    return true;
}

*/

void MainWindow::help()
{
    if (!helpForm)
        helpForm = new HelpForm(language, this);
    helpForm->show();
    helpForm->raise();
    helpForm->activateWindow();
}


void MainWindow::about()
{
    if (!aboutForm)
        aboutForm = new AboutForm(this);
    aboutForm->show();
    aboutForm->raise();
    aboutForm->activateWindow();
}


void MainWindow::showZones()
{
    PagePair pair = viewDiffComboBox->itemData(
            viewDiffComboBox->currentIndex()).value<PagePair>();
    if (pair.isNull())
        return;
    QString filename1 = filename1LineEdit->text();
    PdfDocument pdf1 = getPdf(filename1);
    if (!pdf1.raw())
        return;
    bool split = (currentCompareIndex == CompareMode::CompareCharacters);


    PdfPage page1(pdf1.page(pair.left));
    auto raw1 = pdf1.rawPage(page1.index());
    if (!raw1)
        return;
    //const TextBoxList list1 = _engine.getTextBoxes(page1);
    const TextBoxList list1 = getTextBoxes(page1, QRectF(), split);
    showZones(raw1->pageSize().width(), list1, page1Label);

    QString filename2 = filename2LineEdit->text();
    PdfDocument pdf2 = getPdf(filename2);
    if (!pdf2.raw())
        return;
    //PdfPage page2(pdf2->page(pair.right).release());
    //auto pPtr2 = pdf2->page(pair.right);
    PdfPage page2(pdf2.page(pair.right));
    auto raw2 = pdf2.rawPage(page2.index());
    if (!raw2)
        return;
    //const TextBoxList list2 = _engine.getTextBoxes(page2);
    const TextBoxList list2 = getTextBoxes(page2, QRectF(), split);
    showZones(raw2->pageSize().width(), list2, page2Label);
}


void MainWindow::showZones(const int Width, const TextBoxList &list,
                           QLabel *label)
{
    if (!label || !label->pixmap() || label->pixmap().isNull())
        return;
    const bool ComparingWords = static_cast<CompareMode>(compareComboBox->currentIndex()) ==
                                CompareMode::CompareWords;
    TextItems items = ComparingWords ? getWords(list)
                                     : getCharacters(list);
    items.columnYxOrder(Width, toleranceYSpinBox->value(),
                        columnsSpinBox->value());
    QList<QPainterPath> paths = items.generateZones(Width,
            toleranceRSpinBox->value(), toleranceYSpinBox->value(),
            columnsSpinBox->value());
    const int DPI = static_cast<int>(POINTS_PER_INCH *
            (zoomSpinBox->value() / 100.0));
    QPixmap pixmap = label->pixmap().copy();
    QPainter painter(&pixmap);
    painter.setPen(Qt::green);
    for (int i = 0; i < paths.count(); ++i) {
        const QPainterPath &path = paths.at(i);
        QRectF rect = path.boundingRect();
        scaleRect(DPI, &rect);
        painter.drawRect(rect);
        painter.drawText(rect.x(), rect.y(), QString("#%1").arg(i + 1));
    }
    painter.end();
    label->setPixmap(pixmap);
}


void MainWindow::showMargins()
{
    if (leftMarginSpinBox->value() == 0 &&
        rightMarginSpinBox->value() == 0 &&
        topMarginSpinBox->value() == 0 &&
        bottomMarginSpinBox->value() == 0)
        return;
    showMargins(page1Label);
    showMargins(page2Label);
}


void MainWindow::showMargins(QLabel *label)
{
    if (!label || !label->pixmap() || label->pixmap().isNull())
        return;
    const int DPI = static_cast<int>(POINTS_PER_INCH *
                (zoomSpinBox->value() / 100.0));
    QPixmap pixmap = label->pixmap().copy();
    QPainter painter(&pixmap);
    painter.setPen(Qt::cyan);
    int left = leftMarginSpinBox->value();
    if (left) {
        const int x = pixelOffsetForPointValue(DPI, left);
        painter.drawLine(x, 0, x, pixmap.height());
    }
    int right = rightMarginSpinBox->value();
    if (right) {
        const int x = pixmap.width() -
            pixelOffsetForPointValue(DPI, right);
        painter.drawLine(x, 0, x, pixmap.height());
    }
    int top = topMarginSpinBox->value();
    if (top) {
        const int y = pixelOffsetForPointValue(DPI, top);
        painter.drawLine(0, y, pixmap.width(), y);
    }
    int bottom = bottomMarginSpinBox->value();
    if (bottom) {
        const int y = pixmap.height() -
            pixelOffsetForPointValue(DPI, bottom);
        painter.drawLine(0, y, pixmap.width(), y);
    }
    painter.end();
    label->setPixmap(pixmap);
}


void MainWindow::setAMargin(const QPoint &pos)
{
    if (!marginsGroupBox->isChecked() || !page1Label->pixmap() ||
        page1Label->pixmap().isNull())
        return;
    const int DPI = static_cast<int>(POINTS_PER_INCH *
                (zoomSpinBox->value() / 100.0));
    const QSize &size = page1Label->pixmap().size();
    int x = pos.x();
    int y = pos.y();
    const int HorizontalMiddle = size.width() / 2;
    const int TopOffset = size.height() / 3;
    const int BottomOffset = size.height() - TopOffset;
    const int VerticalMiddle = size.height() / 2;
    if (y > TopOffset && y < BottomOffset) { // Setting left or right
        if (x < HorizontalMiddle)
            leftMarginSpinBox->setValue(pointValueForPixelOffset(DPI, x));
        else
            rightMarginSpinBox->setValue(pointValueForPixelOffset(DPI,
                        (size.width() - x)));
    } else { // Setting top or bottom
        if (y < VerticalMiddle)
            topMarginSpinBox->setValue(pointValueForPixelOffset(DPI, y));
        else
            bottomMarginSpinBox->setValue(pointValueForPixelOffset(DPI,
                        (size.height() - y)));
    }
}

void MainWindow::setOverrideCursor()
{
    QApplication::setOverrideCursor(QCursor(Qt::WaitCursor));
}

void MainWindow::setRestoreCursor()
{
    QApplication::restoreOverrideCursor();
}

void MainWindow::processEvents()
{
    QApplication::processEvents();
}

void MainWindow::setStatusLabel(const QString &text)
{
    statusLabel->setText(text);
}

void MainWindow::messageBox(const QString &text)
{
    QMessageBox::warning(this, tr("%1 — Error").arg(AboutForm::ProgramName), text );
}


