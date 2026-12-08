#include "ui/workspaces/TransformWorkspace.h"

#include "app/Localization.h"
#include "core/transform/TransformationAlgorithms.h"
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
#include <QLabel>
#include <QListWidget>
#include <QLocale>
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
#include <utility>

namespace {

QWidget* createTransformLegendSwatch(const QString& colorHex,
                                     const QString& borderHex,
                                     const QString& labelText,
                                     QWidget* parent,
                                     QLabel** outLabel = nullptr)
{
    auto* item = new QWidget(parent);
    auto* layout = new QHBoxLayout(item);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(5);

    auto* swatch = new QFrame(item);
    swatch->setFixedSize(12, 12);
    swatch->setStyleSheet(
        QStringLiteral("background-color: %1; border: 1.5px solid %2; border-radius: 2px;")
            .arg(colorHex, borderHex));

    auto* label = new QLabel(labelText, item);
    label->setObjectName(QStringLiteral("legendText"));
    if (outLabel) {
        *outLabel = label;
    }

    layout->addWidget(swatch);
    layout->addWidget(label);
    return item;
}

QDoubleSpinBox* createParamSpin(double minVal,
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
    spin->setMinimumWidth(68);
    return spin;
}

QFrame* createMatrixBox(const QString& title,
                        std::array<QLabel*, 9>& outCells,
                        QLabel** outHeading,
                        QWidget* parent)
{
    auto* box = new QFrame(parent);
    box->setObjectName(QStringLiteral("matrixPanel"));
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(8, 6, 8, 6);
    layout->setSpacing(4);

    auto* heading = new QLabel(title, box);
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
    grid->setVerticalSpacing(3);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            auto* cell = new QLabel(QStringLiteral("0"), gridHost);
            cell->setObjectName(QStringLiteral("matrixCellLabel"));
            cell->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            cell->setMinimumWidth(24);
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

} // namespace

TransformWorkspace::TransformWorkspace(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("transformWorkspace"));

    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(10);

    // Left panel: scrollable Shape Editor + Operation Sequence Builder
    auto* leftScroll = new QScrollArea(this);
    leftScroll->setObjectName(QStringLiteral("transformLeftScroll"));
    leftScroll->setWidgetResizable(true);
    leftScroll->setFrameShape(QFrame::NoFrame);
    leftScroll->setFixedWidth(268);

    auto* leftContainer = new QWidget(leftScroll);
    leftContainer->setObjectName(QStringLiteral("transformLeftContainer"));
    auto* leftLayout = new QVBoxLayout(leftContainer);
    leftLayout->setContentsMargins(0, 0, 4, 0);
    leftLayout->setSpacing(8);

    // A. Shape editor card
    auto* shapeCard = new QFrame(leftContainer);
    shapeCard->setObjectName(QStringLiteral("shapeEditorCard"));
    auto* shapeLayout = new QVBoxLayout(shapeCard);
    shapeLayout->setContentsMargins(10, 8, 10, 8);
    shapeLayout->setSpacing(6);

    m_shapeHeading = new QLabel(tr("Polygon Vertices"), shapeCard);
    m_shapeHeading->setObjectName(QStringLiteral("panelHeading"));
    shapeLayout->addWidget(m_shapeHeading);

    auto* presetRow = new QHBoxLayout();
    presetRow->setContentsMargins(0, 0, 0, 0);
    presetRow->setSpacing(6);

    m_presetLabel = new QLabel(tr("Preset:"), shapeCard);
    m_presetLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_presetCombo = new QComboBox(shapeCard);
    m_presetCombo->setObjectName(QStringLiteral("comboShapePreset"));
    m_presetCombo->addItem(tr("Triangle"));
    m_presetCombo->addItem(tr("Rectangle"));
    m_presetCombo->addItem(tr("Custom"));

    presetRow->addWidget(m_presetLabel);
    presetRow->addWidget(m_presetCombo, 1);
    shapeLayout->addLayout(presetRow);

    m_vertexEditorTable = new QTableWidget(shapeCard);
    m_vertexEditorTable->setObjectName(QStringLiteral("vertexEditorTable"));
    m_vertexEditorTable->setLocale(QLocale::c());
    m_vertexEditorTable->setLayoutDirection(Qt::LeftToRight);
    m_vertexEditorTable->setColumnCount(3);
    m_vertexEditorTable->setHorizontalHeaderLabels({tr("Vertex"), tr("X"), tr("Y")});
    m_vertexEditorTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_vertexEditorTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_vertexEditorTable->verticalHeader()->setVisible(false);
    m_vertexEditorTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_vertexEditorTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_vertexEditorTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_vertexEditorTable->setMinimumHeight(138);
    m_vertexEditorTable->setMaximumHeight(168);
    shapeLayout->addWidget(m_vertexEditorTable);

    auto* vertexBtnRow = new QHBoxLayout();
    vertexBtnRow->setContentsMargins(0, 0, 0, 0);
    vertexBtnRow->setSpacing(6);

    m_addVertexBtn = new QPushButton(tr("Add Vertex"), shapeCard);
    m_addVertexBtn->setObjectName(QStringLiteral("btnAddVertex"));
    m_addVertexBtn->setCursor(Qt::PointingHandCursor);

    m_removeVertexBtn = new QPushButton(tr("Remove Vertex"), shapeCard);
    m_removeVertexBtn->setObjectName(QStringLiteral("btnRemoveVertex"));
    m_removeVertexBtn->setCursor(Qt::PointingHandCursor);

    vertexBtnRow->addWidget(m_addVertexBtn, 1);
    vertexBtnRow->addWidget(m_removeVertexBtn, 1);
    shapeLayout->addLayout(vertexBtnRow);
    leftLayout->addWidget(shapeCard);

    // B. Operation sequence builder card
    auto* opCard = new QFrame(leftContainer);
    opCard->setObjectName(QStringLiteral("opBuilderCard"));
    auto* opLayout = new QVBoxLayout(opCard);
    opLayout->setContentsMargins(10, 8, 10, 8);
    opLayout->setSpacing(6);

    m_opHeading = new QLabel(tr("Transformations Sequence"), opCard);
    m_opHeading->setObjectName(QStringLiteral("panelHeading"));
    opLayout->addWidget(m_opHeading);

    auto* exampleRow = new QHBoxLayout();
    exampleRow->setContentsMargins(0, 0, 0, 0);
    exampleRow->setSpacing(6);

    m_exampleLabel = new QLabel(tr("Example:"), opCard);
    m_exampleLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_exampleCombo = new QComboBox(opCard);
    m_exampleCombo->setObjectName(QStringLiteral("comboTransformExample"));
    m_exampleCombo->addItem(tr("Translation"));
    m_exampleCombo->addItem(tr("Scaling"));
    m_exampleCombo->addItem(tr("Rotation"));
    m_exampleCombo->addItem(tr("Arbitrary-Pivot Rotation"));
    m_exampleCombo->addItem(tr("Reflection"));
    m_exampleCombo->addItem(tr("Horizontal Shearing"));
    m_exampleCombo->addItem(tr("Vertical Shearing"));
    m_exampleCombo->addItem(tr("Composite Transformation"));
    m_exampleCombo->addItem(tr("Custom"));
    m_exampleCombo->setCurrentIndex(8); // Empty queue at startup

    exampleRow->addWidget(m_exampleLabel);
    exampleRow->addWidget(m_exampleCombo, 1);
    opLayout->addLayout(exampleRow);

    auto* typeRow = new QHBoxLayout();
    typeRow->setContentsMargins(0, 0, 0, 0);
    typeRow->setSpacing(6);

