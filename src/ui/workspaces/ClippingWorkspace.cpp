#include "ui/workspaces/ClippingWorkspace.h"

#include "app/Localization.h"
#include "core/clipping/ClippingAlgorithms.h"
#include "ui/CanvasWidget.h"
#include "ui/PlaybackBar.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLocale>
#include <QModelIndex>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace {

constexpr int kMinPolyVertices = 3;
constexpr int kMaxPolyVertices = 16;

QWidget* createClipLegendSwatch(const QString& colorHex,
                                  const QString& borderHex,
                                  const QString& text,
                                  QWidget* parent,
                                  QLabel** outLabel = nullptr)
{
    auto* item = new QWidget(parent);
    auto* layout = new QHBoxLayout(item);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    auto* swatch = new QFrame(item);
    swatch->setFixedSize(11, 11);
    swatch->setStyleSheet(
        QStringLiteral("background-color: %1; border: 1.5px solid %2; border-radius: 2px;")
            .arg(colorHex, borderHex));

    auto* label = new QLabel(text, item);
    label->setObjectName(QStringLiteral("legendText"));
    if (outLabel) {
        *outLabel = label;
    }

    layout->addWidget(swatch);
    layout->addWidget(label);
    return item;
}

QDoubleSpinBox* createCoordSpin(double minVal,
                                double maxVal,
                                double defaultVal,
                                double stepVal,
                                const QString& objectName,
                                QWidget* parent)
{
    auto* spin = new QDoubleSpinBox(parent);
    spin->setObjectName(objectName);
    spin->setLocale(QLocale::c());
    spin->setLayoutDirection(Qt::LeftToRight);
    spin->setRange(minVal, maxVal);
    spin->setDecimals(2);
    spin->setSingleStep(stepVal);
    spin->setValue(defaultVal);
    spin->setMinimumWidth(72);
    return spin;
}

QFrame* createWvMatrixBox(std::array<QLabel*, 9>& outCells, QLabel** outHeading, QWidget* parent)
{
    auto* box = new QFrame(parent);
    box->setObjectName(QStringLiteral("matrixPanel"));
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(8, 6, 8, 6);
    layout->setSpacing(4);

    auto* heading = new QLabel(ClippingWorkspace::tr("Window-to-Viewport Matrix M"), box);
    heading->setObjectName(QStringLiteral("matrixTitleLabel"));
    layout->addWidget(heading);
    if (outHeading) {
        *outHeading = heading;
    }

    auto* gridHost = new QWidget(box);
    gridHost->setLayoutDirection(Qt::LeftToRight);
    auto* grid = new QGridLayout(gridHost);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(2);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            auto* cell = new QLabel(QStringLiteral("0"), gridHost);
            cell->setObjectName(QStringLiteral("matrixCellLabel"));
            cell->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            cell->setMinimumWidth(34);
            grid->addWidget(cell, r, c);
            outCells[static_cast<std::size_t>(r * 3 + c)] = cell;
        }
    }
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 1);
    layout->addWidget(gridHost);
    return box;
}

void includePointInBounds(const Point2d& pt,
                          double& minX,
                          double& maxX,
                          double& minY,
                          double& maxY)
{
    minX = std::min(minX, pt.x);
    maxX = std::max(maxX, pt.x);
    minY = std::min(minY, pt.y);
    maxY = std::max(maxY, pt.y);
}

void includeRectInBounds(const Rect2d& r,
                         double& minX,
                         double& maxX,
                         double& minY,
                         double& maxY)
{
    if (!r.isValid()) {
        return;
    }
    minX = std::min(minX, r.xmin);
    maxX = std::max(maxX, r.xmax);
    minY = std::min(minY, r.ymin);
    maxY = std::max(maxY, r.ymax);
}

} // namespace