    m_typeLabel = new QLabel(tr("Type:"), opCard);
    m_typeLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_transformTypeCombo = new QComboBox(opCard);
    m_transformTypeCombo->setObjectName(QStringLiteral("comboTransformType"));
    m_transformTypeCombo->addItem(tr("Translation"), static_cast<int>(TransformType::Translation));
    m_transformTypeCombo->addItem(tr("Scaling"), static_cast<int>(TransformType::Scaling));
    m_transformTypeCombo->addItem(tr("Rotation"), static_cast<int>(TransformType::Rotation));
    m_transformTypeCombo->addItem(tr("Reflection"), static_cast<int>(TransformType::Reflection));
    m_transformTypeCombo->addItem(tr("Shearing"), static_cast<int>(TransformType::Shearing));

    typeRow->addWidget(m_typeLabel);
    typeRow->addWidget(m_transformTypeCombo, 1);
    opLayout->addLayout(typeRow);

    m_paramStack = new QStackedWidget(opCard);
    m_paramStack->setObjectName(QStringLiteral("transformParamStack"));

    // Page 0: Translation
    auto* transPage = new QWidget(m_paramStack);
    auto* transGrid = new QGridLayout(transPage);
    transGrid->setContentsMargins(0, 2, 0, 2);
    transGrid->setHorizontalSpacing(4);
    transGrid->setVerticalSpacing(4);
    m_txSpin = createParamSpin(-100.0, 100.0, 2.0, 1.0, QStringLiteral("spinTx"), transPage);
    m_tySpin = createParamSpin(-100.0, 100.0, 3.0, 1.0, QStringLiteral("spinTy"), transPage);
    m_txLabel = new QLabel(tr("tx:"), transPage);
    m_txLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_tyLabel = new QLabel(tr("ty:"), transPage);
    m_tyLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    transGrid->addWidget(m_txLabel, 0, 0);
    transGrid->addWidget(m_txSpin, 0, 1);
    transGrid->addWidget(m_tyLabel, 0, 2);
    transGrid->addWidget(m_tySpin, 0, 3);
    transGrid->setColumnStretch(1, 1);
    transGrid->setColumnStretch(3, 1);
    m_paramStack->addWidget(transPage);

    // Page 1: Scaling
    auto* scalePage = new QWidget(m_paramStack);
    auto* scaleGrid = new QGridLayout(scalePage);
    scaleGrid->setContentsMargins(0, 2, 0, 2);
    scaleGrid->setHorizontalSpacing(4);
    scaleGrid->setVerticalSpacing(4);
    m_sxSpin = createParamSpin(-5.0, 5.0, 2.0, 0.5, QStringLiteral("spinSx"), scalePage);
    m_sySpin = createParamSpin(-5.0, 5.0, 2.0, 0.5, QStringLiteral("spinSy"), scalePage);
    m_sxLabel = new QLabel(tr("sx:"), scalePage);
    m_sxLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_syLabel = new QLabel(tr("sy:"), scalePage);
    m_syLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    scaleGrid->addWidget(m_sxLabel, 0, 0);
    scaleGrid->addWidget(m_sxSpin, 0, 1);
    scaleGrid->addWidget(m_syLabel, 0, 2);
    scaleGrid->addWidget(m_sySpin, 0, 3);
    scaleGrid->setColumnStretch(1, 1);
    scaleGrid->setColumnStretch(3, 1);
    m_paramStack->addWidget(scalePage);

    // Page 2: Rotation (with pivot)
    auto* rotPage = new QWidget(m_paramStack);
    auto* rotGrid = new QGridLayout(rotPage);
    rotGrid->setContentsMargins(0, 2, 0, 2);
    rotGrid->setHorizontalSpacing(4);
    rotGrid->setVerticalSpacing(4);
    m_angleSpin = createParamSpin(-360.0, 360.0, 90.0, 15.0, QStringLiteral("spinAngle"), rotPage);
    m_angleSpin->setSuffix(QStringLiteral("°"));
    m_pivotXSpin = createParamSpin(-100.0, 100.0, 0.0, 1.0, QStringLiteral("spinPivotX"), rotPage);
    m_pivotYSpin = createParamSpin(-100.0, 100.0, 0.0, 1.0, QStringLiteral("spinPivotY"), rotPage);
    m_angleLabel = new QLabel(tr("Angle:"), rotPage);
    m_angleLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_pivotXLabel = new QLabel(tr("Px:"), rotPage);
    m_pivotXLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_pivotYLabel = new QLabel(tr("Py:"), rotPage);
    m_pivotYLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    rotGrid->addWidget(m_angleLabel, 0, 0);
    rotGrid->addWidget(m_angleSpin, 0, 1, 1, 3);
    rotGrid->addWidget(m_pivotXLabel, 1, 0);
    rotGrid->addWidget(m_pivotXSpin, 1, 1);
    rotGrid->addWidget(m_pivotYLabel, 1, 2);
    rotGrid->addWidget(m_pivotYSpin, 1, 3);
    rotGrid->setColumnStretch(1, 1);
    rotGrid->setColumnStretch(3, 1);
    m_paramStack->addWidget(rotPage);

    // Page 3: Reflection
    auto* reflPage = new QWidget(m_paramStack);
    auto* reflRow = new QHBoxLayout(reflPage);
    reflRow->setContentsMargins(0, 2, 0, 2);
    reflRow->setSpacing(6);
    m_reflectionCombo = new QComboBox(reflPage);
    m_reflectionCombo->setObjectName(QStringLiteral("comboReflectionAxis"));
    m_reflectionCombo->addItem(tr("X-axis (y = 0)"), static_cast<int>(ReflectionAxis::XAxis));
    m_reflectionCombo->addItem(tr("Y-axis (x = 0)"), static_cast<int>(ReflectionAxis::YAxis));
    m_reflectionCombo->addItem(tr("Origin (0, 0)"), static_cast<int>(ReflectionAxis::Origin));
    m_reflectionCombo->addItem(tr("Line y = x"), static_cast<int>(ReflectionAxis::LineYEqualsX));
    m_reflAxisLabel = new QLabel(tr("Axis:"), reflPage);
    m_reflAxisLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    reflRow->addWidget(m_reflAxisLabel);
    reflRow->addWidget(m_reflectionCombo, 1);
    m_paramStack->addWidget(reflPage);

    // Page 4: Shearing
    auto* shearPage = new QWidget(m_paramStack);
    auto* shearGrid = new QGridLayout(shearPage);
    shearGrid->setContentsMargins(0, 2, 0, 2);
    shearGrid->setHorizontalSpacing(4);
    shearGrid->setVerticalSpacing(4);
    m_shearAxisCombo = new QComboBox(shearPage);
    m_shearAxisCombo->setObjectName(QStringLiteral("comboShearAxis"));
    m_shearAxisCombo->addItem(tr("Horizontal (shx)"), static_cast<int>(ShearAxis::Horizontal));
    m_shearAxisCombo->addItem(tr("Vertical (shy)"), static_cast<int>(ShearAxis::Vertical));
    m_shearFactorSpin = createParamSpin(-5.0, 5.0, 1.0, 0.5, QStringLiteral("spinShearFactor"), shearPage);
    m_shearModeLabel = new QLabel(tr("Mode:"), shearPage);
    m_shearModeLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_shearFactorLabel = new QLabel(tr("Factor:"), shearPage);
    m_shearFactorLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    shearGrid->addWidget(m_shearModeLabel, 0, 0);
    shearGrid->addWidget(m_shearAxisCombo, 0, 1);
    shearGrid->addWidget(m_shearFactorLabel, 1, 0);
    shearGrid->addWidget(m_shearFactorSpin, 1, 1);
    shearGrid->setColumnStretch(1, 1);
    m_paramStack->addWidget(shearPage);

    opLayout->addWidget(m_paramStack);

    m_addOpBtn = new QPushButton(tr("Add Operation"), opCard);
    m_addOpBtn->setObjectName(QStringLiteral("btnAddOperation"));
    m_addOpBtn->setCursor(Qt::PointingHandCursor);
    opLayout->addWidget(m_addOpBtn);

    m_orderHintLabel = new QLabel(
        tr("Applied top to bottom (rightmost matrix acts first on P)."), opCard);
    m_orderHintLabel->setObjectName(QStringLiteral("orderHintLabel"));
    m_orderHintLabel->setWordWrap(true);
    opLayout->addWidget(m_orderHintLabel);

    m_operationList = new QListWidget(opCard);
    m_operationList->setObjectName(QStringLiteral("operationListWidget"));
    m_operationList->setMinimumHeight(64);
    m_operationList->setMaximumHeight(82);
    opLayout->addWidget(m_operationList);

    auto* opReorderRow = new QHBoxLayout();
    opReorderRow->setContentsMargins(0, 0, 0, 0);
    opReorderRow->setSpacing(4);

    m_moveUpBtn = new QPushButton(tr("Up"), opCard);
    m_moveUpBtn->setObjectName(QStringLiteral("btnMoveOpUp"));
    m_moveUpBtn->setCursor(Qt::PointingHandCursor);

    m_moveDownBtn = new QPushButton(tr("Down"), opCard);
    m_moveDownBtn->setObjectName(QStringLiteral("btnMoveOpDown"));
    m_moveDownBtn->setCursor(Qt::PointingHandCursor);

    m_removeOpBtn = new QPushButton(tr("Remove"), opCard);
    m_removeOpBtn->setObjectName(QStringLiteral("btnRemoveOp"));
    m_removeOpBtn->setCursor(Qt::PointingHandCursor);

    opReorderRow->addWidget(m_moveUpBtn, 1);
    opReorderRow->addWidget(m_moveDownBtn, 1);
    opReorderRow->addWidget(m_removeOpBtn, 1);
    opLayout->addLayout(opReorderRow);

    m_runBtn = new QPushButton(tr("Run Sequence"), opCard);
    m_runBtn->setObjectName(QStringLiteral("btnRunTransform"));
    m_runBtn->setProperty("runAction", true);
    m_runBtn->setCursor(Qt::PointingHandCursor);
    opLayout->addWidget(m_runBtn);

    leftLayout->addWidget(opCard);
    leftLayout->addStretch(1);

    leftScroll->setWidget(leftContainer);
    rootLayout->addWidget(leftScroll);

    // Responsive right area: Canvas + PlaybackBar and Matrices + Vertex Table
    m_rightScroll = new QScrollArea(this);
    m_rightScroll->setObjectName(QStringLiteral("transformRightScroll"));
    m_rightScroll->setWidgetResizable(true);
    m_rightScroll->setFrameShape(QFrame::NoFrame);

    auto* rightContainer = new QWidget(m_rightScroll);
    rightContainer->setObjectName(QStringLiteral("transformRightContainer"));
    m_rightGrid = new QGridLayout(rightContainer);
    m_rightGrid->setContentsMargins(0, 0, 2, 0);
    m_rightGrid->setHorizontalSpacing(10);
    m_rightGrid->setVerticalSpacing(10);

    // Center pane: Canvas + Legend + PlaybackBar
    m_canvasCard = new QFrame(rightContainer);
    m_canvasCard->setObjectName(QStringLiteral("demoCanvasCard"));
    m_canvasCard->setMinimumWidth(260);
    m_canvasCard->setMinimumHeight(310);
    auto* canvasLayout = new QVBoxLayout(m_canvasCard);
    canvasLayout->setContentsMargins(12, 10, 12, 12);
    canvasLayout->setSpacing(8);

    auto* legendRow = new QHBoxLayout();
    legendRow->setContentsMargins(0, 0, 0, 0);
    legendRow->setSpacing(10);
    legendRow->addWidget(createTransformLegendSwatch(
        QStringLiteral("#2563EB"), QStringLiteral("#1D4ED8"), tr("Original Polygon"), m_canvasCard, &m_legendOriginalLabel));
    legendRow->addWidget(createTransformLegendSwatch(
        QStringLiteral("#1A6B7C"), QStringLiteral("#0F4C59"), tr("Transformed Polygon"), m_canvasCard, &m_legendTransformedLabel));
    legendRow->addStretch(1);
    canvasLayout->addLayout(legendRow);

    m_summaryLabel = new QLabel(m_canvasCard);
    m_summaryLabel->setObjectName(QStringLiteral("lblTraceSummary"));
    m_summaryLabel->setWordWrap(true);
    canvasLayout->addWidget(m_summaryLabel);

    m_canvas = new CanvasWidget(m_canvasCard);
    canvasLayout->addWidget(m_canvas, 1);

    auto* divider = new QFrame(m_canvasCard);
    divider->setObjectName(QStringLiteral("cardDivider"));
    divider->setFrameShape(QFrame::HLine);
    canvasLayout->addWidget(divider);

    m_playbackBar = new PlaybackBar(m_canvasCard);
    canvasLayout->addWidget(m_playbackBar);

    // Right pane: Matrices + Step Details + Vertex Coordinate Table
    m_rightPanel = new QWidget(rightContainer);
    m_rightPanel->setMinimumWidth(286);
    auto* rightCol = new QVBoxLayout(m_rightPanel);
    rightCol->setContentsMargins(0, 0, 0, 0);
    rightCol->setSpacing(10);

    auto* detailsCard = new QFrame(m_rightPanel);
    detailsCard->setObjectName(QStringLiteral("transformDetailsCard"));
    auto* detailsLayout = new QVBoxLayout(detailsCard);
    detailsLayout->setContentsMargins(12, 10, 12, 10);
    detailsLayout->setSpacing(8);

    m_detailsHeading = new QLabel(tr("Step Details & Homogeneous Matrices"), detailsCard);
    m_detailsHeading->setObjectName(QStringLiteral("panelHeading"));
    detailsLayout->addWidget(m_detailsHeading);

    auto* metaGrid = new QGridLayout();
    metaGrid->setContentsMargins(0, 0, 0, 0);
    metaGrid->setHorizontalSpacing(8);
    metaGrid->setVerticalSpacing(4);

    m_stepKeyLabel = new QLabel(tr("Step:"), detailsCard);
    m_stepKeyLabel->setObjectName(QStringLiteral("infoKeyLabel"));
    m_stepValue = new QLabel(QStringLiteral("-"), detailsCard);
    m_stepValue->setObjectName(QStringLiteral("lblTransformStepValue"));
    m_stepValue->setProperty("infoValue", true);

    m_opKeyLabel = new QLabel(tr("Operation:"), detailsCard);
    m_opKeyLabel->setObjectName(QStringLiteral("infoKeyLabel"));
    m_opValue = new QLabel(QStringLiteral("-"), detailsCard);
    m_opValue->setObjectName(QStringLiteral("lblTransformOpValue"));
    m_opValue->setProperty("infoValue", true);
    m_opValue->setWordWrap(true);

    metaGrid->addWidget(m_stepKeyLabel, 0, 0);
    metaGrid->addWidget(m_stepValue, 0, 1);
    metaGrid->addWidget(m_opKeyLabel, 1, 0);
    metaGrid->addWidget(m_opValue, 1, 1);
    metaGrid->setColumnStretch(1, 1);
    detailsLayout->addLayout(metaGrid);

    auto* matricesRow = new QHBoxLayout();
    matricesRow->setContentsMargins(0, 0, 0, 0);
    matricesRow->setSpacing(8);
    matricesRow->addWidget(createMatrixBox(tr("Applied M_k"), m_appliedMatrixLabels, &m_appliedMatrixHeading, detailsCard), 1);
    matricesRow->addWidget(createMatrixBox(tr("Composite M_total"), m_compositeMatrixLabels, &m_compositeMatrixHeading, detailsCard), 1);
    detailsLayout->addLayout(matricesRow);