ClippingWorkspace::ClippingWorkspace(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("clippingWorkspace"));

    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(10);

    // Left panel: scrollable controls
    auto* leftScroll = new QScrollArea(this);
    leftScroll->setObjectName(QStringLiteral("clipLeftScroll"));
    leftScroll->setWidgetResizable(true);
    leftScroll->setFrameShape(QFrame::NoFrame);
    leftScroll->setFixedWidth(274);

    auto* leftContainer = new QWidget(leftScroll);
    leftContainer->setObjectName(QStringLiteral("clipLeftContainer"));
    auto* leftLayout = new QVBoxLayout(leftContainer);
    leftLayout->setContentsMargins(0, 0, 4, 0);
    leftLayout->setSpacing(8);

    // Card 1: Mode & Algorithm
    auto* modeCard = new QFrame(leftContainer);
    modeCard->setObjectName(QStringLiteral("clipModeCard"));
    auto* modeLayout = new QVBoxLayout(modeCard);
    modeLayout->setContentsMargins(10, 8, 10, 8);
    modeLayout->setSpacing(6);

    m_modeHeading = new QLabel(tr("Clipping & Viewing Mode"), modeCard);
    m_modeHeading->setObjectName(QStringLiteral("panelHeading"));
    modeLayout->addWidget(m_modeHeading);

    auto* modeRow = new QHBoxLayout();
    modeRow->setSpacing(6);
    m_modeLabel = new QLabel(tr("Mode:"), modeCard);
    m_modeLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_modeCombo = new QComboBox(modeCard);
    m_modeCombo->setObjectName(QStringLiteral("comboClipMode"));
    m_modeCombo->addItem(tr("Point Clipping"));
    m_modeCombo->addItem(tr("Line Clipping"));
    m_modeCombo->addItem(tr("Polygon Clipping"));
    m_modeCombo->addItem(tr("Window-to-Viewport"));
    m_modeCombo->setCurrentIndex(1); // Default to Line Clipping

    modeRow->addWidget(m_modeLabel);
    modeRow->addWidget(m_modeCombo, 1);
    modeLayout->addLayout(modeRow);

    m_lineAlgoRow = new QWidget(modeCard);
    auto* lineAlgoLayout = new QHBoxLayout(m_lineAlgoRow);
    lineAlgoLayout->setContentsMargins(0, 0, 0, 0);
    lineAlgoLayout->setSpacing(6);

    m_lineAlgoLabel = new QLabel(tr("Algorithm:"), m_lineAlgoRow);
    m_lineAlgoLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_lineAlgoCombo = new QComboBox(m_lineAlgoRow);
    m_lineAlgoCombo->setObjectName(QStringLiteral("comboLineClipAlgo"));
    m_lineAlgoCombo->addItem(tr("Cohen-Sutherland"));
    m_lineAlgoCombo->addItem(tr("Liang-Barsky"));

    lineAlgoLayout->addWidget(m_lineAlgoLabel);
    lineAlgoLayout->addWidget(m_lineAlgoCombo, 1);
    modeLayout->addWidget(m_lineAlgoRow);

    leftLayout->addWidget(modeCard);

    // Card 2: Shared Clipping Window
    auto* windowCard = new QFrame(leftContainer);
    windowCard->setObjectName(QStringLiteral("clipWindowCard"));
    auto* windowLayout = new QVBoxLayout(windowCard);
    windowLayout->setContentsMargins(10, 8, 10, 8);
    windowLayout->setSpacing(5);

    m_windowHeadingLabel = new QLabel(tr("Clipping Window"), windowCard);
    m_windowHeadingLabel->setObjectName(QStringLiteral("panelHeading"));
    windowLayout->addWidget(m_windowHeadingLabel);

    auto* winGrid = new QGridLayout();
    winGrid->setHorizontalSpacing(6);
    winGrid->setVerticalSpacing(4);

    m_winXMinSpin = createCoordSpin(-100.0, 100.0, -5.0, 1.0, QStringLiteral("spinWinXMin"), windowCard);
    m_winXMaxSpin = createCoordSpin(-100.0, 100.0, 5.0, 1.0, QStringLiteral("spinWinXMax"), windowCard);
    m_winYMinSpin = createCoordSpin(-100.0, 100.0, -5.0, 1.0, QStringLiteral("spinWinYMin"), windowCard);
    m_winYMaxSpin = createCoordSpin(-100.0, 100.0, 5.0, 1.0, QStringLiteral("spinWinYMax"), windowCard);

    m_winXMinLabel = new QLabel(tr("xmin:"), windowCard);
    m_winXMinLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_winXMaxLabel = new QLabel(tr("xmax:"), windowCard);
    m_winXMaxLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_winYMinLabel = new QLabel(tr("ymin:"), windowCard);
    m_winYMinLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_winYMaxLabel = new QLabel(tr("ymax:"), windowCard);
    m_winYMaxLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    winGrid->addWidget(m_winXMinLabel, 0, 0);
    winGrid->addWidget(m_winXMinSpin, 0, 1);
    winGrid->addWidget(m_winXMaxLabel, 0, 2);
    winGrid->addWidget(m_winXMaxSpin, 0, 3);
    winGrid->addWidget(m_winYMinLabel, 1, 0);
    winGrid->addWidget(m_winYMinSpin, 1, 1);
    winGrid->addWidget(m_winYMaxLabel, 1, 2);
    winGrid->addWidget(m_winYMaxSpin, 1, 3);
    winGrid->setColumnStretch(1, 1);
    winGrid->setColumnStretch(3, 1);
    windowLayout->addLayout(winGrid);

    m_windowValidationLabel = new QLabel(windowCard);
    m_windowValidationLabel->setObjectName(QStringLiteral("clipValidationLabel"));
    m_windowValidationLabel->setWordWrap(true);
    m_windowValidationLabel->setVisible(false);
    windowLayout->addWidget(m_windowValidationLabel);

    leftLayout->addWidget(windowCard);

    // Card 3: Mode-specific Inputs
    auto* inputCard = new QFrame(leftContainer);
    inputCard->setObjectName(QStringLiteral("clipInputCard"));
    auto* inputLayout = new QVBoxLayout(inputCard);
    inputLayout->setContentsMargins(10, 8, 10, 8);
    inputLayout->setSpacing(6);

    m_inputHeading = new QLabel(tr("Geometry Input"), inputCard);
    m_inputHeading->setObjectName(QStringLiteral("panelHeading"));
    inputLayout->addWidget(m_inputHeading);

    m_inputStack = new QStackedWidget(inputCard);
    m_inputStack->setObjectName(QStringLiteral("clipInputStack"));

    // Input Page 0: Point
    auto* pointPage = new QWidget(m_inputStack);
    auto* pointLayout = new QVBoxLayout(pointPage);
    pointLayout->setContentsMargins(0, 0, 0, 0);
    pointLayout->setSpacing(5);

    auto* pointExampleRow = new QHBoxLayout();
    pointExampleRow->setSpacing(6);
    m_pointExampleLabel = new QLabel(tr("Example:"), pointPage);
    m_pointExampleLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_pointExampleCombo = new QComboBox(pointPage);
    m_pointExampleCombo->setObjectName(QStringLiteral("comboPointClipExample"));
    m_pointExampleCombo->addItem(tr("Inside Point"));
    m_pointExampleCombo->addItem(tr("Outside Point"));
    m_pointExampleCombo->addItem(tr("Boundary Point"));
    m_pointExampleCombo->addItem(tr("Custom"));
    m_pointExampleCombo->setCurrentIndex(0);
    pointExampleRow->addWidget(m_pointExampleLabel);
    pointExampleRow->addWidget(m_pointExampleCombo, 1);
    pointLayout->addLayout(pointExampleRow);

    auto* pointGrid = new QGridLayout();
    pointGrid->setContentsMargins(0, 0, 0, 0);
    pointGrid->setHorizontalSpacing(6);
    pointGrid->setVerticalSpacing(4);
    m_pointXSpin = createCoordSpin(-100.0, 100.0, 2.0, 1.0, QStringLiteral("spinClipPointX"), pointPage);
    m_pointYSpin = createCoordSpin(-100.0, 100.0, 1.0, 1.0, QStringLiteral("spinClipPointY"), pointPage);
    m_pointXLabel = new QLabel(tr("P.x:"), pointPage);
    m_pointXLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_pointYLabel = new QLabel(tr("P.y:"), pointPage);
    m_pointYLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    pointGrid->addWidget(m_pointXLabel, 0, 0);
    pointGrid->addWidget(m_pointXSpin, 0, 1);
    pointGrid->addWidget(m_pointYLabel, 0, 2);
    pointGrid->addWidget(m_pointYSpin, 0, 3);
    pointGrid->setColumnStretch(1, 1);
    pointGrid->setColumnStretch(3, 1);
    pointLayout->addLayout(pointGrid);
    m_inputStack->addWidget(pointPage);

    // Input Page 1: Line
    auto* linePage = new QWidget(m_inputStack);
    auto* lineLayout = new QVBoxLayout(linePage);
    lineLayout->setContentsMargins(0, 0, 0, 0);
    lineLayout->setSpacing(5);

    auto* lineExampleRow = new QHBoxLayout();
    lineExampleRow->setSpacing(6);
    m_lineExampleLabel = new QLabel(tr("Example:"), linePage);
    m_lineExampleLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_lineExampleCombo = new QComboBox(linePage);
    m_lineExampleCombo->setObjectName(QStringLiteral("comboLineClipExample"));
    m_lineExampleCombo->addItem(tr("Crossing Segment"));
    m_lineExampleCombo->addItem(tr("Trivial Accept"));
    m_lineExampleCombo->addItem(tr("Trivial Reject"));
    m_lineExampleCombo->addItem(tr("Custom"));
    m_lineExampleCombo->setCurrentIndex(0);
    lineExampleRow->addWidget(m_lineExampleLabel);
    lineExampleRow->addWidget(m_lineExampleCombo, 1);
    lineLayout->addLayout(lineExampleRow);

    auto* lineGrid = new QGridLayout();
    lineGrid->setContentsMargins(0, 0, 0, 0);
    lineGrid->setHorizontalSpacing(6);
    lineGrid->setVerticalSpacing(4);
    m_lineX1Spin = createCoordSpin(-100.0, 100.0, -8.0, 1.0, QStringLiteral("spinClipX1"), linePage);
    m_lineY1Spin = createCoordSpin(-100.0, 100.0, 0.0, 1.0, QStringLiteral("spinClipY1"), linePage);
    m_lineX2Spin = createCoordSpin(-100.0, 100.0, 8.0, 1.0, QStringLiteral("spinClipX2"), linePage);
    m_lineY2Spin = createCoordSpin(-100.0, 100.0, 3.0, 1.0, QStringLiteral("spinClipY2"), linePage);
    m_lineX1Label = new QLabel(tr("x1:"), linePage);
    m_lineX1Label->setObjectName(QStringLiteral("inputFieldLabel"));
    m_lineY1Label = new QLabel(tr("y1:"), linePage);
    m_lineY1Label->setObjectName(QStringLiteral("inputFieldLabel"));
    m_lineX2Label = new QLabel(tr("x2:"), linePage);
    m_lineX2Label->setObjectName(QStringLiteral("inputFieldLabel"));
    m_lineY2Label = new QLabel(tr("y2:"), linePage);
    m_lineY2Label->setObjectName(QStringLiteral("inputFieldLabel"));
    lineGrid->addWidget(m_lineX1Label, 0, 0);
    lineGrid->addWidget(m_lineX1Spin, 0, 1);
    lineGrid->addWidget(m_lineY1Label, 0, 2);
    lineGrid->addWidget(m_lineY1Spin, 0, 3);
    lineGrid->addWidget(m_lineX2Label, 1, 0);
    lineGrid->addWidget(m_lineX2Spin, 1, 1);
    lineGrid->addWidget(m_lineY2Label, 1, 2);
    lineGrid->addWidget(m_lineY2Spin, 1, 3);
    lineGrid->setColumnStretch(1, 1);
    lineGrid->setColumnStretch(3, 1);
    lineLayout->addLayout(lineGrid);
    m_inputStack->addWidget(linePage);

    // Input Page 2: Polygon
    auto* polyPage = new QWidget(m_inputStack);
    auto* polyLayout = new QVBoxLayout(polyPage);
    polyLayout->setContentsMargins(0, 0, 0, 0);
    polyLayout->setSpacing(5);

    auto* polyPresetRow = new QHBoxLayout();
    polyPresetRow->setSpacing(6);
    m_polyPresetLabel = new QLabel(tr("Preset:"), polyPage);
    m_polyPresetLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_polyPresetCombo = new QComboBox(polyPage);
    m_polyPresetCombo->setObjectName(QStringLiteral("comboClipPolyPreset"));
    m_polyPresetCombo->addItem(tr("Triangle"));
    m_polyPresetCombo->addItem(tr("Diamond"));
    m_polyPresetCombo->addItem(tr("Rectangle"));
    m_polyPresetCombo->addItem(tr("Custom"));
    polyPresetRow->addWidget(m_polyPresetLabel);
    polyPresetRow->addWidget(m_polyPresetCombo, 1);
    polyLayout->addLayout(polyPresetRow);

    m_polyVertexTable = new QTableWidget(polyPage);
    m_polyVertexTable->setObjectName(QStringLiteral("vertexEditorTable"));
    m_polyVertexTable->setLocale(QLocale::c());
    m_polyVertexTable->setLayoutDirection(Qt::LeftToRight);
    m_polyVertexTable->setColumnCount(3);
    m_polyVertexTable->setHorizontalHeaderLabels({tr("Vertex"), tr("X"), tr("Y")});
    m_polyVertexTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_polyVertexTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_polyVertexTable->verticalHeader()->setVisible(false);
    m_polyVertexTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_polyVertexTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_polyVertexTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_polyVertexTable->setMinimumHeight(138);
    m_polyVertexTable->setMaximumHeight(168);
    polyLayout->addWidget(m_polyVertexTable);

    auto* polyBtnRow = new QHBoxLayout();
    polyBtnRow->setSpacing(6);
    m_addPolyVertexBtn = new QPushButton(tr("Add Vertex"), polyPage);
    m_addPolyVertexBtn->setObjectName(QStringLiteral("btnClipAddVertex"));
    m_addPolyVertexBtn->setCursor(Qt::PointingHandCursor);
    m_removePolyVertexBtn = new QPushButton(tr("Remove Vertex"), polyPage);
    m_removePolyVertexBtn->setObjectName(QStringLiteral("btnClipRemoveVertex"));
    m_removePolyVertexBtn->setCursor(Qt::PointingHandCursor);
    polyBtnRow->addWidget(m_addPolyVertexBtn, 1);
    polyBtnRow->addWidget(m_removePolyVertexBtn, 1);
    polyLayout->addLayout(polyBtnRow);
    m_inputStack->addWidget(polyPage);

    // Input Page 3: Window-to-Viewport
    auto* wvPage = new QWidget(m_inputStack);
    auto* wvLayout = new QVBoxLayout(wvPage);
    wvLayout->setContentsMargins(0, 0, 0, 0);
    wvLayout->setSpacing(5);

    m_vpTitleLabel = new QLabel(tr("Target Viewport"), wvPage);
    m_vpTitleLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    wvLayout->addWidget(m_vpTitleLabel);

    auto* vpGrid = new QGridLayout();
    vpGrid->setHorizontalSpacing(6);
    vpGrid->setVerticalSpacing(4);
    m_vpXMinSpin = createCoordSpin(-100.0, 200.0, 7.0, 1.0, QStringLiteral("spinVpXMin"), wvPage);
    m_vpXMaxSpin = createCoordSpin(-100.0, 200.0, 19.0, 1.0, QStringLiteral("spinVpXMax"), wvPage);
    m_vpYMinSpin = createCoordSpin(-100.0, 200.0, -3.0, 1.0, QStringLiteral("spinVpYMin"), wvPage);
    m_vpYMaxSpin = createCoordSpin(-100.0, 200.0, 3.0, 1.0, QStringLiteral("spinVpYMax"), wvPage);

    m_vpXMinLabel = new QLabel(tr("vxmin:"), wvPage);
    m_vpXMinLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_vpXMaxLabel = new QLabel(tr("vxmax:"), wvPage);
    m_vpXMaxLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_vpYMinLabel = new QLabel(tr("vymin:"), wvPage);
    m_vpYMinLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_vpYMaxLabel = new QLabel(tr("vymax:"), wvPage);
    m_vpYMaxLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    vpGrid->addWidget(m_vpXMinLabel, 0, 0);
    vpGrid->addWidget(m_vpXMinSpin, 0, 1);
    vpGrid->addWidget(m_vpXMaxLabel, 0, 2);
    vpGrid->addWidget(m_vpXMaxSpin, 0, 3);
    vpGrid->addWidget(m_vpYMinLabel, 1, 0);
    vpGrid->addWidget(m_vpYMinSpin, 1, 1);
    vpGrid->addWidget(m_vpYMaxLabel, 1, 2);
    vpGrid->addWidget(m_vpYMaxSpin, 1, 3);
    vpGrid->setColumnStretch(1, 1);
    vpGrid->setColumnStretch(3, 1);
    wvLayout->addLayout(vpGrid);

    auto* shapeRow = new QHBoxLayout();
    shapeRow->setSpacing(6);
    m_mapShapeLabel = new QLabel(tr("Shape:"), wvPage);
    m_mapShapeLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_mapShapeCombo = new QComboBox(wvPage);
    m_mapShapeCombo->setObjectName(QStringLiteral("comboWvShape"));
    m_mapShapeCombo->addItem(tr("Window Triangle"));
    m_mapShapeCombo->addItem(tr("Window Quad"));
    shapeRow->addWidget(m_mapShapeLabel);
    shapeRow->addWidget(m_mapShapeCombo, 1);
    wvLayout->addLayout(shapeRow);

    auto* ptRow = new QHBoxLayout();
    ptRow->setSpacing(6);
    m_mapPointXSpin = createCoordSpin(-100.0, 100.0, 0.0, 1.0, QStringLiteral("spinWvPointX"), wvPage);
    m_mapPointYSpin = createCoordSpin(-100.0, 100.0, 0.0, 1.0, QStringLiteral("spinWvPointY"), wvPage);
    m_mapPointXLabel = new QLabel(tr("Pt.x:"), wvPage);
    m_mapPointXLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_mapPointYLabel = new QLabel(tr("Pt.y:"), wvPage);
    m_mapPointYLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    ptRow->addWidget(m_mapPointXLabel);
    ptRow->addWidget(m_mapPointXSpin, 1);
    ptRow->addWidget(m_mapPointYLabel);
    ptRow->addWidget(m_mapPointYSpin, 1);
    wvLayout->addLayout(ptRow);

    m_inputStack->addWidget(wvPage);

    inputLayout->addWidget(m_inputStack);

    m_runBtn = new QPushButton(tr("Run Clipping"), inputCard);
    m_runBtn->setObjectName(QStringLiteral("btnRunClipping"));
    m_runBtn->setProperty("runAction", true);
    m_runBtn->setCursor(Qt::PointingHandCursor);
    inputLayout->addWidget(m_runBtn);

    leftLayout->addWidget(inputCard);
    leftLayout->addStretch(1);

    leftScroll->setWidget(leftContainer);
    rootLayout->addWidget(leftScroll);

    // Responsive right area: Canvas + PlaybackBar and Math Details + Tables
    m_rightScroll = new QScrollArea(this);
    m_rightScroll->setObjectName(QStringLiteral("clipRightScroll"));
    m_rightScroll->setWidgetResizable(true);
    m_rightScroll->setFrameShape(QFrame::NoFrame);

    auto* rightContainer = new QWidget(m_rightScroll);
    rightContainer->setObjectName(QStringLiteral("clipRightContainer"));
    m_rightGrid = new QGridLayout(rightContainer);
    m_rightGrid->setContentsMargins(0, 0, 2, 0);
    m_rightGrid->setHorizontalSpacing(10);
    m_rightGrid->setVerticalSpacing(10);

    // Center: Canvas + PlaybackBar
    m_canvasCard = new QFrame(rightContainer);
    m_canvasCard->setObjectName(QStringLiteral("demoCanvasCard"));
    m_canvasCard->setMinimumWidth(260);
    m_canvasCard->setMinimumHeight(310);
    auto* canvasLayout = new QVBoxLayout(m_canvasCard);
    canvasLayout->setContentsMargins(12, 10, 12, 12);
    canvasLayout->setSpacing(8);

    auto* canvasHeader = new QVBoxLayout();
    canvasHeader->setContentsMargins(0, 0, 0, 0);
    canvasHeader->setSpacing(4);

    m_canvasTitleLabel = new QLabel(tr("Clipping & Viewing Canvas"), m_canvasCard);
    m_canvasTitleLabel->setObjectName(QStringLiteral("panelHeading"));

    auto* legendRow = new QHBoxLayout();
    legendRow->setSpacing(6);
    legendRow->addWidget(createClipLegendSwatch(
        QStringLiteral("#E2E8F0"), QStringLiteral("#1E293B"), tr("Window"), m_canvasCard, &m_legendWindowLabel));
    legendRow->addWidget(createClipLegendSwatch(
        QStringLiteral("#93C5FD"), QStringLiteral("#2563EB"), tr("Original"), m_canvasCard, &m_legendOriginalLabel));
    legendRow->addWidget(createClipLegendSwatch(
        QStringLiteral("#5EEAD4"), QStringLiteral("#0F766E"), tr("Result"), m_canvasCard, &m_legendResultLabel));
    m_legendViewportSwatch = createClipLegendSwatch(
        QStringLiteral("#DDD6FE"), QStringLiteral("#7C3AED"), tr("Viewport"), m_canvasCard, &m_legendViewportLabel);
    legendRow->addWidget(m_legendViewportSwatch);
    m_legendIntersectionSwatch = createClipLegendSwatch(
        QStringLiteral("#FCD34D"), QStringLiteral("#D97706"), tr("Intersect"), m_canvasCard, &m_legendIntersectionLabel);
    legendRow->addWidget(m_legendIntersectionSwatch);
    legendRow->addStretch(1);

    canvasHeader->addWidget(m_canvasTitleLabel);
    canvasHeader->addLayout(legendRow);

    m_canvas = new CanvasWidget(m_canvasCard);
    m_canvas->setObjectName(QStringLiteral("clippingCanvas"));

    m_playbackBar = new PlaybackBar(m_canvasCard);

    canvasLayout->addLayout(canvasHeader);
    canvasLayout->addWidget(m_canvas, 1);
    canvasLayout->addWidget(m_playbackBar);

    // Right: Math Details + Step Explanation + Tables
    m_rightPanel = new QWidget(rightContainer);
    m_rightPanel->setMinimumWidth(286);
    auto* rightLayout = new QVBoxLayout(m_rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(8);

    auto* infoCard = new QFrame(m_rightPanel);
    infoCard->setObjectName(QStringLiteral("clipInfoCard"));
    auto* infoLayout = new QVBoxLayout(infoCard);
    infoLayout->setContentsMargins(12, 10, 12, 10);
    infoLayout->setSpacing(6);

    m_infoHeading = new QLabel(tr("Step & Math Inspection"), infoCard);
    m_infoHeading->setObjectName(QStringLiteral("panelHeading"));
    infoLayout->addWidget(m_infoHeading);

    m_summaryLabel = new QLabel(tr("Ready"), infoCard);
    m_summaryLabel->setObjectName(QStringLiteral("lblTraceSummary"));
    m_summaryLabel->setWordWrap(true);
    infoLayout->addWidget(m_summaryLabel);

    m_infoPrimaryLabel = new QLabel(infoCard);
    m_infoPrimaryLabel->setObjectName(QStringLiteral("lblClipMathPrimary"));
    m_infoPrimaryLabel->setProperty("infoValue", true);
    m_infoPrimaryLabel->setWordWrap(true);
    infoLayout->addWidget(m_infoPrimaryLabel);

    m_infoSecondaryLabel = new QLabel(infoCard);
    m_infoSecondaryLabel->setObjectName(QStringLiteral("infoKeyLabel"));
    m_infoSecondaryLabel->setWordWrap(true);
    infoLayout->addWidget(m_infoSecondaryLabel);

    m_matrixPanel = createWvMatrixBox(m_matrixCells, &m_wvMatrixHeading, infoCard);
    infoLayout->addWidget(m_matrixPanel);

    m_explanationLabel = new QLabel(infoCard);
    m_explanationLabel->setObjectName(QStringLiteral("lblStepExplanation"));
    m_explanationLabel->setWordWrap(true);
    m_explanationLabel->setMinimumHeight(44);
    infoLayout->addWidget(m_explanationLabel);

    rightLayout->addWidget(infoCard);

    auto* tableCard = new QFrame(m_rightPanel);
    tableCard->setObjectName(QStringLiteral("clipTableCard"));
    auto* tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(8, 8, 8, 8);
    tableLayout->setSpacing(6);

    m_tableHeading = new QLabel(tr("Trace Steps"), tableCard);
    m_tableHeading->setObjectName(QStringLiteral("panelHeading"));
    tableLayout->addWidget(m_tableHeading);

    m_stepTable = new QTableWidget(tableCard);
    m_stepTable->setObjectName(QStringLiteral("stepTable"));
    m_stepTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_stepTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_stepTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_stepTable->setAlternatingRowColors(true);
    m_stepTable->setWordWrap(false);
    m_stepTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_stepTable->setMinimumHeight(140);
    m_stepTable->verticalHeader()->setVisible(false);
    tableLayout->addWidget(m_stepTable, 1);

    m_detailHeadingLabel = new QLabel(tr("Details"), tableCard);
    m_detailHeadingLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    tableLayout->addWidget(m_detailHeadingLabel);

    m_detailTable = new QTableWidget(tableCard);
    m_detailTable->setObjectName(QStringLiteral("clipDetailTable"));
    m_detailTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_detailTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_detailTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_detailTable->setAlternatingRowColors(true);
    m_detailTable->setWordWrap(false);
    m_detailTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_detailTable->verticalHeader()->setVisible(false);
    m_detailTable->setMinimumHeight(140);
    m_detailTable->setMaximumHeight(200);
    tableLayout->addWidget(m_detailTable);

    rightLayout->addWidget(tableCard, 1);

    m_rightGrid->addWidget(m_canvasCard, 0, 0);
    m_rightGrid->addWidget(m_rightPanel, 0, 1);
    m_rightGrid->setColumnStretch(0, 4);
    m_rightGrid->setColumnStretch(1, 5);
    m_rightGrid->setRowStretch(0, 1);

    m_rightScroll->setWidget(rightContainer);
    rootLayout->addWidget(m_rightScroll, 1);

    // Connections
    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ClippingWorkspace::onModeChanged);
    connect(m_lineAlgoCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ClippingWorkspace::onLineAlgorithmChanged);
    connect(m_pointExampleCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ClippingWorkspace::onPointExampleSelected);
    connect(m_lineExampleCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ClippingWorkspace::onLineExampleSelected);
    connect(m_polyPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ClippingWorkspace::onPolyPresetChanged);
    connect(m_polyVertexTable, &QTableWidget::itemChanged,
            this, &ClippingWorkspace::onPolyVertexItemChanged);
    connect(m_addPolyVertexBtn, &QPushButton::clicked,
            this, &ClippingWorkspace::addPolygonVertex);
    connect(m_removePolyVertexBtn, &QPushButton::clicked,
            this, &ClippingWorkspace::removeSelectedPolygonVertex);
    connect(m_runBtn, &QPushButton::clicked,
            this, &ClippingWorkspace::runClipping);
    connect(m_playbackBar, &PlaybackBar::stepChanged,
            this, &ClippingWorkspace::onPlaybackStepChanged);
    if (QItemSelectionModel* selectionModel = m_stepTable->selectionModel()) {
        connect(selectionModel, &QItemSelectionModel::currentRowChanged, this,
                [this](const QModelIndex& current, const QModelIndex&) {
                    if (current.isValid()) {
                        selectStepFromTableRow(current.row());
                    }
                });
    }
    connect(m_stepTable, &QTableWidget::itemSelectionChanged, this, [this]() {
        const QItemSelectionModel* selectionModel = m_stepTable->selectionModel();
        if (!selectionModel) {
            return;
        }
        const QModelIndexList selectedRows = selectionModel->selectedRows();
        if (!selectedRows.isEmpty()) {
            selectStepFromTableRow(selectedRows.first().row());
        }
    });

    const std::array<QDoubleSpinBox*, 16> coordSpins = {
        m_winXMinSpin, m_winXMaxSpin, m_winYMinSpin, m_winYMaxSpin,
        m_pointXSpin, m_pointYSpin,
        m_lineX1Spin, m_lineY1Spin, m_lineX2Spin, m_lineY2Spin,
        m_vpXMinSpin, m_vpXMaxSpin, m_vpYMinSpin, m_vpYMaxSpin,
        m_mapPointXSpin, m_mapPointYSpin
    };
    for (QDoubleSpinBox* spin : coordSpins) {
        connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, &ClippingWorkspace::onInputModified);
    }
    connect(m_mapShapeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ClippingWorkspace::onInputModified);

    loadPolygonPreset(0);
    onModeChanged(m_modeCombo->currentIndex());
    runClipping();
}