    m_explanationValue = new QLabel(QStringLiteral("-"), detailsCard);
    m_explanationValue->setObjectName(QStringLiteral("lblStepExplanation"));
    m_explanationValue->setWordWrap(true);
    detailsLayout->addWidget(m_explanationValue);

    rightCol->addWidget(detailsCard);

    auto* traceCard = new QFrame(m_rightPanel);
    traceCard->setObjectName(QStringLiteral("vertexTraceCard"));
    auto* traceLayout = new QVBoxLayout(traceCard);
    traceLayout->setContentsMargins(12, 10, 12, 10);
    traceLayout->setSpacing(8);

    m_traceHeading = new QLabel(tr("Vertex Coordinates (Column Vectors)"), traceCard);
    m_traceHeading->setObjectName(QStringLiteral("panelHeading"));
    traceLayout->addWidget(m_traceHeading);

    m_coordTraceTable = new QTableWidget(traceCard);
    m_coordTraceTable->setObjectName(QStringLiteral("stepTable"));
    m_coordTraceTable->setColumnCount(3);
    m_coordTraceTable->setHorizontalHeaderLabels({
        tr("Vertex"),
        tr("Before (x, y)"),
        tr("After (x', y')")
    });
    m_coordTraceTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_coordTraceTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_coordTraceTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_coordTraceTable->setAlternatingRowColors(true);
    m_coordTraceTable->setWordWrap(false);
    m_coordTraceTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_coordTraceTable->setMinimumHeight(140);
    m_coordTraceTable->verticalHeader()->setVisible(false);
    m_coordTraceTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_coordTraceTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_coordTraceTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    traceLayout->addWidget(m_coordTraceTable, 1);

    rightCol->addWidget(traceCard, 1);

    m_rightGrid->addWidget(m_canvasCard, 0, 0);
    m_rightGrid->addWidget(m_rightPanel, 0, 1);
    m_rightGrid->setColumnStretch(0, 1);
    m_rightGrid->setColumnStretch(1, 1);
    m_rightGrid->setRowStretch(0, 1);

    m_rightScroll->setWidget(rightContainer);
    rootLayout->addWidget(m_rightScroll, 1);

    // Signal wiring
    connect(m_presetCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &TransformWorkspace::onPresetChanged);
    connect(m_vertexEditorTable, &QTableWidget::itemChanged,
            this, &TransformWorkspace::onVertexItemChanged);
    connect(m_addVertexBtn, &QPushButton::clicked,
            this, &TransformWorkspace::addVertex);
    connect(m_removeVertexBtn, &QPushButton::clicked,
            this, &TransformWorkspace::removeSelectedVertex);

    connect(m_exampleCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &TransformWorkspace::onExampleSelected);
    connect(m_transformTypeCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &TransformWorkspace::onTransformTypeChanged);
    connect(m_addOpBtn, &QPushButton::clicked,
            this, &TransformWorkspace::addOperation);
    connect(m_moveUpBtn, &QPushButton::clicked,
            this, &TransformWorkspace::moveSelectedOperationUp);
    connect(m_moveDownBtn, &QPushButton::clicked,
            this, &TransformWorkspace::moveSelectedOperationDown);
    connect(m_removeOpBtn, &QPushButton::clicked,
            this, &TransformWorkspace::removeSelectedOperation);
    connect(m_operationList, &QListWidget::itemSelectionChanged,
            this, &TransformWorkspace::onOperationSelectionChanged);
    connect(m_runBtn, &QPushButton::clicked,
            this, &TransformWorkspace::runSequence);

    connect(m_playbackBar, &PlaybackBar::stepChanged,
            this, &TransformWorkspace::onPlaybackStepChanged);

    // Initialize default lecture triangle and display Step 0 cleanly.
    loadPresetPolygon(0);
    onTransformTypeChanged(0);
    updateActionButtons();
    runSequence();
}

CanvasWidget* TransformWorkspace::canvas() const
{
    return m_canvas;
}

PlaybackBar* TransformWorkspace::playbackBar() const
{
    return m_playbackBar;
}

QTableWidget* TransformWorkspace::vertexEditorTable() const
{
    return m_vertexEditorTable;
}

QTableWidget* TransformWorkspace::coordinateTraceTable() const
{
    return m_coordTraceTable;
}

QListWidget* TransformWorkspace::operationListWidget() const
{
    return m_operationList;
}

const TransformTrace& TransformWorkspace::currentTrace() const
{
    return m_trace;
}

bool TransformWorkspace::hasValidTrace() const
{
    return m_traceValid;
}

int TransformWorkspace::currentStep() const
{
    return m_playbackBar->currentStep();
}

void TransformWorkspace::loadPresetPolygon(int presetIndex)
{
    if (presetIndex == 0) {
        // Default lecture triangle: A(1,1), B(4,1), C(2,3)
        setPolygonInEditor({{1.0, 1.0}, {4.0, 1.0}, {2.0, 3.0}});
    } else if (presetIndex == 1) {
        // Clean rectangle preset
        setPolygonInEditor({{1.0, 1.0}, {5.0, 1.0}, {5.0, 3.0}, {1.0, 3.0}});
    }
    updateActionButtons();
}

void TransformWorkspace::setPolygonInEditor(const Polygon2d& polygon)
{
    const QSignalBlocker blocker(m_vertexEditorTable);
    m_vertexEditorTable->setRowCount(static_cast<int>(polygon.size()));

    for (int row = 0; row < static_cast<int>(polygon.size()); ++row) {
        auto* labelItem = new QTableWidgetItem(QStringLiteral("V%1").arg(row));
        labelItem->setFlags(labelItem->flags() & ~Qt::ItemIsEditable);
        labelItem->setTextAlignment(Qt::AlignCenter);

        auto* xItem = new QTableWidgetItem(formatMatrixNumber(polygon[static_cast<std::size_t>(row)].x));
        xItem->setTextAlignment(Qt::AlignCenter);

        auto* yItem = new QTableWidgetItem(formatMatrixNumber(polygon[static_cast<std::size_t>(row)].y));
        yItem->setTextAlignment(Qt::AlignCenter);

        m_vertexEditorTable->setItem(row, 0, labelItem);
        m_vertexEditorTable->setItem(row, 1, xItem);
        m_vertexEditorTable->setItem(row, 2, yItem);
    }
}

Polygon2d TransformWorkspace::readPolygonFromEditor(bool* ok) const
{
    Polygon2d polygon;
    const int rows = m_vertexEditorTable->rowCount();
    if (rows < 3) {
        if (ok) {
            *ok = false;
        }
        return polygon;
    }

    polygon.reserve(static_cast<std::size_t>(rows));
    for (int row = 0; row < rows; ++row) {
        const QTableWidgetItem* xItem = m_vertexEditorTable->item(row, 1);
        const QTableWidgetItem* yItem = m_vertexEditorTable->item(row, 2);
        if (!xItem || !yItem) {
            if (ok) {
                *ok = false;
            }
            return {};
        }

        bool xOk = false;
        bool yOk = false;
        const double x = xItem->text().trimmed().toDouble(&xOk);
        const double y = yItem->text().trimmed().toDouble(&yOk);
        if (!xOk || !yOk || !std::isfinite(x) || !std::isfinite(y)) {
            if (ok) {
                *ok = false;
            }
            return {};
        }
        polygon.push_back(Point2d{x, y});
    }

    if (ok) {
        *ok = true;
    }
    return polygon;
}

void TransformWorkspace::onPresetChanged(int index)
{
    if (index == 0 || index == 1) {
        loadPresetPolygon(index);
    }
    invalidateTrace();
}