CanvasWidget* ClippingWorkspace::canvas() const
{
    return m_canvas;
}

PlaybackBar* ClippingWorkspace::playbackBar() const
{
    return m_playbackBar;
}

QTableWidget* ClippingWorkspace::stepTable() const
{
    return m_stepTable;
}

QTableWidget* ClippingWorkspace::detailTable() const
{
    return m_detailTable;
}

ClippingWorkspace::Mode ClippingWorkspace::currentMode() const
{
    return m_mode;
}

ClipAlgorithm ClippingWorkspace::currentLineAlgorithm() const
{
    return m_lineAlgoCombo->currentIndex() == 1
        ? ClipAlgorithm::LiangBarsky
        : ClipAlgorithm::CohenSutherland;
}

Rect2d ClippingWorkspace::clipWindow() const
{
    return Rect2d{
        m_winXMinSpin->value(),
        m_winYMinSpin->value(),
        m_winXMaxSpin->value(),
        m_winYMaxSpin->value()
    };
}

Rect2d ClippingWorkspace::viewportRect() const
{
    return Rect2d{
        m_vpXMinSpin->value(),
        m_vpYMinSpin->value(),
        m_vpXMaxSpin->value(),
        m_vpYMaxSpin->value()
    };
}

const PointClipTrace& ClippingWorkspace::pointTrace() const
{
    return m_pointTrace;
}

const LineClipTrace& ClippingWorkspace::lineTrace() const
{
    return m_lineTrace;
}

const PolygonClipTrace& ClippingWorkspace::polygonTrace() const
{
    return m_polygonTrace;
}

const WindowViewportTrace& ClippingWorkspace::windowViewportTrace() const
{
    return m_wvTrace;
}

bool ClippingWorkspace::hasValidTrace() const
{
    return m_traceValid;
}

int ClippingWorkspace::currentStep() const
{
    return m_playbackBar->currentStep();
}

void ClippingWorkspace::setMode(int modeIndex)
{
    if (modeIndex >= 0 && modeIndex < m_modeCombo->count()) {
        m_modeCombo->setCurrentIndex(modeIndex);
    }
}

void ClippingWorkspace::onModeChanged(int index)
{
    m_mode = static_cast<Mode>(std::clamp(index, 0, 3));
    m_inputStack->setCurrentIndex(static_cast<int>(m_mode));
    m_lineAlgoRow->setVisible(m_mode == Mode::Line);
    m_matrixPanel->setVisible(m_mode == Mode::WindowToViewport);
    m_legendViewportSwatch->setVisible(m_mode == Mode::WindowToViewport);
    m_legendIntersectionSwatch->setVisible(m_mode == Mode::Line || m_mode == Mode::Polygon);

    const bool showDetails = (m_mode == Mode::Polygon || m_mode == Mode::WindowToViewport);
    m_detailHeadingLabel->setVisible(showDetails);
    m_detailTable->setVisible(showDetails);

    if (m_windowHeadingLabel) {
        m_windowHeadingLabel->setText(
            m_mode == Mode::WindowToViewport ? tr("World Window") : tr("Clipping Window"));
    }
    m_runBtn->setText(m_mode == Mode::WindowToViewport ? tr("Run Mapping") : tr("Run Clipping"));

    syncExampleCombosWithWindow();
    invalidateTrace();
    runClipping();
}

void ClippingWorkspace::onLineAlgorithmChanged(int /*index*/)
{
    if (m_mode == Mode::Line) {
        invalidateTrace();
        runClipping();
    }
}

void ClippingWorkspace::applyPointExamplePreset(int index)
{
    if (index < 0 || index >= 3) {
        return;
    }

    const QSignalBlocker bw1(m_winXMinSpin);
    const QSignalBlocker bw2(m_winXMaxSpin);
    const QSignalBlocker bw3(m_winYMinSpin);
    const QSignalBlocker bw4(m_winYMaxSpin);
    const QSignalBlocker bpx(m_pointXSpin);
    const QSignalBlocker bpy(m_pointYSpin);

    m_winXMinSpin->setValue(-5.0);
    m_winXMaxSpin->setValue(5.0);
    m_winYMinSpin->setValue(-5.0);
    m_winYMaxSpin->setValue(5.0);

    if (index == 0) {
        // Inside Point: (2, 1)
        m_pointXSpin->setValue(2.0);
        m_pointYSpin->setValue(1.0);
    } else if (index == 1) {
        // Outside Point: (-7, 2)
        m_pointXSpin->setValue(-7.0);
        m_pointYSpin->setValue(2.0);
    } else {
        // Boundary Point: (-5, 0) on Left boundary
        m_pointXSpin->setValue(-5.0);
        m_pointYSpin->setValue(0.0);
    }
}

void ClippingWorkspace::applyLineExamplePreset(int index)
{
    if (index < 0 || index >= 3) {
        return;
    }

    const QSignalBlocker bw1(m_winXMinSpin);
    const QSignalBlocker bw2(m_winXMaxSpin);
    const QSignalBlocker bw3(m_winYMinSpin);
    const QSignalBlocker bw4(m_winYMaxSpin);
    const QSignalBlocker bx1(m_lineX1Spin);
    const QSignalBlocker by1(m_lineY1Spin);
    const QSignalBlocker bx2(m_lineX2Spin);
    const QSignalBlocker by2(m_lineY2Spin);

    m_winXMinSpin->setValue(-5.0);
    m_winXMaxSpin->setValue(5.0);
    m_winYMinSpin->setValue(-5.0);
    m_winYMaxSpin->setValue(5.0);

    if (index == 0) {
        // Crossing Segment: (-8, 0) -> (8, 3)
        m_lineX1Spin->setValue(-8.0);
        m_lineY1Spin->setValue(0.0);
        m_lineX2Spin->setValue(8.0);
        m_lineY2Spin->setValue(3.0);
    } else if (index == 1) {
        // Trivial Accept: (-2, -1) -> (3, 4)
        m_lineX1Spin->setValue(-2.0);
        m_lineY1Spin->setValue(-1.0);
        m_lineX2Spin->setValue(3.0);
        m_lineY2Spin->setValue(4.0);
    } else {
        // Trivial Reject: (-8, 7) -> (-6, 9)
        m_lineX1Spin->setValue(-8.0);
        m_lineY1Spin->setValue(7.0);
        m_lineX2Spin->setValue(-6.0);
        m_lineY2Spin->setValue(9.0);
    }
}

void ClippingWorkspace::syncExampleCombosWithWindow()
{
    const bool isStandardWindow =
        std::abs(m_winXMinSpin->value() + 5.0) < 1e-6 &&
        std::abs(m_winXMaxSpin->value() - 5.0) < 1e-6 &&
        std::abs(m_winYMinSpin->value() + 5.0) < 1e-6 &&
        std::abs(m_winYMaxSpin->value() - 5.0) < 1e-6;

    if (!isStandardWindow) {
        if (m_mode == Mode::Point && m_pointExampleCombo && m_pointExampleCombo->currentIndex() != 3) {
            const QSignalBlocker blocker(m_pointExampleCombo);
            m_pointExampleCombo->setCurrentIndex(3);
        } else if (m_mode == Mode::Line && m_lineExampleCombo && m_lineExampleCombo->currentIndex() != 3) {
            const QSignalBlocker blocker(m_lineExampleCombo);
            m_lineExampleCombo->setCurrentIndex(3);
        }
    }
}

void ClippingWorkspace::onPointExampleSelected(int index)
{
    applyPointExamplePreset(index);
    updateWindowValidation();
    if (m_mode == Mode::Point) {
        invalidateTrace();
    }
}

void ClippingWorkspace::onLineExampleSelected(int index)
{
    applyLineExamplePreset(index);
    updateWindowValidation();
    if (m_mode == Mode::Line) {
        invalidateTrace();
    }
}

void ClippingWorkspace::onPolyPresetChanged(int index)
{
    if (index < 3) {
        loadPolygonPreset(index);
    }
    if (m_mode == Mode::Polygon) {
        invalidateTrace();
    }
}

void ClippingWorkspace::onPolyVertexItemChanged(QTableWidgetItem* item)
{
    if (!item) {
        return;
    }
    if (m_polyPresetCombo->currentIndex() != 3) {
        const QSignalBlocker blocker(m_polyPresetCombo);
        m_polyPresetCombo->setCurrentIndex(3);
    }
    if (m_mode == Mode::Polygon) {
        invalidateTrace();
    }
}

void ClippingWorkspace::onInputModified()
{
    if (m_mode == Mode::Point && m_pointExampleCombo && m_pointExampleCombo->currentIndex() != 3) {
        const QSignalBlocker blocker(m_pointExampleCombo);
        m_pointExampleCombo->setCurrentIndex(3); // Custom
    } else if (m_mode == Mode::Line && m_lineExampleCombo && m_lineExampleCombo->currentIndex() != 3) {
        const QSignalBlocker blocker(m_lineExampleCombo);
        m_lineExampleCombo->setCurrentIndex(3); // Custom
    }
    updateWindowValidation();
    invalidateTrace();
}

void ClippingWorkspace::addPolygonVertex()
{
    const int rowCount = m_polyVertexTable->rowCount();
    if (rowCount >= kMaxPolyVertices) {
        return;
    }

    const QSignalBlocker tableBlocker(m_polyVertexTable);
    const QSignalBlocker comboBlocker(m_polyPresetCombo);
    m_polyPresetCombo->setCurrentIndex(3);

    const int newRow = rowCount;
    m_polyVertexTable->insertRow(newRow);

    auto* labelItem = new QTableWidgetItem(QStringLiteral("V%1").arg(newRow));
    labelItem->setFlags(labelItem->flags() & ~Qt::ItemIsEditable);
    m_polyVertexTable->setItem(newRow, 0, labelItem);
    m_polyVertexTable->setItem(newRow, 1, new QTableWidgetItem(QStringLiteral("0.00")));
    m_polyVertexTable->setItem(newRow, 2, new QTableWidgetItem(QStringLiteral("0.00")));

    m_addPolyVertexBtn->setEnabled(m_polyVertexTable->rowCount() < kMaxPolyVertices);
    m_removePolyVertexBtn->setEnabled(m_polyVertexTable->rowCount() > kMinPolyVertices);
    invalidateTrace();
}

void ClippingWorkspace::removeSelectedPolygonVertex()
{
    const int rowCount = m_polyVertexTable->rowCount();
    if (rowCount <= kMinPolyVertices) {
        return;
    }

    int targetRow = m_polyVertexTable->currentRow();
    if (targetRow < 0 || targetRow >= rowCount) {
        targetRow = rowCount - 1;
    }

    const QSignalBlocker tableBlocker(m_polyVertexTable);
    const QSignalBlocker comboBlocker(m_polyPresetCombo);
    m_polyPresetCombo->setCurrentIndex(3);

    m_polyVertexTable->removeRow(targetRow);
    for (int r = 0; r < m_polyVertexTable->rowCount(); ++r) {
        if (auto* lbl = m_polyVertexTable->item(r, 0)) {
            lbl->setText(QStringLiteral("V%1").arg(r));
        }
    }

    m_addPolyVertexBtn->setEnabled(m_polyVertexTable->rowCount() < kMaxPolyVertices);
    m_removePolyVertexBtn->setEnabled(m_polyVertexTable->rowCount() > kMinPolyVertices);
    invalidateTrace();
}

void ClippingWorkspace::loadPolygonPreset(int presetIndex)
{
    Polygon2d poly;
    if (presetIndex == 0) {
        // Triangle crossing multiple boundaries of [-5, 5]^2
        poly = {{-7.0, -2.0}, {2.0, 8.0}, {8.0, -1.0}};
    } else if (presetIndex == 1) {
        // Diamond protruding beyond all 4 boundaries of [-5, 5]^2
        poly = {{0.0, 7.0}, {7.0, 0.0}, {0.0, -7.0}, {-7.0, 0.0}};
    } else {
        // Partially overlapping rectangle
        poly = {{-7.0, -3.0}, {3.0, -3.0}, {3.0, 7.0}, {-7.0, 7.0}};
    }
    setPolygonInEditor(poly);
}

void ClippingWorkspace::setPolygonInEditor(const Polygon2d& polygon)
{
    const QSignalBlocker blocker(m_polyVertexTable);
    m_polyVertexTable->setRowCount(0);
    m_polyVertexTable->setRowCount(static_cast<int>(polygon.size()));
    for (int r = 0; r < static_cast<int>(polygon.size()); ++r) {
        const Point2d& pt = polygon[static_cast<std::size_t>(r)];
        auto* labelItem = new QTableWidgetItem(QStringLiteral("V%1").arg(r));
        labelItem->setFlags(labelItem->flags() & ~Qt::ItemIsEditable);
        m_polyVertexTable->setItem(r, 0, labelItem);
        m_polyVertexTable->setItem(r, 1, new QTableWidgetItem(formatNum(pt.x)));
        m_polyVertexTable->setItem(r, 2, new QTableWidgetItem(formatNum(pt.y)));
    }
    m_addPolyVertexBtn->setEnabled(m_polyVertexTable->rowCount() < kMaxPolyVertices);
    m_removePolyVertexBtn->setEnabled(m_polyVertexTable->rowCount() > kMinPolyVertices);
}

Polygon2d ClippingWorkspace::readPolygonFromEditor(bool* ok) const
{
    Polygon2d poly;
    const int rows = m_polyVertexTable->rowCount();
    poly.reserve(static_cast<std::size_t>(rows));
    bool allValid = (rows >= kMinPolyVertices);

    for (int r = 0; r < rows; ++r) {
        const auto* xItem = m_polyVertexTable->item(r, 1);
        const auto* yItem = m_polyVertexTable->item(r, 2);
        bool xOk = false;
        bool yOk = false;
        const double x = xItem ? xItem->text().trimmed().toDouble(&xOk) : 0.0;
        const double y = yItem ? yItem->text().trimmed().toDouble(&yOk) : 0.0;
        if (!xOk || !yOk || !std::isfinite(x) || !std::isfinite(y)) {
            allValid = false;
            break;
        }
        poly.push_back(Point2d{x, y});
    }

    if (ok) {
        *ok = allValid;
    }
    return allValid ? poly : Polygon2d{};
}

Polygon2d ClippingWorkspace::windowPolygonForMapping() const
{
    const Rect2d win = clipWindow();
    const double cx = 0.5 * (win.xmin + win.xmax);
    const double cy = 0.5 * (win.ymin + win.ymax);
    const double w = win.width();
    const double h = win.height();

    if (m_mapShapeCombo->currentIndex() == 1) {
        // Window Quad inside window
        return {
            {win.xmin + 0.15 * w, win.ymin + 0.15 * h},
            {win.xmin + 0.85 * w, win.ymin + 0.25 * h},
            {win.xmin + 0.70 * w, win.ymin + 0.85 * h},
            {win.xmin + 0.20 * w, win.ymin + 0.75 * h},
        };
    }

    // Window Triangle inside window
    return {
        {win.xmin + 0.20 * w, win.ymin + 0.20 * h},
        {win.xmin + 0.85 * w, cy},
        {cx, win.ymin + 0.85 * h},
    };
}

void ClippingWorkspace::updateWindowValidation()
{
    const Rect2d win = clipWindow();
    const bool winOk = win.isValid();
    bool vpOk = true;
    if (m_mode == Mode::WindowToViewport) {
        vpOk = viewportRect().isValid();
    }

    if (!winOk) {
        m_windowValidationLabel->setText(tr("Invalid clipping window: require xmin < xmax and ymin < ymax."));
        m_windowValidationLabel->setVisible(true);
        m_runBtn->setEnabled(false);
    } else if (!vpOk) {
        m_windowValidationLabel->setText(tr("Invalid viewport: require xv_min < xv_max and yv_min < yv_max."));
        m_windowValidationLabel->setVisible(true);
        m_runBtn->setEnabled(false);
    } else {
        m_windowValidationLabel->clear();
        m_windowValidationLabel->setVisible(false);
        m_runBtn->setEnabled(true);
    }
}

void ClippingWorkspace::invalidateTrace()
{
    m_traceValid = false;
    m_invalidPolygonError = false;
    m_playbackBar->pause();
    m_playbackBar->setStepCount(0);
    {
        const QSignalBlocker tableBlocker(m_stepTable);
        const QSignalBlocker selBlocker(m_stepTable->selectionModel());
        m_stepTable->setRowCount(0);
    }
    m_detailTable->setRowCount(0);
    updateCanvasIdlePreview();
}

void ClippingWorkspace::updateCanvasIdlePreview()
{
    m_canvas->clearClippingOverlays();
    m_canvas->setWorldBounds(computeWorldBounds());

    const Rect2d win = clipWindow();
    if (win.isValid()) {
        m_canvas->setClipWindow(win, ClipBoundary::None);
    }

    switch (m_mode) {
    case Mode::Point: {
        m_canvas->setClipPoint(Point2d{m_pointXSpin->value(), m_pointYSpin->value()}, std::nullopt);
        m_summaryLabel->setText(tr("Input modified. Click Run Clipping to evaluate point bounds."));
        m_infoPrimaryLabel->clear();
        m_infoSecondaryLabel->clear();
        m_explanationLabel->setText(tr("Bounds check: xmin <= x <= xmax and ymin <= y <= ymax."));
        break;
    }
    case Mode::Line: {
        m_canvas->setOriginalSegment(
            Point2d{m_lineX1Spin->value(), m_lineY1Spin->value()},
            Point2d{m_lineX2Spin->value(), m_lineY2Spin->value()});
        m_summaryLabel->setText(tr("Input modified. Click Run Clipping to generate step trace."));
        m_infoPrimaryLabel->clear();
        m_infoSecondaryLabel->clear();
        m_explanationLabel->setText(tr("Click Run Clipping to compute the line clipping steps."));
        break;
    }
    case Mode::Polygon: {
        bool polyOk = false;
        const Polygon2d poly = readPolygonFromEditor(&polyOk);
        if (polyOk) {
            m_canvas->setOriginalPolygon(poly);
        }
        m_summaryLabel->setText(tr("Input modified. Click Run Clipping to run Sutherland-Hodgman."));
        m_infoPrimaryLabel->clear();
        m_infoSecondaryLabel->clear();
        m_explanationLabel->setText(tr("Click Run Clipping to step through Left, Right, Bottom, Top passes."));
        break;
    }
    case Mode::WindowToViewport: {
        const Rect2d vp = viewportRect();
        if (vp.isValid()) {
            m_canvas->setViewportWindow(vp);
        }
        m_canvas->setOriginalPolygon(windowPolygonForMapping());
        m_canvas->setClipPoint(Point2d{m_mapPointXSpin->value(), m_mapPointYSpin->value()}, std::nullopt);
        m_summaryLabel->setText(tr("Input modified. Click Run Mapping to compute matrix and mapped coordinates."));
        m_infoPrimaryLabel->clear();
        m_infoSecondaryLabel->clear();
        updateMatrixGrid(Matrix3x3::identity());
        m_explanationLabel->setText(tr("Click Run Mapping to apply window-to-viewport scaling and translation."));
        break;
    }
    }
}