void TransformWorkspace::onVertexItemChanged(QTableWidgetItem* item)
{
    if (!item || item->column() == 0) {
        return;
    }

    bool ok = false;
    const double val = item->text().trimmed().toDouble(&ok);
    if (!ok || !std::isfinite(val)) {
        const QSignalBlocker blocker(m_vertexEditorTable);
        item->setText(QStringLiteral("0"));
    }

    {
        const QSignalBlocker comboBlocker(m_presetCombo);
        m_presetCombo->setCurrentIndex(2); // Custom
    }

    invalidateTrace();
}

void TransformWorkspace::addVertex()
{
    Polygon2d current = readPolygonFromEditor();
    Point2d nextPt{0.0, 0.0};
    if (!current.empty()) {
        nextPt = Point2d{current.back().x + 1.0, current.back().y};
    }
    current.push_back(nextPt);

    {
        const QSignalBlocker comboBlocker(m_presetCombo);
        m_presetCombo->setCurrentIndex(2); // Custom
    }
    setPolygonInEditor(current);
    updateActionButtons();
    invalidateTrace();
}

void TransformWorkspace::removeSelectedVertex()
{
    const int rows = m_vertexEditorTable->rowCount();
    if (rows <= 3) {
        return;
    }

    int targetRow = m_vertexEditorTable->currentRow();
    if (targetRow < 0 || targetRow >= rows) {
        targetRow = rows - 1;
    }

    Polygon2d current = readPolygonFromEditor();
    if (targetRow < static_cast<int>(current.size())) {
        current.erase(current.begin() + targetRow);
    }

    {
        const QSignalBlocker comboBlocker(m_presetCombo);
        m_presetCombo->setCurrentIndex(2); // Custom
    }
    setPolygonInEditor(current);
    updateActionButtons();
    invalidateTrace();
}

void TransformWorkspace::onTransformTypeChanged(int index)
{
    if (index >= 0 && index < m_paramStack->count()) {
        m_paramStack->setCurrentIndex(index);
    }
}

TransformOperation TransformWorkspace::readCurrentOperationInput() const
{
    TransformOperation op;
    op.type = static_cast<TransformType>(m_transformTypeCombo->currentData().toInt());

    switch (op.type) {
    case TransformType::Translation:
        op.tx = m_txSpin->value();
        op.ty = m_tySpin->value();
        break;
    case TransformType::Scaling:
        op.sx = m_sxSpin->value();
        op.sy = m_sySpin->value();
        break;
    case TransformType::Rotation:
        op.angleDegrees = m_angleSpin->value();
        op.pivot = Point2d{m_pivotXSpin->value(), m_pivotYSpin->value()};
        break;
    case TransformType::Reflection:
        op.reflectionAxis = static_cast<ReflectionAxis>(m_reflectionCombo->currentData().toInt());
        break;
    case TransformType::Shearing:
        op.shearAxis = static_cast<ShearAxis>(m_shearAxisCombo->currentData().toInt());
        op.shearFactor = m_shearFactorSpin->value();
        break;
    }
    return op;
}

void TransformWorkspace::applyOperationToBuilder(const TransformOperation& op)
{
    const int typeIndex = m_transformTypeCombo->findData(static_cast<int>(op.type));
    if (typeIndex >= 0) {
        const QSignalBlocker typeBlocker(m_transformTypeCombo);
        m_transformTypeCombo->setCurrentIndex(typeIndex);
        m_paramStack->setCurrentIndex(typeIndex);
    }

    switch (op.type) {
    case TransformType::Translation: {
        const QSignalBlocker bx(m_txSpin);
        const QSignalBlocker by(m_tySpin);
        m_txSpin->setValue(op.tx);
        m_tySpin->setValue(op.ty);
        break;
    }
    case TransformType::Scaling: {
        const QSignalBlocker bx(m_sxSpin);
        const QSignalBlocker by(m_sySpin);
        m_sxSpin->setValue(op.sx);
        m_sySpin->setValue(op.sy);
        break;
    }
    case TransformType::Rotation: {
        const QSignalBlocker ba(m_angleSpin);
        const QSignalBlocker bx(m_pivotXSpin);
        const QSignalBlocker by(m_pivotYSpin);
        m_angleSpin->setValue(op.angleDegrees);
        m_pivotXSpin->setValue(op.pivot.x);
        m_pivotYSpin->setValue(op.pivot.y);
        break;
    }
    case TransformType::Reflection: {
        const int axisIdx = m_reflectionCombo->findData(static_cast<int>(op.reflectionAxis));
        if (axisIdx >= 0) {
            const QSignalBlocker br(m_reflectionCombo);
            m_reflectionCombo->setCurrentIndex(axisIdx);
        }
        break;
    }
    case TransformType::Shearing: {
        const int shearIdx = m_shearAxisCombo->findData(static_cast<int>(op.shearAxis));
        if (shearIdx >= 0) {
            const QSignalBlocker bs(m_shearAxisCombo);
            m_shearAxisCombo->setCurrentIndex(shearIdx);
        }
        const QSignalBlocker bf(m_shearFactorSpin);
        m_shearFactorSpin->setValue(op.shearFactor);
        break;
    }
    }
}

void TransformWorkspace::applyOperationPreset(int exampleIndex)
{
    std::vector<TransformOperation> ops;

    switch (exampleIndex) {
    case 0: {
        TransformOperation op;
        op.type = TransformType::Translation;
        op.tx = 2.0;
        op.ty = 3.0;
        ops.push_back(op);
        break;
    }
    case 1: {
        TransformOperation op;
        op.type = TransformType::Scaling;
        op.sx = 2.0;
        op.sy = 1.5;
        ops.push_back(op);
        break;
    }
    case 2: {
        TransformOperation op;
        op.type = TransformType::Rotation;
        op.angleDegrees = 90.0;
        op.pivot = Point2d{0.0, 0.0};
        ops.push_back(op);
        break;
    }
    case 3: {
        TransformOperation op;
        op.type = TransformType::Rotation;
        op.angleDegrees = 90.0;
        op.pivot = Point2d{2.0, -1.0};
        ops.push_back(op);
        break;
    }
    case 4: {
        TransformOperation op;
        op.type = TransformType::Reflection;
        op.reflectionAxis = ReflectionAxis::XAxis;
        ops.push_back(op);
        break;
    }
    case 5: {
        TransformOperation op;
        op.type = TransformType::Shearing;
        op.shearAxis = ShearAxis::Horizontal;
        op.shearFactor = 1.0;
        ops.push_back(op);
        break;
    }
    case 6: {
        TransformOperation op;
        op.type = TransformType::Shearing;
        op.shearAxis = ShearAxis::Vertical;
        op.shearFactor = 1.0;
        ops.push_back(op);
        break;
    }
    case 7: {
        TransformOperation scaleOp;
        scaleOp.type = TransformType::Scaling;
        scaleOp.sx = 1.5;
        scaleOp.sy = 2.0;

        TransformOperation rotOp;
        rotOp.type = TransformType::Rotation;
        rotOp.angleDegrees = 90.0;
        rotOp.pivot = Point2d{0.0, 0.0};

        TransformOperation transOp;
        transOp.type = TransformType::Translation;
        transOp.tx = 3.0;
        transOp.ty = -1.0;

        ops.push_back(scaleOp);
        ops.push_back(rotOp);
        ops.push_back(transOp);
        break;
    }
    default:
        return;
    }

    applyOperationToBuilder(ops.front());
    m_operations = std::move(ops);
    refreshOperationListLabels();
    m_operationList->setCurrentRow(0);
    updateActionButtons();
}