void ClippingWorkspace::runClipping()
{
    updateWindowValidation();
    if (!m_runBtn->isEnabled()) {
        return;
    }

    m_invalidPolygonError = false;
    const Rect2d win = clipWindow();
    m_playbackBar->pause();

    switch (m_mode) {
    case Mode::Point: {
        const Point2d pt{m_pointXSpin->value(), m_pointYSpin->value()};
        m_pointTrace = ClippingAlgorithms::clipPoint(pt, win);
        if (!m_pointTrace.isValid()) {
            m_traceValid = false;
            return;
        }
        m_traceValid = true;
        populatePointStepTable();
        m_playbackBar->setStepCount(1);
        applyStepToUi(0);
        break;
    }
    case Mode::Line: {
        const Point2d p1{m_lineX1Spin->value(), m_lineY1Spin->value()};
        const Point2d p2{m_lineX2Spin->value(), m_lineY2Spin->value()};
        if (currentLineAlgorithm() == ClipAlgorithm::LiangBarsky) {
            m_lineTrace = ClippingAlgorithms::clipLineLiangBarsky(p1, p2, win);
        } else {
            m_lineTrace = ClippingAlgorithms::clipLineCohenSutherland(p1, p2, win);
        }
        if (!m_lineTrace.isValid()) {
            m_traceValid = false;
            return;
        }
        m_traceValid = true;
        populateLineStepTable();
        m_playbackBar->setStepCount(m_lineTrace.stepCount());
        applyStepToUi(0);
        break;
    }
    case Mode::Polygon: {
        bool polyOk = false;
        const Polygon2d poly = readPolygonFromEditor(&polyOk);
        if (!polyOk) {
            m_summaryLabel->setText(tr("Invalid polygon vertex table values."));
            m_invalidPolygonError = true;
            m_traceValid = false;
            return;
        }
        m_polygonTrace = ClippingAlgorithms::clipPolygonSutherlandHodgman(poly, win);
        if (!m_polygonTrace.isValid()) {
            m_traceValid = false;
            return;
        }
        m_traceValid = true;
        populatePolygonStepTable();
        m_playbackBar->setStepCount(m_polygonTrace.stepCount());
        applyStepToUi(0);
        break;
    }
    case Mode::WindowToViewport: {
        const Rect2d vp = viewportRect();
        const Polygon2d winPoly = windowPolygonForMapping();
        const Point2d winPt{m_mapPointXSpin->value(), m_mapPointYSpin->value()};
        m_wvTrace = ClippingAlgorithms::mapWindowToViewport(win, vp, winPoly, winPt);
        if (!m_wvTrace.isValid()) {
            m_traceValid = false;
            return;
        }
        m_traceValid = true;
        populateWindowViewportTables();
        m_playbackBar->setStepCount(2);
        applyStepToUi(0);
        break;
    }
    }
}

void ClippingWorkspace::onPlaybackStepChanged(int index)
{
    if (!m_traceValid) {
        return;
    }
    applyStepToUi(index);
}

void ClippingWorkspace::selectStepFromTableRow(int row)
{
    if (!m_traceValid || row < 0 || row >= m_playbackBar->stepCount()) {
        return;
    }
    if (m_mode != Mode::Line && m_mode != Mode::Polygon && m_mode != Mode::WindowToViewport) {
        return;
    }
    if (row == m_playbackBar->currentStep()) {
        return;
    }
    m_playbackBar->setCurrentStep(row);
}