void TransformWorkspace::markCustomExample()
{
    if (m_exampleCombo && m_exampleCombo->currentIndex() != 8) {
        const QSignalBlocker blocker(m_exampleCombo);
        m_exampleCombo->setCurrentIndex(8); // Custom
    }
}

void TransformWorkspace::onExampleSelected(int index)
{
    if (index >= 0 && index < 8) {
        applyOperationPreset(index);
    }
    invalidateTrace();
}

void TransformWorkspace::addOperation()
{
    m_operations.push_back(readCurrentOperationInput());
    refreshOperationListLabels();
    m_operationList->setCurrentRow(static_cast<int>(m_operations.size()) - 1);
    markCustomExample();
    updateActionButtons();
    invalidateTrace();
}

void TransformWorkspace::removeSelectedOperation()
{
    const int row = m_operationList->currentRow();
    if (row < 0 || row >= static_cast<int>(m_operations.size())) {
        return;
    }
    m_operations.erase(m_operations.begin() + row);
    refreshOperationListLabels();
    if (!m_operations.empty()) {
        m_operationList->setCurrentRow(std::min(row, static_cast<int>(m_operations.size()) - 1));
    }
    markCustomExample();
    updateActionButtons();
    invalidateTrace();
}

void TransformWorkspace::moveSelectedOperationUp()
{
    const int row = m_operationList->currentRow();
    if (row <= 0 || row >= static_cast<int>(m_operations.size())) {
        return;
    }
    std::swap(m_operations[static_cast<std::size_t>(row - 1)],
              m_operations[static_cast<std::size_t>(row)]);
    refreshOperationListLabels();
    m_operationList->setCurrentRow(row - 1);
    markCustomExample();
    updateActionButtons();
    invalidateTrace();
}

void TransformWorkspace::moveSelectedOperationDown()
{
    const int row = m_operationList->currentRow();
    if (row < 0 || row >= static_cast<int>(m_operations.size()) - 1) {
        return;
    }
    std::swap(m_operations[static_cast<std::size_t>(row)],
              m_operations[static_cast<std::size_t>(row + 1)]);
    refreshOperationListLabels();
    m_operationList->setCurrentRow(row + 1);
    markCustomExample();
    updateActionButtons();
    invalidateTrace();
}

void TransformWorkspace::onOperationSelectionChanged()
{
    updateActionButtons();
}

void TransformWorkspace::refreshOperationListLabels()
{
    const int savedRow = m_operationList->currentRow();
    const QSignalBlocker blocker(m_operationList);
    if (m_operationList->count() == static_cast<int>(m_operations.size())) {
        for (int i = 0; i < static_cast<int>(m_operations.size()); ++i) {
            if (QListWidgetItem* item = m_operationList->item(i)) {
                item->setText(formatOperationLabel(i + 1, m_operations[static_cast<std::size_t>(i)]));
            }
        }
    } else {
        m_operationList->clear();
        for (int i = 0; i < static_cast<int>(m_operations.size()); ++i) {
            m_operationList->addItem(
                formatOperationLabel(i + 1, m_operations[static_cast<std::size_t>(i)]));
        }
        if (savedRow >= 0 && savedRow < m_operationList->count()) {
            m_operationList->setCurrentRow(savedRow);
        }
    }
}

void TransformWorkspace::updateActionButtons()
{
    m_removeVertexBtn->setEnabled(m_vertexEditorTable->rowCount() > 3);

    const int row = m_operationList->currentRow();
    const int count = static_cast<int>(m_operations.size());
    const bool hasSelection = (row >= 0 && row < count);

    m_moveUpBtn->setEnabled(hasSelection && row > 0);
    m_moveDownBtn->setEnabled(hasSelection && row < count - 1);
    m_removeOpBtn->setEnabled(hasSelection);
}

void TransformWorkspace::runSequence()
{
    bool polygonOk = false;
    const Polygon2d polygon = readPolygonFromEditor(&polygonOk);
    if (!polygonOk) {
        invalidateTrace();
        m_invalidPolygonError = true;
        m_summaryLabel->setText(tr("Invalid vertex coordinates. Please enter finite numbers."));
        return;
    }

    m_invalidPolygonError = false;
    m_trace = generateTransformTrace(polygon, m_operations);
    m_traceValid = m_trace.isValid();
    if (!m_traceValid) {
        invalidateTrace();
        return;
    }

    m_canvas->clearPolygons();
    m_canvas->setWorldBounds(computeWorldBounds(m_trace));
    m_canvas->setOriginalPolygon(m_trace.originalPolygon);

    if (m_operations.empty()) {
        m_summaryLabel->setText(
            tr("Original polygon loaded (%1 vertices). Add operations and click Run Sequence.")
                .arg(m_trace.originalPolygon.size()));
    } else {
        QStringList matrixChain;
        for (int i = static_cast<int>(m_operations.size()); i >= 1; --i) {
            matrixChain << QStringLiteral("M%1").arg(i);
        }
        m_summaryLabel->setText(
            tr("Executed %1 transformation(s) on %2 vertices: v' = M_total * v where M_total = %3 (rightmost acts first).")
                .arg(m_operations.size())
                .arg(m_trace.originalPolygon.size())
                .arg(matrixChain.join(QStringLiteral(" * "))));
    }

    m_playbackBar->setStepCount(m_trace.stepCount());
    applyStepToUi(0);
}

void TransformWorkspace::onPlaybackStepChanged(int index)
{
    if (!m_traceValid) {
        return;
    }
    applyStepToUi(index);
}

void TransformWorkspace::invalidateTrace()
{
    m_traceValid = false;
    m_invalidPolygonError = false;
    m_trace.steps.clear();
    m_trace.finalPolygon.clear();

    m_playbackBar->setStepCount(0);
    m_canvas->clearPolygons();

    bool polygonOk = false;
    const Polygon2d preview = readPolygonFromEditor(&polygonOk);
    if (polygonOk && preview.size() >= 3) {
        TransformTrace previewTrace;
        previewTrace.originalPolygon = preview;
        m_canvas->setWorldBounds(computeWorldBounds(previewTrace));
        m_canvas->setOriginalPolygon(preview);
    }

    {
        const QSignalBlocker blocker(m_coordTraceTable);
        m_coordTraceTable->setRowCount(0);
    }

    updateMatrixGrid(m_appliedMatrixLabels, Matrix3x3::identity());
    updateMatrixGrid(m_compositeMatrixLabels, Matrix3x3::identity());

    m_summaryLabel->setText(tr("Inputs or sequence modified — click Run Sequence to execute."));
    m_stepValue->setText(QStringLiteral("-"));
    m_opValue->setText(QStringLiteral("-"));
    m_explanationValue->setText(tr("No active transformation trace. Press Run Sequence."));
}

void TransformWorkspace::applyStepToUi(int index)
{
    const TransformStep* step = m_trace.stepAt(index);
    if (!step) {
        return;
    }

    m_canvas->setOriginalPolygon(m_trace.originalPolygon);
    m_canvas->setTransformedPolygon(step->verticesAfter);

    m_stepValue->setText(tr("Step %1 / %2").arg(index + 1).arg(m_trace.stepCount()));
    if (step->operation.has_value()) {
        m_opValue->setText(formatOperationLabel(step->operationIndex + 1, *step->operation));
    } else {
        m_opValue->setText(tr("Initial State (Original Polygon)"));
    }

    updateMatrixGrid(m_appliedMatrixLabels, step->appliedMatrix);
    updateMatrixGrid(m_compositeMatrixLabels, step->compositeMatrix);
    m_explanationValue->setText(buildStepExplanation(*step));

    const QSignalBlocker blocker(m_coordTraceTable);
    const int count = static_cast<int>(step->verticesAfter.size());
    m_coordTraceTable->setRowCount(count);
    for (int row = 0; row < count; ++row) {
        const Point2d& before = step->verticesBefore[static_cast<std::size_t>(row)];
        const Point2d& after = step->verticesAfter[static_cast<std::size_t>(row)];

        auto makeItem = [](const QString& text) {
            auto* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };

        const QString beforeText = Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)")
                .arg(formatMatrixNumber(before.x), formatMatrixNumber(before.y)));
        const QString afterText = Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)")
                .arg(formatMatrixNumber(after.x), formatMatrixNumber(after.y)));

        m_coordTraceTable->setItem(row, 0, makeItem(Localization::ltrIsolateIfRtl(QStringLiteral("V%1").arg(row))));
        m_coordTraceTable->setItem(row, 1, makeItem(beforeText));
        m_coordTraceTable->setItem(row, 2, makeItem(afterText));
    }
}