void ClippingWorkspace::syncStepTableSelection(int row)
{
    if (row < 0 || row >= m_stepTable->rowCount()) {
        return;
    }

    const QSignalBlocker tableBlocker(m_stepTable);
    const QSignalBlocker selBlocker(m_stepTable->selectionModel());
    const int colCount = m_stepTable->columnCount();
    const int col = (colCount > 0) ? std::clamp(m_stepTable->currentColumn(), 0, colCount - 1) : 0;

    if (m_stepTable->currentRow() != row ||
        (m_stepTable->selectionModel() && !m_stepTable->selectionModel()->isRowSelected(row))) {
        m_stepTable->setCurrentCell(row, col, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }

    if (QTableWidgetItem* item = m_stepTable->item(row, 0)) {
        m_stepTable->scrollToItem(item);
    }
}

void ClippingWorkspace::applyStepToUi(int index)
{
    m_canvas->clearClippingOverlays();
    m_canvas->setWorldBounds(computeWorldBounds());

    if (m_mode == Mode::Point) {
        m_canvas->setClipWindow(m_pointTrace.window, ClipBoundary::None);
        m_canvas->setClipPoint(m_pointTrace.point, m_pointTrace.accepted);

        m_summaryLabel->setText(
            m_pointTrace.accepted
                ? tr("Result: ACCEPTED inside clipping window")
                : tr("Result: REJECTED outside clipping window"));
        m_infoPrimaryLabel->setText(
            tr("Point P = (%1, %2) -> %3")
                .arg(formatNum(m_pointTrace.point.x),
                     formatNum(m_pointTrace.point.y),
                     m_pointTrace.accepted ? tr("Inside") : tr("Outside")));
        m_infoSecondaryLabel->setText(
            tr("X in [%1, %2]: %3  |  Y in [%4, %5]: %6")
                .arg(formatNum(m_pointTrace.window.xmin),
                     formatNum(m_pointTrace.window.xmax),
                     m_pointTrace.xInside ? tr("True") : tr("False"),
                     formatNum(m_pointTrace.window.ymin),
                     formatNum(m_pointTrace.window.ymax),
                     m_pointTrace.yInside ? tr("True") : tr("False")));
        if (m_pointTrace.accepted) {
            m_explanationLabel->setText(
                tr("X ∧ Y is True: x = %1 in [%2, %3] AND y = %4 in [%5, %6] (inclusive boundaries), so P is accepted.")
                    .arg(formatNum(m_pointTrace.point.x),
                         formatNum(m_pointTrace.window.xmin),
                         formatNum(m_pointTrace.window.xmax),
                         formatNum(m_pointTrace.point.y),
                         formatNum(m_pointTrace.window.ymin),
                         formatNum(m_pointTrace.window.ymax)));
        } else if (m_pointTrace.xInside && !m_pointTrace.yInside) {
            m_explanationLabel->setText(
                tr("X ∧ Y is False (X inside, Y outside): both xmin <= x <= xmax and ymin <= y <= ymax must hold, so P is rejected."));
        } else if (!m_pointTrace.xInside && m_pointTrace.yInside) {
            m_explanationLabel->setText(
                tr("X ∧ Y is False (X outside, Y inside): both xmin <= x <= xmax and ymin <= y <= ymax must hold, so P is rejected."));
        } else {
            m_explanationLabel->setText(
                tr("X ∧ Y is False (X outside, Y outside): both xmin <= x <= xmax and ymin <= y <= ymax must hold, so P is rejected."));
        }
        if (m_stepTable->rowCount() > 0) {
            const QSignalBlocker tableBlocker(m_stepTable);
            const QSignalBlocker selBlocker(m_stepTable->selectionModel());
            m_stepTable->selectRow(m_stepTable->rowCount() - 1);
        }
        return;
    }

    if (m_mode == Mode::Line) {
        const LineClipStep* step = m_lineTrace.stepAt(index);
        if (!step) {
            return;
        }
        m_canvas->setClipWindow(m_lineTrace.window, step->activeBoundary);
        m_canvas->setOriginalSegment(m_lineTrace.originalP1, m_lineTrace.originalP2);

        if (step->visible) {
            m_canvas->setClippedSegment(step->p1, step->p2, true);
        } else if (step->decision == ClipDecision::TrivialReject ||
                   step->decision == ClipDecision::RejectConstraint) {
            // Do not display a solid green/teal clipped segment when rejected
            m_canvas->clearClippedSegment();
        }
        if (step->intersection.has_value()) {
            m_canvas->setHighlightPoint(*step->intersection);
        }

        if (m_lineTrace.accepted && m_lineTrace.clippedP1.has_value() && m_lineTrace.clippedP2.has_value()) {
            m_summaryLabel->setText(
                tr("Final: ACCEPTED (%1, %2) -> (%3, %4)")
                    .arg(formatNum(m_lineTrace.clippedP1->x),
                         formatNum(m_lineTrace.clippedP1->y),
                         formatNum(m_lineTrace.clippedP2->x),
                         formatNum(m_lineTrace.clippedP2->y)));
        } else {
            m_summaryLabel->setText(tr("Final: REJECTED (no visible segment)"));
        }

        if (m_lineTrace.algorithm == ClipAlgorithm::CohenSutherland) {
            const int displayStep = step->stepIndex + 1;
            const LineClipStep* prevStep = m_lineTrace.stepAt(index - 1);
            m_infoPrimaryLabel->setText(
                tr("Outcodes: C1=%1  C2=%2  |  Edge: %3")
                    .arg(formatOutcode(step->outcode1),
                         formatOutcode(step->outcode2),
                         formatBoundaryName(step->activeBoundary)));
            m_infoSecondaryLabel->setText(
                tr("Current segment: (%1, %2) -> (%3, %4)")
                    .arg(formatNum(step->p1.x),
                         formatNum(step->p1.y),
                         formatNum(step->p2.x),
                         formatNum(step->p2.y)));
            switch (step->decision) {
            case ClipDecision::Initial:
                m_explanationLabel->setText(
                    tr("Step %1 (Init): P1=(%2, %3) has outcode C1=%4 and P2=(%5, %6) has C2=%7 "
                       "(4-bit Top Bottom Right Left relative to clipping window).")
                        .arg(displayStep)
                        .arg(formatNum(step->p1.x),
                             formatNum(step->p1.y),
                             formatOutcode(step->outcode1),
                             formatNum(step->p2.x),
                             formatNum(step->p2.y),
                             formatOutcode(step->outcode2)));
                break;
            case ClipDecision::ClipEdge: {
                const bool replacedP1 = prevStep ? (prevStep->outcode1 != 0) : false;
                const QString axisEq = (step->activeBoundary == ClipBoundary::Left ||
                                        step->activeBoundary == ClipBoundary::Right)
                    ? QStringLiteral("x = %1").arg(formatNum(
                          step->activeBoundary == ClipBoundary::Left
                              ? m_lineTrace.window.xmin
                              : m_lineTrace.window.xmax))
                    : QStringLiteral("y = %1").arg(formatNum(
                          step->activeBoundary == ClipBoundary::Bottom
                              ? m_lineTrace.window.ymin
                              : m_lineTrace.window.ymax));
                const Point2d interPt = step->intersection.value_or(replacedP1 ? step->p1 : step->p2);
                if (replacedP1) {
                    m_explanationLabel->setText(
                        tr("Step %1: Prior C1=%2 != 0000 -> replaced endpoint P1 from (%3, %4) on %5 "
                           "boundary (%6) with intersection (%7, %8); updated C1=%9 (P2 kept at (%10, %11), C2=%12).")
                            .arg(displayStep)
                            .arg(formatOutcode(prevStep->outcode1),
                                 formatNum(prevStep->p1.x),
                                 formatNum(prevStep->p1.y),
                                 formatBoundaryName(step->activeBoundary),
                                 axisEq,
                                 formatNum(interPt.x),
                                 formatNum(interPt.y),
                                 formatOutcode(step->outcode1),
                                 formatNum(step->p2.x),
                                 formatNum(step->p2.y),
                                 formatOutcode(step->outcode2)));
                } else {
                    const QString oldC2 = prevStep ? formatOutcode(prevStep->outcode2) : formatOutcode(step->outcode2);
                    const QString oldP2X = formatNum(prevStep ? prevStep->p2.x : step->p2.x);
                    const QString oldP2Y = formatNum(prevStep ? prevStep->p2.y : step->p2.y);
                    m_explanationLabel->setText(
                        tr("Step %1: C1=0000 and prior C2=%2 != 0000 -> replaced endpoint P2 from (%3, %4) "
                           "on %5 boundary (%6) with intersection (%7, %8); updated C2=%9 (P1 kept at (%10, %11), C1=%12).")
                            .arg(displayStep)
                            .arg(oldC2,
                                 oldP2X,
                                 oldP2Y,
                                 formatBoundaryName(step->activeBoundary),
                                 axisEq,
                                 formatNum(interPt.x),
                                 formatNum(interPt.y),
                                 formatOutcode(step->outcode2),
                                 formatNum(step->p1.x),
                                 formatNum(step->p1.y),
                                 formatOutcode(step->outcode1)));
                }
                break;
            }
            case ClipDecision::TrivialAccept:
                m_explanationLabel->setText(
                    tr("Step %1: (C1 | C2) == 0 (C1=%2, C2=%3) -> Trivial Accept! Segment (%4, %5) -> (%6, %7) "
                       "lies completely inside the window.")
                        .arg(displayStep)
                        .arg(formatOutcode(step->outcode1),
                             formatOutcode(step->outcode2),
                             formatNum(step->p1.x),
                             formatNum(step->p1.y),
                             formatNum(step->p2.x),
                             formatNum(step->p2.y)));
                break;
            case ClipDecision::TrivialReject:
                m_explanationLabel->setText(
                    tr("Step %1: (C1 & C2) != 0 (C1=%2, C2=%3) -> Trivial Reject! Both P1=(%4, %5) and "
                       "P2=(%6, %7) lie outside a common boundary.")
                        .arg(displayStep)
                        .arg(formatOutcode(step->outcode1),
                             formatOutcode(step->outcode2),
                             formatNum(step->p1.x),
                             formatNum(step->p1.y),
                             formatNum(step->p2.x),
                             formatNum(step->p2.y)));
                break;
            default:
                break;
            }
        } else {
            const int displayStep = step->stepIndex + 1;
            const LineClipStep* prevStep = m_lineTrace.stepAt(index - 1);
            const QString prevEnter = formatNum(prevStep ? prevStep->tEnter : 0.0);
            const QString prevLeave = formatNum(prevStep ? prevStep->tLeave : 1.0);
            const QString rText = step->r.has_value() ? formatNum(*step->r) : tr("N/A");
            m_infoPrimaryLabel->setText(
                tr("Edge: %1  |  p=%2, q=%3, r=%4")
                    .arg(formatBoundaryName(step->activeBoundary),
                         formatNum(step->p),
                         formatNum(step->q),
                         rText));
            m_infoSecondaryLabel->setText(
                tr("tEnter = %1   |   tLeave = %2")
                    .arg(formatNum(step->tEnter), formatNum(step->tLeave)));
            switch (step->decision) {
            case ClipDecision::Initial:
                m_explanationLabel->setText(
                    tr("Step %1: P(t) = P1 + t*(P2 - P1) starts with [tEnter, tLeave] = [0, 1]. "
                       "Evaluates t*p <= q for Left (-dx, x1-xmin), Right (dx, xmax-x1), Bottom (-dy, y1-ymin), Top (dy, ymax-y1).")
                        .arg(displayStep));
                break;
            case ClipDecision::KeepParallel:
                m_explanationLabel->setText(
                    tr("Step %1 (%2 boundary): p = 0 (parallel to boundary) and q = %3 >= 0 (segment is not outside), "
                       "so this boundary adds no restriction; [tEnter, tLeave] stays [%4, %5].")
                        .arg(displayStep)
                        .arg(formatBoundaryName(step->activeBoundary),
                             formatNum(step->q),
                             formatNum(step->tEnter),
                             formatNum(step->tLeave)));
                break;
            case ClipDecision::UpdateEnter:
                m_explanationLabel->setText(
                    tr("Step %1 (%2 boundary): p = %3 < 0 (entering constraint), r = q/p = %4 > tEnter_prev (%5). "
                       "Updated tEnter = max(%5, %4) = %6; interval is now [%6, %7].")
                        .arg(displayStep)
                        .arg(formatBoundaryName(step->activeBoundary),
                             formatNum(step->p),
                             rText,
                             prevEnter,
                             formatNum(step->tEnter),
                             formatNum(step->tLeave)));
                break;
            case ClipDecision::UpdateLeave:
                m_explanationLabel->setText(
                    tr("Step %1 (%2 boundary): p = %3 > 0 (leaving constraint), r = q/p = %4 < tLeave_prev (%5). "
                       "Updated tLeave = min(%5, %4) = %6; interval is now [%7, %6].")
                        .arg(displayStep)
                        .arg(formatBoundaryName(step->activeBoundary),
                             formatNum(step->p),
                             rText,
                             prevLeave,
                             formatNum(step->tLeave),
                             formatNum(step->tEnter)));
                break;
            case ClipDecision::KeepConstraint:
                if (step->p < 0.0) {
                    m_explanationLabel->setText(
                        tr("Step %1 (%2 boundary): p = %3 < 0 (entering constraint), r = q/p = %4 <= tEnter (%5). "
                           "tEnter is not tightened; [tEnter, tLeave] stays [%5, %6].")
                            .arg(displayStep)
                            .arg(formatBoundaryName(step->activeBoundary),
                                 formatNum(step->p),
                                 rText,
                                 formatNum(step->tEnter),
                                 formatNum(step->tLeave)));
                } else {
                    m_explanationLabel->setText(
                        tr("Step %1 (%2 boundary): p = %3 > 0 (leaving constraint), r = q/p = %4 >= tLeave (%6). "
                           "tLeave is not tightened; [tEnter, tLeave] stays [%5, %6].")
                            .arg(displayStep)
                            .arg(formatBoundaryName(step->activeBoundary),
                                 formatNum(step->p),
                                 rText,
                                 formatNum(step->tEnter),
                                 formatNum(step->tLeave)));
                }
                break;
            case ClipDecision::RejectConstraint:
                if (step->p == 0.0) {
                    m_explanationLabel->setText(
                        tr("Step %1 (%2 boundary): p = 0 (parallel to boundary) and q = %3 < 0 (strictly outside) "
                           "-> Rejected immediately (no intersection possible).")
                            .arg(displayStep)
                            .arg(formatBoundaryName(step->activeBoundary), formatNum(step->q)));
                } else if (step->p < 0.0) {
                    m_explanationLabel->setText(
                        tr("Step %1 (%2 boundary): p = %3 < 0 (entering), r = q/p = %4 raises tEnter to %5, "
                           "resulting in tEnter (%5) > tLeave (%6) -> Rejected (entering parameter exceeds leaving parameter).")
                            .arg(displayStep)
                            .arg(formatBoundaryName(step->activeBoundary),
                                 formatNum(step->p),
                                 rText,
                                 formatNum(step->tEnter),
                                 formatNum(step->tLeave)));
                } else {
                    m_explanationLabel->setText(
                        tr("Step %1 (%2 boundary): p = %3 > 0 (leaving), r = q/p = %4 lowers tLeave to %5, "
                           "resulting in tEnter (%6) > tLeave (%5) -> Rejected (entering parameter exceeds leaving parameter).")
                            .arg(displayStep)
                            .arg(formatBoundaryName(step->activeBoundary),
                                 formatNum(step->p),
                                 rText,
                                 formatNum(step->tLeave),
                                 formatNum(step->tEnter)));
                }
                break;
            case ClipDecision::TrivialAccept:
                m_explanationLabel->setText(
                    tr("Step %1: All constraints satisfied with tEnter (%2) <= tLeave (%3) -> Accepted! "
                       "Evaluated P(tEnter) = (%4, %5) and P(tLeave) = (%6, %7).")
                        .arg(displayStep)
                        .arg(formatNum(step->tEnter),
                             formatNum(step->tLeave),
                             formatNum(step->p1.x),
                             formatNum(step->p1.y),
                             formatNum(step->p2.x),
                             formatNum(step->p2.y)));
                break;
            default:
                break;
            }
        }

        syncStepTableSelection(index);
        return;
    }

    if (m_mode == Mode::Polygon) {
        const PolygonClipStep* step = m_polygonTrace.stepAt(index);
        if (!step) {
            return;
        }
        m_canvas->setClipWindow(m_polygonTrace.window, step->boundary);
        m_canvas->setOriginalPolygon(m_polygonTrace.originalPolygon);
        m_canvas->setTransformedPolygon(step->outputPolygon);

        for (const PolygonClipEdgeStep& es : step->edgeSteps) {
            if (es.intersection.has_value()) {
                m_canvas->setHighlightPoint(*es.intersection);
                break;
            }
        }

        m_summaryLabel->setText(
            tr("Final Clipped Polygon: %1 vertices")
                .arg(static_cast<int>(m_polygonTrace.clippedPolygon.size())));
        m_infoPrimaryLabel->setText(
            tr("Pass: %1  |  In: %2 -> Out: %3 vertices")
                .arg(formatBoundaryName(step->boundary))
                .arg(static_cast<int>(step->inputPolygon.size()))
                .arg(static_cast<int>(step->outputPolygon.size())));
        const int displayStep = step->stepIndex + 1;
        const QString axisVar = (step->boundary == ClipBoundary::Left || step->boundary == ClipBoundary::Right)
            ? QStringLiteral("x")
            : QStringLiteral("y");
        m_infoSecondaryLabel->setText(
            step->boundary == ClipBoundary::None
                ? tr("Initial polygon before boundary passes.")
                : tr("Boundary equation: %1 = %2")
                      .arg(axisVar, formatNum(step->boundaryValue)));

        if (step->boundary == ClipBoundary::None) {
            m_explanationLabel->setText(
                tr("Step %1: Original polygon (%2 vertices). Sutherland-Hodgman clips sequentially against Left, Right, Bottom, Top.")
                    .arg(displayStep)
                    .arg(static_cast<int>(step->inputPolygon.size())));
        } else {
            m_explanationLabel->setText(
                tr("Step %1 — %2 boundary (%3 = %4): Tested %5 edge(s) (In->In keeps E, In->Out emits I, "
                   "Out->In emits I & E, Out->Out drops) -> %6 output vertex/vertices.")
                    .arg(displayStep)
                    .arg(formatBoundaryName(step->boundary),
                         axisVar,
                         formatNum(step->boundaryValue))
                    .arg(static_cast<int>(step->edgeSteps.size()))
                    .arg(static_cast<int>(step->outputPolygon.size())));
        }

        populatePolygonEdgeDetailTable(*step);

        syncStepTableSelection(index);
        return;
    }

    // Window-to-Viewport mode
    m_canvas->setClipWindow(m_wvTrace.window, ClipBoundary::None);
    m_canvas->setViewportWindow(m_wvTrace.viewport);
    m_canvas->setOriginalPolygon(m_wvTrace.windowPolygon);
    if (index == 0) {
        m_canvas->setTransformedPolygon({});
        if (m_wvTrace.hasPoint) {
            m_canvas->setClipPoint(m_wvTrace.windowPoint, std::nullopt);
        }
    } else {
        m_canvas->setTransformedPolygon(m_wvTrace.viewportPolygon);
        if (m_wvTrace.hasPoint) {
            m_canvas->setClipPoint(m_wvTrace.viewportPoint, true);
        }
    }

    updateMatrixGrid(m_wvTrace.matrix);
    m_summaryLabel->setText(
        tr("Scale: sx = %1, sy = %2  |  Shift: tx = %3, ty = %4")
            .arg(formatNum(m_wvTrace.sx),
                 formatNum(m_wvTrace.sy),
                 formatNum(m_wvTrace.tx),
                 formatNum(m_wvTrace.ty)));
    if (m_wvTrace.hasPoint) {
        m_infoPrimaryLabel->setText(
            tr("Point (%1, %2) -> (%3, %4)")
                .arg(formatNum(m_wvTrace.windowPoint.x),
                     formatNum(m_wvTrace.windowPoint.y),
                     formatNum(m_wvTrace.viewportPoint.x),
                     formatNum(m_wvTrace.viewportPoint.y)));
    } else {
        m_infoPrimaryLabel->clear();
    }
    m_infoSecondaryLabel->setText(
        tr("xv = sx*xw + tx,   yv = sy*yw + ty"));
    m_explanationLabel->setText(
        index == 0
            ? tr("Step 1: World Window [%1, %2] x [%3, %4]. Scale ratios sx = (xv_max-xv_min)/(xw_max-xw_min) = %5 "
                 "and sy = (yv_max-yv_min)/(yw_max-yw_min) = %6 preserve relative normalized positions.")
                  .arg(formatNum(m_wvTrace.window.xmin),
                       formatNum(m_wvTrace.window.xmax),
                       formatNum(m_wvTrace.window.ymin),
                       formatNum(m_wvTrace.window.ymax),
                       formatNum(m_wvTrace.sx),
                       formatNum(m_wvTrace.sy))
            : tr("Step 2: Viewport [%1, %2] x [%3, %4] using sx = %5, sy = %6, "
                 "tx = xv_min - sx*xw_min = %7, ty = yv_min - sy*yw_min = %8, mapping xv = sx*xw + tx, yv = sy*yw + ty.")
                  .arg(formatNum(m_wvTrace.viewport.xmin),
                       formatNum(m_wvTrace.viewport.xmax),
                       formatNum(m_wvTrace.viewport.ymin),
                       formatNum(m_wvTrace.viewport.ymax),
                       formatNum(m_wvTrace.sx),
                       formatNum(m_wvTrace.sy),
                       formatNum(m_wvTrace.tx),
                       formatNum(m_wvTrace.ty)));

    syncStepTableSelection(index);
}

void ClippingWorkspace::updateMatrixGrid(const Matrix3x3& matrix)
{
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (auto* cell = m_matrixCells[static_cast<std::size_t>(r * 3 + c)]) {
                cell->setText(formatNum(matrix.at(r, c)));
            }
        }
    }
}

void ClippingWorkspace::populatePointStepTable()
{
    const QSignalBlocker blocker(m_stepTable);
    const QSignalBlocker selBlocker(m_stepTable->selectionModel());
    m_stepTable->clear();
    m_stepTable->setColumnCount(3);
    m_stepTable->setHorizontalHeaderLabels({tr("Check"), tr("Condition"), tr("Status")});
    m_stepTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_stepTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_stepTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

    m_stepTable->setRowCount(3);
    m_stepTable->setItem(0, 0, new QTableWidgetItem(Localization::ltrIsolateIfRtl(tr("X"))));
    m_stepTable->setItem(0, 1, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
        QStringLiteral("%1 <= %2 <= %3")
            .arg(formatNum(m_pointTrace.window.xmin),
                 formatNum(m_pointTrace.point.x),
                 formatNum(m_pointTrace.window.xmax)))));
    m_stepTable->setItem(0, 2, new QTableWidgetItem(m_pointTrace.xInside ? tr("Inside") : tr("Outside")));

    m_stepTable->setItem(1, 0, new QTableWidgetItem(Localization::ltrIsolateIfRtl(tr("Y"))));
    m_stepTable->setItem(1, 1, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
        QStringLiteral("%1 <= %2 <= %3")
            .arg(formatNum(m_pointTrace.window.ymin),
                 formatNum(m_pointTrace.point.y),
                 formatNum(m_pointTrace.window.ymax)))));
    m_stepTable->setItem(1, 2, new QTableWidgetItem(m_pointTrace.yInside ? tr("Inside") : tr("Outside")));

    m_stepTable->setItem(2, 0, new QTableWidgetItem(tr("Final")));
    m_stepTable->setItem(2, 1, new QTableWidgetItem(Localization::ltrIsolateIfRtl(tr("X ∧ Y"))));
    m_stepTable->setItem(2, 2, new QTableWidgetItem(m_pointTrace.accepted ? tr("Accept") : tr("Reject")));
}

void ClippingWorkspace::populateLineStepTable()
{
    const QSignalBlocker blocker(m_stepTable);
    const QSignalBlocker selBlocker(m_stepTable->selectionModel());
    m_stepTable->clear();

    if (m_lineTrace.algorithm == ClipAlgorithm::CohenSutherland) {
        m_stepTable->setColumnCount(6);
        m_stepTable->setHorizontalHeaderLabels(
            {tr("#"), tr("Edge"), tr("Action"), tr("C1"), tr("C2"), tr("Segment")});
        m_stepTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setStretchLastSection(true);

        m_stepTable->setRowCount(m_lineTrace.stepCount());
        for (int r = 0; r < m_lineTrace.stepCount(); ++r) {
            const LineClipStep& s = m_lineTrace.steps[static_cast<std::size_t>(r)];
            m_stepTable->setItem(r, 0, new QTableWidgetItem(QString::number(s.stepIndex + 1)));
            m_stepTable->setItem(r, 1, new QTableWidgetItem(formatBoundaryName(s.activeBoundary)));
            m_stepTable->setItem(r, 2, new QTableWidgetItem(formatDecisionName(s.decision)));
            m_stepTable->setItem(r, 3, new QTableWidgetItem(Localization::ltrIsolateIfRtl(formatOutcode(s.outcode1))));
            m_stepTable->setItem(r, 4, new QTableWidgetItem(Localization::ltrIsolateIfRtl(formatOutcode(s.outcode2))));
            m_stepTable->setItem(r, 5, new QTableWidgetItem(
                s.visible
                    ? Localization::ltrIsolateIfRtl(
                          QStringLiteral("(%1,%2)->(%3,%4)")
                              .arg(formatNum(s.p1.x), formatNum(s.p1.y),
                                   formatNum(s.p2.x), formatNum(s.p2.y)))
                    : tr("Rejected")));
        }
    } else {
        m_stepTable->setColumnCount(6);
        m_stepTable->setHorizontalHeaderLabels(
            {tr("#"), tr("Edge"), tr("p"), tr("q"), tr("r"), tr("[tE, tL]")});
        m_stepTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setStretchLastSection(true);

        m_stepTable->setRowCount(m_lineTrace.stepCount());
        for (int r = 0; r < m_lineTrace.stepCount(); ++r) {
            const LineClipStep& s = m_lineTrace.steps[static_cast<std::size_t>(r)];
            m_stepTable->setItem(r, 0, new QTableWidgetItem(QString::number(s.stepIndex + 1)));
            m_stepTable->setItem(r, 1, new QTableWidgetItem(formatBoundaryName(s.activeBoundary)));
            m_stepTable->setItem(r, 2, new QTableWidgetItem(
                s.activeBoundary == ClipBoundary::None
                    ? QStringLiteral("-")
                    : Localization::ltrIsolateIfRtl(formatNum(s.p))));
            m_stepTable->setItem(r, 3, new QTableWidgetItem(
                s.activeBoundary == ClipBoundary::None
                    ? QStringLiteral("-")
                    : Localization::ltrIsolateIfRtl(formatNum(s.q))));
            m_stepTable->setItem(r, 4, new QTableWidgetItem(
                s.r.has_value() ? Localization::ltrIsolateIfRtl(formatNum(*s.r)) : QStringLiteral("-")));
            m_stepTable->setItem(r, 5, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
                QStringLiteral("[%1, %2]")
                    .arg(formatNum(s.tEnter), formatNum(s.tLeave)))));
        }
    }
}

void ClippingWorkspace::populatePolygonStepTable()
{
    const QSignalBlocker blocker(m_stepTable);
    const QSignalBlocker selBlocker(m_stepTable->selectionModel());
    m_stepTable->clear();
    m_stepTable->setColumnCount(4);
    m_stepTable->setHorizontalHeaderLabels({tr("#"), tr("Boundary"), tr("In"), tr("Out")});
    m_stepTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_stepTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_stepTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_stepTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);

    m_stepTable->setRowCount(m_polygonTrace.stepCount());
    for (int r = 0; r < m_polygonTrace.stepCount(); ++r) {
        const PolygonClipStep& s = m_polygonTrace.steps[static_cast<std::size_t>(r)];
        m_stepTable->setItem(r, 0, new QTableWidgetItem(QString::number(s.stepIndex + 1)));
        m_stepTable->setItem(r, 1, new QTableWidgetItem(formatBoundaryName(s.boundary)));
        m_stepTable->setItem(r, 2, new QTableWidgetItem(QString::number(s.inputPolygon.size())));
        m_stepTable->setItem(r, 3, new QTableWidgetItem(QString::number(s.outputPolygon.size())));
    }
}

void ClippingWorkspace::populatePolygonEdgeDetailTable(const PolygonClipStep& step)
{
    m_detailHeadingLabel->setText(tr("Edge Transitions (%1)").arg(formatBoundaryName(step.boundary)));
    const QSignalBlocker blocker(m_detailTable);
    m_detailTable->clear();
    m_detailTable->setColumnCount(3);
    m_detailTable->setHorizontalHeaderLabels({tr("Edge"), tr("Case"), tr("Emitted")});
    m_detailTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_detailTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_detailTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);

    m_detailTable->setRowCount(static_cast<int>(step.edgeSteps.size()));
    for (int r = 0; r < static_cast<int>(step.edgeSteps.size()); ++r) {
        const PolygonClipEdgeStep& e = step.edgeSteps[static_cast<std::size_t>(r)];
        m_detailTable->setItem(r, 0, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1,%2)->(%3,%4)")
                .arg(formatNum(e.edgeStart.x), formatNum(e.edgeStart.y),
                     formatNum(e.edgeEnd.x), formatNum(e.edgeEnd.y)))));
        m_detailTable->setItem(r, 1, new QTableWidgetItem(formatPolygonCaseName(e.clipCase)));

        QStringList emittedStrs;
        for (const Point2d& ep : e.emittedVertices) {
            emittedStrs << QStringLiteral("(%1, %2)").arg(formatNum(ep.x), formatNum(ep.y));
        }
        m_detailTable->setItem(r, 2, new QTableWidgetItem(
            emittedStrs.isEmpty()
                ? tr("None")
                : Localization::ltrIsolateIfRtl(emittedStrs.join(QStringLiteral(", ")))));
    }
}

void ClippingWorkspace::populateWindowViewportTables()
{
    {
        const QSignalBlocker blocker(m_stepTable);
        const QSignalBlocker selBlocker(m_stepTable->selectionModel());
        m_stepTable->clear();
        m_stepTable->setColumnCount(3);
        m_stepTable->setHorizontalHeaderLabels({tr("Step"), tr("Stage"), tr("Parameters")});
        m_stepTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        m_stepTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);

        m_stepTable->setRowCount(2);
        m_stepTable->setItem(0, 0, new QTableWidgetItem(QStringLiteral("1")));
        m_stepTable->setItem(0, 1, new QTableWidgetItem(tr("Window")));
        m_stepTable->setItem(0, 2, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
            QStringLiteral("[%1,%2]x[%3,%4]")
                .arg(formatNum(m_wvTrace.window.xmin), formatNum(m_wvTrace.window.xmax),
                     formatNum(m_wvTrace.window.ymin), formatNum(m_wvTrace.window.ymax)))));

        m_stepTable->setItem(1, 0, new QTableWidgetItem(QStringLiteral("2")));
        m_stepTable->setItem(1, 1, new QTableWidgetItem(tr("Viewport")));
        m_stepTable->setItem(1, 2, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
            QStringLiteral("sx=%1, sy=%2, tx=%3, ty=%4")
                .arg(formatNum(m_wvTrace.sx), formatNum(m_wvTrace.sy),
                     formatNum(m_wvTrace.tx), formatNum(m_wvTrace.ty)))));
    }

    m_detailHeadingLabel->setText(tr("Mapped Coordinates (W -> VP)"));
    const QSignalBlocker blocker(m_detailTable);
    m_detailTable->clear();
    m_detailTable->setColumnCount(3);
    m_detailTable->setHorizontalHeaderLabels({tr("Item"), tr("Window"), tr("Viewport")});
    m_detailTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_detailTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_detailTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);

    const int polyRows = static_cast<int>(m_wvTrace.windowPolygon.size());
    const int extraRows = m_wvTrace.hasPoint ? 1 : 0;
    m_detailTable->setRowCount(polyRows + extraRows);

    for (int i = 0; i < polyRows; ++i) {
        const Point2d& wp = m_wvTrace.windowPolygon[static_cast<std::size_t>(i)];
        const Point2d& vp = m_wvTrace.viewportPolygon[static_cast<std::size_t>(i)];
        m_detailTable->setItem(i, 0, new QTableWidgetItem(Localization::ltrIsolateIfRtl(QStringLiteral("V%1").arg(i))));
        m_detailTable->setItem(i, 1, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)").arg(formatNum(wp.x), formatNum(wp.y)))));
        m_detailTable->setItem(i, 2, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)").arg(formatNum(vp.x), formatNum(vp.y)))));
    }

    if (m_wvTrace.hasPoint) {
        const int r = polyRows;
        m_detailTable->setItem(r, 0, new QTableWidgetItem(Localization::ltrIsolateIfRtl(QStringLiteral("P"))));
        m_detailTable->setItem(r, 1, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)").arg(formatNum(m_wvTrace.windowPoint.x),
                                           formatNum(m_wvTrace.windowPoint.y)))));
        m_detailTable->setItem(r, 2, new QTableWidgetItem(Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)").arg(formatNum(m_wvTrace.viewportPoint.x),
                                           formatNum(m_wvTrace.viewportPoint.y)))));
    }
}