void TransformWorkspace::updateMatrixGrid(const std::array<QLabel*, 9>& cells, const Matrix3x3& matrix)
{
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            QLabel* lbl = cells[static_cast<std::size_t>(r * 3 + c)];
            if (lbl) {
                lbl->setText(formatMatrixNumber(matrix.at(r, c)));
            }
        }
    }
}

QString TransformWorkspace::formatMatrixNumber(double value) const
{
    if (std::abs(value) < 1e-9) {
        value = 0.0;
    }
    const double rounded = std::round(value);
    if (std::abs(value - rounded) < 1e-6) {
        return QString::number(static_cast<long long>(rounded));
    }
    return QString::number(value, 'f', 2);
}

QString TransformWorkspace::formatOperationLabel(int orderNumber, const TransformOperation& op) const
{
    switch (op.type) {
    case TransformType::Translation:
        return tr("%1. Translate (%2, %3)")
            .arg(orderNumber)
            .arg(formatMatrixNumber(op.tx), formatMatrixNumber(op.ty));
    case TransformType::Scaling:
        return tr("%1. Scale (%2, %3)")
            .arg(orderNumber)
            .arg(formatMatrixNumber(op.sx), formatMatrixNumber(op.sy));
    case TransformType::Rotation:
        return tr("%1. Rotate %2° @ (%3, %4)")
            .arg(orderNumber)
            .arg(formatMatrixNumber(op.angleDegrees),
                 formatMatrixNumber(op.pivot.x),
                 formatMatrixNumber(op.pivot.y));
    case TransformType::Reflection: {
        QString axisName = tr("X-axis");
        if (op.reflectionAxis == ReflectionAxis::YAxis) {
            axisName = tr("Y-axis");
        } else if (op.reflectionAxis == ReflectionAxis::Origin) {
            axisName = tr("Origin");
        } else if (op.reflectionAxis == ReflectionAxis::LineYEqualsX) {
            axisName = tr("y = x");
        }
        return tr("%1. Reflect (%2)").arg(orderNumber).arg(axisName);
    }
    case TransformType::Shearing:
        return tr("%1. Shear %2 (%3)")
            .arg(orderNumber)
            .arg(op.shearAxis == ShearAxis::Horizontal ? tr("X") : tr("Y"),
                 formatMatrixNumber(op.shearFactor));
    }
    return QString::number(orderNumber);
}

QString TransformWorkspace::buildStepExplanation(const TransformStep& step) const
{
    const int displayStep = step.stepIndex + 1;

    if (!step.operation.has_value()) {
        return tr("Step %1 (initial state): unmodified original polygon before applying queued matrices (M_total = I, v' = I * v).")
            .arg(displayStep);
    }

    const int opNum = step.operationIndex + 1;
    const TransformOperation& op = *step.operation;
    switch (op.type) {
    case TransformType::Translation:
        return tr("Step %1: Applied M%2 = T(%3, %4) to column vectors v = [x, y, 1]^T; "
                  "M_total = M%2 * M_prev (rightmost matrix in M_total acts first on v).")
            .arg(displayStep)
            .arg(opNum)
            .arg(formatMatrixNumber(op.tx), formatMatrixNumber(op.ty));
    case TransformType::Scaling:
        return tr("Step %1: Applied origin scaling M%2 = S(%3, %4) (x' = %3*x, y' = %4*y); "
                  "M_total = M%2 * M_prev (rightmost matrix acts first).")
            .arg(displayStep)
            .arg(opNum)
            .arg(formatMatrixNumber(op.sx), formatMatrixNumber(op.sy));
    case TransformType::Rotation:
        if (op.pivot.x == 0.0 && op.pivot.y == 0.0) {
            return tr("Step %1: Applied counter-clockwise origin rotation M%2 = R(%3°); "
                      "M_total = M%2 * M_prev (rightmost matrix acts first).")
                .arg(displayStep)
                .arg(opNum)
                .arg(formatMatrixNumber(op.angleDegrees));
        }
        return tr("Step %1: Applied pivot rotation M%2 = T(%3, %4) * R(%5°) * T(%6, %7): "
                  "T(%6, %7) shifts pivot to origin, R(%5°) rotates about origin, and T(%3, %4) restores pivot; "
                  "M_total = M%2 * M_prev.")
            .arg(displayStep)
            .arg(opNum)
            .arg(formatMatrixNumber(op.pivot.x),
                 formatMatrixNumber(op.pivot.y),
                 formatMatrixNumber(op.angleDegrees),
                 formatMatrixNumber(-op.pivot.x),
                 formatMatrixNumber(-op.pivot.y));
    case TransformType::Reflection: {
        switch (op.reflectionAxis) {
        case ReflectionAxis::XAxis:
            return tr("Step %1: Reflected across X-axis (y = 0), matrix M_X = [[1,0,0],[0,-1,0],[0,0,1]] "
                      "(maps (x, y) -> (x, -y)) using M%2; M_total = M%2 * M_prev (rightmost matrix acts first).")
                .arg(displayStep)
                .arg(opNum);
        case ReflectionAxis::YAxis:
            return tr("Step %1: Reflected across Y-axis (x = 0), matrix M_Y = [[-1,0,0],[0,1,0],[0,0,1]] "
                      "(maps (x, y) -> (-x, y)) using M%2; M_total = M%2 * M_prev (rightmost matrix acts first).")
                .arg(displayStep)
                .arg(opNum);
        case ReflectionAxis::Origin:
            return tr("Step %1: Reflected across Origin (0, 0), matrix M_O = [[-1,0,0],[0,-1,0],[0,0,1]] "
                      "(maps (x, y) -> (-x, -y)) using M%2; M_total = M%2 * M_prev (rightmost matrix acts first).")
                .arg(displayStep)
                .arg(opNum);
        case ReflectionAxis::LineYEqualsX:
            return tr("Step %1: Reflected across Line y = x, matrix M_{y=x} = [[0,1,0],[1,0,0],[0,0,1]] "
                      "(swaps (x, y) -> (y, x)) using M%2; M_total = M%2 * M_prev (rightmost matrix acts first).")
                .arg(displayStep)
                .arg(opNum);
        }
        break;
    }
    case TransformType::Shearing: {
        if (op.shearAxis == ShearAxis::Horizontal) {
            return tr("Step %1: Applied horizontal shear (shx = %2, x' = x + %2*y) via M%3; "
                      "M_total = M%3 * M_prev (rightmost matrix acts first).")
                .arg(displayStep)
                .arg(formatMatrixNumber(op.shearFactor))
                .arg(opNum);
        }
        return tr("Step %1: Applied vertical shear (shy = %2, y' = y + %2*x) via M%3; "
                  "M_total = M%3 * M_prev (rightmost matrix acts first).")
            .arg(displayStep)
            .arg(formatMatrixNumber(op.shearFactor))
            .arg(opNum);
    }
    }
    return QStringLiteral("-");
}

Rect2d TransformWorkspace::computeWorldBounds(const TransformTrace& trace) const
{
    double minX = -10.0;
    double maxX = 10.0;
    double minY = -10.0;
    double maxY = 10.0;

    auto expandPoly = [&](const Polygon2d& poly) {
        for (const Point2d& p : poly) {
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
                continue;
            }
            minX = std::min(minX, std::floor(p.x) - 2.0);
            maxX = std::max(maxX, std::ceil(p.x) + 2.0);
            minY = std::min(minY, std::floor(p.y) - 2.0);
            maxY = std::max(maxY, std::ceil(p.y) + 2.0);
        }
    };

    expandPoly(trace.originalPolygon);
    for (const TransformStep& s : trace.steps) {
        expandPoly(s.verticesAfter);
    }

    return Rect2d{minX, minY, maxX, maxY};
}

void TransformWorkspace::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateResponsiveLayout();
}

void TransformWorkspace::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    updateResponsiveLayout();
}

void TransformWorkspace::updateResponsiveLayout()
{
    if (!m_rightGrid || !m_canvasCard || !m_rightPanel) {
        return;
    }

    const int availRightWidth = width() - 268 - 34;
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
        m_rightGrid->setColumnStretch(0, 1);
        m_rightGrid->setColumnStretch(1, 1);
        m_rightGrid->setRowStretch(0, 1);
        m_rightGrid->setRowStretch(1, 0);
    }
}

void TransformWorkspace::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void TransformWorkspace::retranslateUi()
{
    m_shapeHeading->setText(tr("Polygon Vertices"));
    m_presetLabel->setText(tr("Preset:"));
    {
        const QSignalBlocker blocker(m_presetCombo);
        if (m_presetCombo->count() >= 3) {
            m_presetCombo->setItemText(0, tr("Triangle"));
            m_presetCombo->setItemText(1, tr("Rectangle"));
            m_presetCombo->setItemText(2, tr("Custom"));
        }
    }
    m_vertexEditorTable->setHorizontalHeaderLabels({tr("Vertex"), tr("X"), tr("Y")});
    m_addVertexBtn->setText(tr("Add Vertex"));
    m_removeVertexBtn->setText(tr("Remove Vertex"));

    m_opHeading->setText(tr("Transformations Sequence"));
    m_exampleLabel->setText(tr("Example:"));
    {
        const QSignalBlocker blocker(m_exampleCombo);
        if (m_exampleCombo->count() >= 9) {
            m_exampleCombo->setItemText(0, tr("Translation"));
            m_exampleCombo->setItemText(1, tr("Scaling"));
            m_exampleCombo->setItemText(2, tr("Rotation"));
            m_exampleCombo->setItemText(3, tr("Arbitrary-Pivot Rotation"));
            m_exampleCombo->setItemText(4, tr("Reflection"));
            m_exampleCombo->setItemText(5, tr("Horizontal Shearing"));
            m_exampleCombo->setItemText(6, tr("Vertical Shearing"));
            m_exampleCombo->setItemText(7, tr("Composite Transformation"));
            m_exampleCombo->setItemText(8, tr("Custom"));
        }
    }

    m_typeLabel->setText(tr("Type:"));
    {
        const QSignalBlocker blocker(m_transformTypeCombo);
        if (m_transformTypeCombo->count() >= 5) {
            m_transformTypeCombo->setItemText(0, tr("Translation"));
            m_transformTypeCombo->setItemText(1, tr("Scaling"));
            m_transformTypeCombo->setItemText(2, tr("Rotation"));
            m_transformTypeCombo->setItemText(3, tr("Reflection"));
            m_transformTypeCombo->setItemText(4, tr("Shearing"));
        }
    }

    m_txLabel->setText(tr("tx:"));
    m_tyLabel->setText(tr("ty:"));
    m_sxLabel->setText(tr("sx:"));
    m_syLabel->setText(tr("sy:"));
    m_angleLabel->setText(tr("Angle:"));
    m_pivotXLabel->setText(tr("Px:"));
    m_pivotYLabel->setText(tr("Py:"));
    m_reflAxisLabel->setText(tr("Axis:"));
    {
        const QSignalBlocker blocker(m_reflectionCombo);
        if (m_reflectionCombo->count() >= 4) {
            m_reflectionCombo->setItemText(0, tr("X-axis (y = 0)"));
            m_reflectionCombo->setItemText(1, tr("Y-axis (x = 0)"));
            m_reflectionCombo->setItemText(2, tr("Origin (0, 0)"));
            m_reflectionCombo->setItemText(3, tr("Line y = x"));
        }
    }
    m_shearModeLabel->setText(tr("Mode:"));
    m_shearFactorLabel->setText(tr("Factor:"));
    {
        const QSignalBlocker blocker(m_shearAxisCombo);
        if (m_shearAxisCombo->count() >= 2) {
            m_shearAxisCombo->setItemText(0, tr("Horizontal (shx)"));
            m_shearAxisCombo->setItemText(1, tr("Vertical (shy)"));
        }
    }

    m_addOpBtn->setText(tr("Add Operation"));
    m_orderHintLabel->setText(tr("Applied top to bottom (rightmost matrix acts first on P)."));
    m_moveUpBtn->setText(tr("Up"));
    m_moveDownBtn->setText(tr("Down"));
    m_removeOpBtn->setText(tr("Remove"));
    m_runBtn->setText(tr("Run Sequence"));

    refreshOperationListLabels();

    m_legendOriginalLabel->setText(tr("Original Polygon"));
    m_legendTransformedLabel->setText(tr("Transformed Polygon"));
    m_detailsHeading->setText(tr("Step Details & Homogeneous Matrices"));
    m_stepKeyLabel->setText(tr("Step:"));
    m_opKeyLabel->setText(tr("Operation:"));
    m_appliedMatrixHeading->setText(tr("Applied M_k"));
    m_compositeMatrixHeading->setText(tr("Composite M_total"));
    m_traceHeading->setText(tr("Vertex Coordinates (Column Vectors)"));

    m_coordTraceTable->setHorizontalHeaderLabels({
        tr("Vertex"),
        tr("Before (x, y)"),
        tr("After (x', y')")
    });

    if (m_traceValid) {
        if (m_operations.empty()) {
            m_summaryLabel->setText(
                tr("Original polygon loaded (%1 vertices). Add operations and click Run Sequence.")
                    .arg(m_trace.originalPolygon.size()));
        } else {
            QStringList matrixChain;
            for (int i = static_cast<int>(m_operations.size()); i >= 1; --i) {
                matrixChain << QStringLiteral("M%1").arg(i);
            }
            m_summaryLabel->setText(
                tr("Executed %1 transformation(s) on %2 vertices: v' = M_total * v where M_total = %3 (rightmost acts first).")
                    .arg(m_operations.size())
                    .arg(m_trace.originalPolygon.size())
                    .arg(matrixChain.join(QStringLiteral(" * "))));
        }

        const int savedTraceRow = m_coordTraceTable->currentRow();
        const int savedTraceCol = m_coordTraceTable->currentColumn();
        applyStepToUi(m_playbackBar->currentStep());
        if (savedTraceRow >= 0 && savedTraceRow < m_coordTraceTable->rowCount()) {
            const QSignalBlocker blocker(m_coordTraceTable);
            m_coordTraceTable->setCurrentCell(savedTraceRow, std::max(0, savedTraceCol),
                                              QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
    } else if (m_invalidPolygonError) {
        m_summaryLabel->setText(tr("Invalid vertex coordinates. Please enter finite numbers."));
        m_explanationValue->setText(tr("No active transformation trace. Press Run Sequence."));
    } else {
        m_summaryLabel->setText(tr("Inputs or sequence modified — click Run Sequence to execute."));
        m_explanationValue->setText(tr("No active transformation trace. Press Run Sequence."));
    }
}