QString ClippingWorkspace::formatOutcode(std::uint8_t code) const
{
    QString bits;
    bits.reserve(4);
    bits.append((code & ClippingAlgorithms::kOutcodeTop) ? QLatin1Char('1') : QLatin1Char('0'));
    bits.append((code & ClippingAlgorithms::kOutcodeBottom) ? QLatin1Char('1') : QLatin1Char('0'));
    bits.append((code & ClippingAlgorithms::kOutcodeRight) ? QLatin1Char('1') : QLatin1Char('0'));
    bits.append((code & ClippingAlgorithms::kOutcodeLeft) ? QLatin1Char('1') : QLatin1Char('0'));
    return bits;
}

QString ClippingWorkspace::formatBoundaryName(ClipBoundary boundary) const
{
    switch (boundary) {
    case ClipBoundary::Left:
        return tr("Left");
    case ClipBoundary::Right:
        return tr("Right");
    case ClipBoundary::Bottom:
        return tr("Bottom");
    case ClipBoundary::Top:
        return tr("Top");
    case ClipBoundary::None:
        return tr("None");
    }
    return tr("None");
}

QString ClippingWorkspace::formatDecisionName(ClipDecision decision) const
{
    switch (decision) {
    case ClipDecision::Initial:
        return tr("Init");
    case ClipDecision::Inside:
        return tr("Inside");
    case ClipDecision::Outside:
        return tr("Outside");
    case ClipDecision::TrivialAccept:
        return tr("Accept");
    case ClipDecision::TrivialReject:
        return tr("Reject");
    case ClipDecision::ClipEdge:
        return tr("Clip");
    case ClipDecision::RejectConstraint:
        return tr("Reject");
    case ClipDecision::UpdateEnter:
        return tr("tEnter");
    case ClipDecision::UpdateLeave:
        return tr("tLeave");
    case ClipDecision::KeepConstraint:
        return tr("Keep");
    case ClipDecision::KeepParallel:
        return tr("Parallel");
    }
    return QString();
}

QString ClippingWorkspace::formatPolygonCaseName(PolygonClipCase clipCase) const
{
    switch (clipCase) {
    case PolygonClipCase::InToIn:
        return tr("In -> In");
    case PolygonClipCase::InToOut:
        return tr("In -> Out");
    case PolygonClipCase::OutToOut:
        return tr("Out -> Out");
    case PolygonClipCase::OutToIn:
        return tr("Out -> In");
    case PolygonClipCase::Initial:
        return tr("Initial");
    }
    return QString();
}

QString ClippingWorkspace::formatNum(double value) const
{
    const double cleaned = (std::abs(value) < 1e-9) ? 0.0 : value;
    QString str = QString::number(cleaned, 'f', 2);
    if (str.contains(QLatin1Char('.'))) {
        while (str.endsWith(QLatin1Char('0'))) {
            str.chop(1);
        }
        if (str.endsWith(QLatin1Char('.'))) {
            str.chop(1);
        }
    }
    if (str == QStringLiteral("-0")) {
        return QStringLiteral("0");
    }
    return str;
}

Rect2d ClippingWorkspace::computeWorldBounds() const
{
    double minX = -8.0;
    double maxX = 8.0;
    double minY = -8.0;
    double maxY = 8.0;

    includeRectInBounds(clipWindow(), minX, maxX, minY, maxY);

    switch (m_mode) {
    case Mode::Point:
        includePointInBounds(Point2d{m_pointXSpin->value(), m_pointYSpin->value()}, minX, maxX, minY, maxY);
        break;
    case Mode::Line:
        includePointInBounds(Point2d{m_lineX1Spin->value(), m_lineY1Spin->value()}, minX, maxX, minY, maxY);
        includePointInBounds(Point2d{m_lineX2Spin->value(), m_lineY2Spin->value()}, minX, maxX, minY, maxY);
        break;
    case Mode::Polygon: {
        const Polygon2d poly = readPolygonFromEditor();
        for (const Point2d& pt : poly) {
            includePointInBounds(pt, minX, maxX, minY, maxY);
        }
        break;
    }
    case Mode::WindowToViewport:
        includeRectInBounds(viewportRect(), minX, maxX, minY, maxY);
        includePointInBounds(Point2d{m_mapPointXSpin->value(), m_mapPointYSpin->value()}, minX, maxX, minY, maxY);
        for (const Point2d& pt : windowPolygonForMapping()) {
            includePointInBounds(pt, minX, maxX, minY, maxY);
        }
        for (const Point2d& pt : m_wvTrace.viewportPolygon) {
            includePointInBounds(pt, minX, maxX, minY, maxY);
        }
        if (m_wvTrace.hasPoint) {
            includePointInBounds(m_wvTrace.viewportPoint, minX, maxX, minY, maxY);
        }
        break;
    }

    const int margin = 2;
    return Rect2d{
        std::floor(minX) - margin,
        std::floor(minY) - margin,
        std::ceil(maxX) + margin,
        std::ceil(maxY) + margin
    };
}

void ClippingWorkspace::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateResponsiveLayout();
}

void ClippingWorkspace::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    updateResponsiveLayout();
}

void ClippingWorkspace::updateResponsiveLayout()
{
    if (!m_rightGrid || !m_canvasCard || !m_rightPanel) {
        return;
    }

    const int availRightWidth = width() - 274 - 34;
    if (availRightWidth <= 0) {
        return;
    }

    const bool wantCompact = (availRightWidth < 580);
    if (wantCompact == m_compactLayout) {
        return;
    }
    m_compactLayout = wantCompact;

    m_rightGrid->removeWidget(m_canvasCard);
    m_rightGrid->removeWidget(m_rightPanel);

    if (m_compactLayout) {
        m_rightGrid->addWidget(m_canvasCard, 0, 0);
        m_rightGrid->addWidget(m_rightPanel, 1, 0);
        m_rightGrid->setColumnStretch(0, 1);
        m_rightGrid->setColumnStretch(1, 0);
        m_rightGrid->setRowStretch(0, 0);
        m_rightGrid->setRowStretch(1, 1);
    } else {
        m_rightGrid->addWidget(m_canvasCard, 0, 0);
        m_rightGrid->addWidget(m_rightPanel, 0, 1);
        m_rightGrid->setColumnStretch(0, 4);
        m_rightGrid->setColumnStretch(1, 5);
        m_rightGrid->setRowStretch(0, 1);
        m_rightGrid->setRowStretch(1, 0);
    }
}

void ClippingWorkspace::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void ClippingWorkspace::retranslateUi()
{
    m_modeHeading->setText(tr("Clipping & Viewing Mode"));
    m_modeLabel->setText(tr("Mode:"));
    {
        const QSignalBlocker blocker(m_modeCombo);
        if (m_modeCombo->count() >= 4) {
            m_modeCombo->setItemText(0, tr("Point Clipping"));
            m_modeCombo->setItemText(1, tr("Line Clipping"));
            m_modeCombo->setItemText(2, tr("Polygon Clipping"));
            m_modeCombo->setItemText(3, tr("Window-to-Viewport"));
        }
    }

    m_lineAlgoLabel->setText(tr("Algorithm:"));
    {
        const QSignalBlocker blocker(m_lineAlgoCombo);
        if (m_lineAlgoCombo->count() >= 2) {
            m_lineAlgoCombo->setItemText(0, tr("Cohen-Sutherland"));
            m_lineAlgoCombo->setItemText(1, tr("Liang-Barsky"));
        }
    }

    m_windowHeadingLabel->setText(
        m_mode == Mode::WindowToViewport ? tr("World Window") : tr("Clipping Window"));
    m_winXMinLabel->setText(tr("xmin:"));
    m_winXMaxLabel->setText(tr("xmax:"));
    m_winYMinLabel->setText(tr("ymin:"));
    m_winYMaxLabel->setText(tr("ymax:"));

    m_inputHeading->setText(tr("Geometry Input"));

    m_pointExampleLabel->setText(tr("Example:"));
    {
        const QSignalBlocker blocker(m_pointExampleCombo);
        if (m_pointExampleCombo->count() >= 4) {
            m_pointExampleCombo->setItemText(0, tr("Inside Point"));
            m_pointExampleCombo->setItemText(1, tr("Outside Point"));
            m_pointExampleCombo->setItemText(2, tr("Boundary Point"));
            m_pointExampleCombo->setItemText(3, tr("Custom"));
        }
    }
    m_pointXLabel->setText(tr("P.x:"));
    m_pointYLabel->setText(tr("P.y:"));

    m_lineExampleLabel->setText(tr("Example:"));
    {
        const QSignalBlocker blocker(m_lineExampleCombo);
        if (m_lineExampleCombo->count() >= 4) {
            m_lineExampleCombo->setItemText(0, tr("Crossing Segment"));
            m_lineExampleCombo->setItemText(1, tr("Trivial Accept"));
            m_lineExampleCombo->setItemText(2, tr("Trivial Reject"));
            m_lineExampleCombo->setItemText(3, tr("Custom"));
        }
    }
    m_lineX1Label->setText(tr("x1:"));
    m_lineY1Label->setText(tr("y1:"));
    m_lineX2Label->setText(tr("x2:"));
    m_lineY2Label->setText(tr("y2:"));

    m_polyPresetLabel->setText(tr("Preset:"));
    {
        const QSignalBlocker blocker(m_polyPresetCombo);
        if (m_polyPresetCombo->count() >= 4) {
            m_polyPresetCombo->setItemText(0, tr("Triangle"));
            m_polyPresetCombo->setItemText(1, tr("Diamond"));
            m_polyPresetCombo->setItemText(2, tr("Rectangle"));
            m_polyPresetCombo->setItemText(3, tr("Custom"));
        }
    }
    m_polyVertexTable->setHorizontalHeaderLabels({tr("Vertex"), tr("X"), tr("Y")});
    m_addPolyVertexBtn->setText(tr("Add Vertex"));
    m_removePolyVertexBtn->setText(tr("Remove Vertex"));

    m_vpTitleLabel->setText(tr("Target Viewport"));
    m_vpXMinLabel->setText(tr("vxmin:"));
    m_vpXMaxLabel->setText(tr("vxmax:"));
    m_vpYMinLabel->setText(tr("vymin:"));
    m_vpYMaxLabel->setText(tr("vymax:"));
    m_mapShapeLabel->setText(tr("Shape:"));
    {
        const QSignalBlocker blocker(m_mapShapeCombo);
        if (m_mapShapeCombo->count() >= 2) {
            m_mapShapeCombo->setItemText(0, tr("Window Triangle"));
            m_mapShapeCombo->setItemText(1, tr("Window Quad"));
        }
    }
    m_mapPointXLabel->setText(tr("Pt.x:"));
    m_mapPointYLabel->setText(tr("Pt.y:"));

    m_runBtn->setText(m_mode == Mode::WindowToViewport ? tr("Run Mapping") : tr("Run Clipping"));

    m_canvasTitleLabel->setText(tr("Clipping & Viewing Canvas"));
    m_legendWindowLabel->setText(tr("Window"));
    m_legendOriginalLabel->setText(tr("Original"));
    m_legendResultLabel->setText(tr("Result"));
    m_legendViewportLabel->setText(tr("Viewport"));
    m_legendIntersectionLabel->setText(tr("Intersect"));

    m_infoHeading->setText(tr("Step & Math Inspection"));
    m_wvMatrixHeading->setText(tr("Window-to-Viewport Matrix M"));
    m_tableHeading->setText(tr("Trace Steps"));

    updateWindowValidation();

    if (m_traceValid) {
        const int savedStep = m_playbackBar->currentStep();
        const int savedRow = m_stepTable->currentRow();
        const int savedCol = m_stepTable->currentColumn();
        const int savedDetailRow = m_detailTable->currentRow();
        const int savedDetailCol = m_detailTable->currentColumn();

        switch (m_mode) {
        case Mode::Point:
            populatePointStepTable();
            break;
        case Mode::Line:
            populateLineStepTable();
            break;
        case Mode::Polygon:
            populatePolygonStepTable();
            break;
        case Mode::WindowToViewport:
            populateWindowViewportTables();
            break;
        }

        applyStepToUi(savedStep);

        if (savedRow >= 0 && savedRow < m_stepTable->rowCount()) {
            const QSignalBlocker tableBlocker(m_stepTable);
            const QSignalBlocker selBlocker(m_stepTable->selectionModel());
            const int colCount = m_stepTable->columnCount();
            const int col = (colCount > 0) ? std::clamp(savedCol, 0, colCount - 1) : 0;
            m_stepTable->setCurrentCell(savedRow, col, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
        if (savedDetailRow >= 0 && savedDetailRow < m_detailTable->rowCount()) {
            const QSignalBlocker detailBlocker(m_detailTable);
            const int colCount = m_detailTable->columnCount();
            const int col = (colCount > 0) ? std::clamp(savedDetailCol, 0, colCount - 1) : 0;
            m_detailTable->setCurrentCell(savedDetailRow, col, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
    } else if (m_invalidPolygonError) {
        updateCanvasIdlePreview();
        m_summaryLabel->setText(tr("Invalid polygon vertex table values."));
    } else {
        updateCanvasIdlePreview();
    }
}
