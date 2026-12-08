#include "ui/workspaces/EllipseDrawingWorkspace.h"

#include "app/Localization.h"
#include "core/raster/EllipseAlgorithms.h"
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
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

QWidget* createEllipseLegendSwatch(const QString& colorHex,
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

QSpinBox* createEllipseSpinBox(int minVal, int maxVal, int defaultVal, const QString& objectName, QWidget* parent)
{
    auto* spin = new QSpinBox(parent);
    spin->setObjectName(objectName);
    spin->setLocale(QLocale::c());
    spin->setLayoutDirection(Qt::LeftToRight);
    spin->setRange(minVal, maxVal);
    spin->setValue(defaultVal);
    spin->setMinimumWidth(52);
    return spin;
}

} // namespace

EllipseDrawingWorkspace::EllipseDrawingWorkspace(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("ellipseDrawingWorkspace"));

    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setObjectName(QStringLiteral("rasterScrollArea"));
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto* container = new QWidget(scrollArea);
    container->setObjectName(QStringLiteral("rasterScrollContainer"));
    auto* rootLayout = new QVBoxLayout(container);
    rootLayout->setContentsMargins(14, 8, 14, 10);
    rootLayout->setSpacing(8);

    // Top control & mathematical summary card
    auto* controlCard = new QFrame(container);
    controlCard->setObjectName(QStringLiteral("ellipseControlCard"));
    auto* controlLayout = new QVBoxLayout(controlCard);
    controlLayout->setContentsMargins(12, 8, 12, 8);
    controlLayout->setSpacing(6);

    auto* headerGrid = new QGridLayout();
    headerGrid->setContentsMargins(0, 0, 0, 0);
    headerGrid->setHorizontalSpacing(8);
    headerGrid->setVerticalSpacing(5);

    m_algoLabel = new QLabel(tr("Algorithm:"), controlCard);
    m_algoLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_algorithmCombo = new QComboBox(controlCard);
    m_algorithmCombo->setObjectName(QStringLiteral("comboEllipseAlgorithm"));
    m_algorithmCombo->addItem(tr("Direct Cartesian"), static_cast<int>(EllipseAlgorithm::DirectCartesian));
    m_algorithmCombo->addItem(tr("Parametric"), static_cast<int>(EllipseAlgorithm::Parametric));
    m_algorithmCombo->addItem(tr("Polar"), static_cast<int>(EllipseAlgorithm::Polar));
    m_algorithmCombo->addItem(tr("Midpoint"), static_cast<int>(EllipseAlgorithm::Midpoint));
    m_algorithmCombo->setCurrentIndex(3); // Default to Midpoint Ellipse
    m_algorithmCombo->setMinimumWidth(178);

    auto* legendWidget = new QWidget(controlCard);
    auto* legendRow = new QHBoxLayout(legendWidget);
    legendRow->setContentsMargins(0, 0, 0, 0);
    legendRow->setSpacing(10);
    legendRow->addWidget(createEllipseLegendSwatch(
        QStringLiteral("#2563EB"), QStringLiteral("#1D4ED8"), tr("Ideal Ellipse"), legendWidget, &m_legendIdealLabel));
    legendRow->addWidget(createEllipseLegendSwatch(
        QStringLiteral("#1A6B7C"), QStringLiteral("#0F4C59"), tr("Plotted Pixel"), legendWidget, &m_legendPlottedLabel));
    legendRow->addWidget(createEllipseLegendSwatch(
        QStringLiteral("#F59E0B"), QStringLiteral("#92400E"), tr("Active Group"), legendWidget, &m_legendActiveLabel));

    m_exampleLabel = new QLabel(tr("Example:"), controlCard);
    m_exampleLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_exampleCombo = new QComboBox(controlCard);
    m_exampleCombo->setObjectName(QStringLiteral("comboEllipseExample"));
    m_exampleCombo->addItem(tr("Lecture Midpoint Example"));
    m_exampleCombo->addItem(tr("Standard Ellipse"));
    m_exampleCombo->addItem(tr("Custom"));
    m_exampleCombo->setCurrentIndex(1); // Matches default (0, 0), rx=8, ry=5
    m_exampleCombo->setMinimumWidth(178);

    m_runButton = new QPushButton(tr("Run Algorithm"), controlCard);
    m_runButton->setObjectName(QStringLiteral("btnRunEllipseAlgorithm"));
    m_runButton->setProperty("runAction", true);
    m_runButton->setCursor(Qt::PointingHandCursor);
    m_runButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    headerGrid->addWidget(m_algoLabel, 0, 0);
    headerGrid->addWidget(m_algorithmCombo, 0, 1);
    headerGrid->addWidget(legendWidget, 0, 3, Qt::AlignRight | Qt::AlignVCenter);
    headerGrid->addWidget(m_exampleLabel, 1, 0);
    headerGrid->addWidget(m_exampleCombo, 1, 1);
    headerGrid->addWidget(m_runButton, 1, 3, Qt::AlignRight | Qt::AlignVCenter);
    headerGrid->setColumnStretch(2, 1);

    auto* inputRow = new QHBoxLayout();
    inputRow->setContentsMargins(0, 0, 0, 0);
    inputRow->setSpacing(6);

    m_xcLabel = new QLabel(tr("Xc:"), controlCard);
    m_xcLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_xcSpin = createEllipseSpinBox(-100, 100, 0, QStringLiteral("spinEllipseXc"), controlCard);

    m_ycLabel = new QLabel(tr("Yc:"), controlCard);
    m_ycLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_ycSpin = createEllipseSpinBox(-100, 100, 0, QStringLiteral("spinEllipseYc"), controlCard);

    m_rxLabel = new QLabel(tr("Rx:"), controlCard);
    m_rxLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_rxSpin = createEllipseSpinBox(0, 100, 8, QStringLiteral("spinEllipseRx"), controlCard);

    m_ryLabel = new QLabel(tr("Ry:"), controlCard);
    m_ryLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_rySpin = createEllipseSpinBox(0, 100, 5, QStringLiteral("spinEllipseRy"), controlCard);

    m_deltaThetaLabel = new QLabel(tr("Step Angle:"), controlCard);
    m_deltaThetaLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_deltaThetaSpin = new QDoubleSpinBox(controlCard);
    m_deltaThetaSpin->setObjectName(QStringLiteral("spinEllipseDeltaTheta"));
    m_deltaThetaSpin->setLocale(QLocale::c());
    m_deltaThetaSpin->setLayoutDirection(Qt::LeftToRight);
    m_deltaThetaSpin->setRange(0.5, 90.0);
    m_deltaThetaSpin->setDecimals(1);
    m_deltaThetaSpin->setSingleStep(1.0);
    m_deltaThetaSpin->setValue(5.0);
    m_deltaThetaSpin->setSuffix(QStringLiteral("°"));
    m_deltaThetaSpin->setMinimumWidth(62);

    inputRow->addWidget(m_xcLabel);
    inputRow->addWidget(m_xcSpin);
    inputRow->addSpacing(2);
    inputRow->addWidget(m_ycLabel);
    inputRow->addWidget(m_ycSpin);
    inputRow->addSpacing(4);
    inputRow->addWidget(m_rxLabel);
    inputRow->addWidget(m_rxSpin);
    inputRow->addSpacing(2);
    inputRow->addWidget(m_ryLabel);
    inputRow->addWidget(m_rySpin);
    inputRow->addSpacing(6);
    inputRow->addWidget(m_deltaThetaLabel);
    inputRow->addWidget(m_deltaThetaSpin);
    inputRow->addStretch(1);

    m_summaryLabel = new QLabel(controlCard);
    m_summaryLabel->setObjectName(QStringLiteral("lblTraceSummary"));
    m_summaryLabel->setWordWrap(true);
    m_summaryLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);

    controlLayout->addLayout(headerGrid);
    controlLayout->addLayout(inputRow);
    controlLayout->addWidget(m_summaryLabel);
    rootLayout->addWidget(controlCard);

    // Workspace body: Canvas + PlaybackBar (left), Step Details + Calculation Table (right)
    auto* bodyLayout = new QHBoxLayout();
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(12);

    auto* canvasCard = new QFrame(container);
    canvasCard->setObjectName(QStringLiteral("demoCanvasCard"));
    canvasCard->setMinimumWidth(260);
    auto* canvasLayout = new QVBoxLayout(canvasCard);
    canvasLayout->setContentsMargins(12, 12, 12, 12);
    canvasLayout->setSpacing(8);

    m_canvas = new CanvasWidget(canvasCard);
    canvasLayout->addWidget(m_canvas, 1);

    auto* divider = new QFrame(canvasCard);
    divider->setObjectName(QStringLiteral("cardDivider"));
    divider->setFrameShape(QFrame::HLine);
    canvasLayout->addWidget(divider);

    m_playbackBar = new PlaybackBar(canvasCard);
    canvasLayout->addWidget(m_playbackBar);

    bodyLayout->addWidget(canvasCard, 4);

    auto* sideCol = new QVBoxLayout();
    sideCol->setContentsMargins(0, 0, 0, 0);
    sideCol->setSpacing(10);

    auto* infoCard = new QFrame(container);
    infoCard->setObjectName(QStringLiteral("stepInfoCard"));
    infoCard->setMinimumWidth(280);
    auto* infoLayout = new QVBoxLayout(infoCard);
    infoLayout->setContentsMargins(12, 8, 12, 8);
    infoLayout->setSpacing(5);

    m_infoHeading = new QLabel(tr("Current Step Details"), infoCard);
    m_infoHeading->setObjectName(QStringLiteral("panelHeading"));
    infoLayout->addWidget(m_infoHeading);

    auto* infoGrid = new QGridLayout();
    infoGrid->setContentsMargins(0, 0, 0, 0);
    infoGrid->setHorizontalSpacing(10);
    infoGrid->setVerticalSpacing(2);

    auto addInfoRow = [infoGrid, infoCard](int row, const QString& keyText, QLabel** outKey, QLabel** outVal, const QString& objName) {
        auto* keyLbl = new QLabel(keyText, infoCard);
        keyLbl->setObjectName(QStringLiteral("infoKeyLabel"));
        auto* valLbl = new QLabel(QStringLiteral("-"), infoCard);
        valLbl->setObjectName(objName);
        valLbl->setProperty("infoValue", true);
        infoGrid->addWidget(keyLbl, row, 0);
        infoGrid->addWidget(valLbl, row, 1);
        *outKey = keyLbl;
        *outVal = valLbl;
    };

    addInfoRow(0, tr("Step:"), &m_stepKeyLabel, &m_stepValue, QStringLiteral("lblEllipseStepValue"));
    addInfoRow(1, tr("Region / Local:"), &m_regionLocalKeyLabel, &m_regionLocalValue, QStringLiteral("lblEllipseRegionLocalValue"));
    addInfoRow(2, tr("Algorithm:"), &m_algoKeyLabel, &m_algorithmValue, QStringLiteral("lblEllipseAlgorithmValue"));
    addInfoRow(3, tr("dx / dy:"), &m_dxDyKeyLabel, &m_dxDyValue, QStringLiteral("lblEllipseDxDyValue"));
    addInfoRow(4, tr("Decision:"), &m_decisionKeyLabel, &m_decisionValue, QStringLiteral("lblEllipseDecisionValue"));
    addInfoRow(5, tr("Pixels in Step:"), &m_pixelsKeyLabel, &m_pixelsCountValue, QStringLiteral("lblEllipsePixelsValue"));
    m_dxDyValue->setLayoutDirection(Qt::LeftToRight);
    m_decisionValue->setLayoutDirection(Qt::LeftToRight);
    infoGrid->setColumnStretch(1, 1);

    m_explanationValue = new QLabel(QStringLiteral("-"), infoCard);
    m_explanationValue->setObjectName(QStringLiteral("lblStepExplanation"));
    m_explanationValue->setWordWrap(true);

    infoLayout->addLayout(infoGrid);
    infoLayout->addWidget(m_explanationValue);
    sideCol->addWidget(infoCard);

    auto* tableCard = new QFrame(container);
    tableCard->setObjectName(QStringLiteral("stepTableCard"));
    tableCard->setMinimumWidth(280);
    auto* tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(12, 8, 12, 8);
    tableLayout->setSpacing(5);

    m_tableHeading = new QLabel(tr("Step Calculation Table"), tableCard);
    m_tableHeading->setObjectName(QStringLiteral("panelHeading"));
    tableLayout->addWidget(m_tableHeading);

    m_stepTable = new QTableWidget(tableCard);
    m_stepTable->setObjectName(QStringLiteral("stepTable"));
    m_stepTable->setColumnCount(8);
    m_stepTable->setHorizontalHeaderLabels({
        tr("Step"),
        tr("Region"),
        tr("Local"),
        tr("Calc / dx,dy"),
        tr("P Before"),
        tr("Move"),
        tr("P After"),
        tr("New")
    });
    m_stepTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_stepTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_stepTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_stepTable->setAlternatingRowColors(true);
    m_stepTable->setWordWrap(false);
    m_stepTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_stepTable->setMinimumHeight(128);
    m_stepTable->verticalHeader()->setVisible(false);
    m_stepTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_stepTable->horizontalHeader()->setStretchLastSection(true);
    tableLayout->addWidget(m_stepTable, 1);

    sideCol->addWidget(tableCard, 1);
    bodyLayout->addLayout(sideCol, 6);

    rootLayout->addLayout(bodyLayout, 1);
    scrollArea->setWidget(container);
    outerLayout->addWidget(scrollArea);

    connect(m_runButton, &QPushButton::clicked, this, &EllipseDrawingWorkspace::runAlgorithm);
    connect(m_algorithmCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &EllipseDrawingWorkspace::onAlgorithmChanged);
    connect(m_exampleCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &EllipseDrawingWorkspace::onExampleSelected);
    connect(m_xcSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &EllipseDrawingWorkspace::onInputsModified);
    connect(m_ycSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &EllipseDrawingWorkspace::onInputsModified);
    connect(m_rxSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &EllipseDrawingWorkspace::onInputsModified);
    connect(m_rySpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &EllipseDrawingWorkspace::onInputsModified);
    connect(m_deltaThetaSpin, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, &EllipseDrawingWorkspace::onInputsModified);

    connect(m_playbackBar, &PlaybackBar::stepChanged,
            this, &EllipseDrawingWorkspace::onPlaybackStepChanged);
    connect(m_stepTable, &QTableWidget::itemSelectionChanged,
            this, &EllipseDrawingWorkspace::onTableSelectionChanged);

    updateAngularControlState();
    runAlgorithm();
}

CanvasWidget* EllipseDrawingWorkspace::canvas() const
{
    return m_canvas;
}

PlaybackBar* EllipseDrawingWorkspace::playbackBar() const
{
    return m_playbackBar;
}

QTableWidget* EllipseDrawingWorkspace::stepTable() const
{
    return m_stepTable;
}

const EllipseTrace& EllipseDrawingWorkspace::currentTrace() const
{
    return m_trace;
}

bool EllipseDrawingWorkspace::hasValidTrace() const
{
    return m_traceValid;
}

EllipseAlgorithm EllipseDrawingWorkspace::selectedAlgorithm() const
{
    return static_cast<EllipseAlgorithm>(m_algorithmCombo->currentData().toInt());
}

int EllipseDrawingWorkspace::currentStep() const
{
    return m_playbackBar->currentStep();
}

void EllipseDrawingWorkspace::runAlgorithm()
{
    const Point2i center{m_xcSpin->value(), m_ycSpin->value()};
    const int rx = m_rxSpin->value();
    const int ry = m_rySpin->value();
    const double deltaTheta = m_deltaThetaSpin->value();
    const EllipseAlgorithm algo = selectedAlgorithm();

    switch (algo) {
    case EllipseAlgorithm::DirectCartesian:
        m_trace = generateDirectCartesianEllipse(center, rx, ry);
        break;
    case EllipseAlgorithm::Parametric:
        m_trace = generateParametricEllipse(center, rx, ry, deltaTheta);
        break;
    case EllipseAlgorithm::Polar:
        m_trace = generatePolarEllipse(center, rx, ry, deltaTheta);
        break;
    case EllipseAlgorithm::Midpoint:
        m_trace = generateMidpointEllipse(center, rx, ry);
        break;
    }

    m_traceValid = m_trace.isValid();
    if (!m_traceValid) {
        invalidateTrace();
        return;
    }

    m_canvas->setWorldBounds(computeWorldBounds(center, rx, ry));
    if (rx > 0 || ry > 0) {
        m_canvas->setReferenceEllipse(
            Point2d{static_cast<double>(center.x), static_cast<double>(center.y)},
            static_cast<double>(rx),
            static_cast<double>(ry));
    } else {
        m_canvas->clearReferenceGeometry();
    }

    updateParametersSummary();
    populateTable();

    m_playbackBar->setStepCount(m_trace.stepCount());
    applyStepToUi(0);
}

void EllipseDrawingWorkspace::onAlgorithmChanged(int /*index*/)
{
    updateAngularControlState();
    invalidateTrace();
}

void EllipseDrawingWorkspace::applyExamplePreset(int index)
{
    const QSignalBlocker bxc(m_xcSpin);
    const QSignalBlocker byc(m_ycSpin);
    const QSignalBlocker brx(m_rxSpin);
    const QSignalBlocker bry(m_rySpin);

    if (index == 0) {
        // Lecture Midpoint Example: (0, 0), rx = 6, ry = 4
        m_xcSpin->setValue(0);
        m_ycSpin->setValue(0);
        m_rxSpin->setValue(6);
        m_rySpin->setValue(4);
    } else if (index == 1) {
        // Standard Ellipse: (0, 0), rx = 8, ry = 5
        m_xcSpin->setValue(0);
        m_ycSpin->setValue(0);
        m_rxSpin->setValue(8);
        m_rySpin->setValue(5);
    }
}

void EllipseDrawingWorkspace::onExampleSelected(int index)
{
    applyExamplePreset(index);
    invalidateTrace();
}

void EllipseDrawingWorkspace::onInputsModified()
{
    QObject* src = sender();
    const bool geometryChanged =
        (src == m_xcSpin || src == m_ycSpin || src == m_rxSpin || src == m_rySpin);
    if (geometryChanged && m_exampleCombo && m_exampleCombo->currentIndex() != 2) {
        const QSignalBlocker blocker(m_exampleCombo);
        m_exampleCombo->setCurrentIndex(2); // Custom
    }
    invalidateTrace();
}

void EllipseDrawingWorkspace::onPlaybackStepChanged(int index)
{
    if (!m_traceValid) {
        return;
    }
    applyStepToUi(index);
}

void EllipseDrawingWorkspace::onTableSelectionChanged()
{
    if (!m_traceValid) {
        return;
    }

    const auto selectedRows = m_stepTable->selectionModel()->selectedRows();
    if (selectedRows.isEmpty()) {
        return;
    }

    const int row = selectedRows.first().row();
    if (row >= 0 && row < m_trace.stepCount() && row != m_playbackBar->currentStep()) {
        m_playbackBar->setCurrentStep(row);
    }
}

void EllipseDrawingWorkspace::updateAngularControlState()
{
    const EllipseAlgorithm algo = selectedAlgorithm();
    const bool isAngular = (algo == EllipseAlgorithm::Parametric || algo == EllipseAlgorithm::Polar);
    m_deltaThetaLabel->setEnabled(isAngular);
    m_deltaThetaSpin->setEnabled(isAngular);
}

void EllipseDrawingWorkspace::invalidateTrace()
{
    m_traceValid = false;
    m_trace.steps.clear();
    m_trace.cumulativePixels.clear();

    m_playbackBar->setStepCount(0);
    m_canvas->clearPlottedPixels();
    m_canvas->clearCurrentPixels();
    m_canvas->clearReferenceGeometry();

    {
        const QSignalBlocker blocker(m_stepTable);
        m_stepTable->setRowCount(0);
    }

    m_summaryLabel->setText(tr("Parameters modified — click Run Algorithm to generate a fresh trace."));
    m_stepValue->setText(QStringLiteral("-"));
    m_regionLocalValue->setText(QStringLiteral("-"));
    m_algorithmValue->setText(algorithmDisplayName(selectedAlgorithm()));
    m_dxDyValue->setText(QStringLiteral("-"));
    m_decisionValue->setText(QStringLiteral("-"));
    m_pixelsCountValue->setText(QStringLiteral("-"));
    m_explanationValue->setText(tr("No active trace. Press Run Algorithm to execute."));
}

void EllipseDrawingWorkspace::updateParametersSummary()
{
    if (!m_traceValid) {
        return;
    }

    if (m_trace.isDegenerate) {
        if (m_trace.rx == 0 && m_trace.ry > 0) {
            m_summaryLabel->setText(
                tr("%1 (Degenerate Vertical Line): center = (%2, %3), rx = %4, ry = %5, steps = %6")
                    .arg(algorithmDisplayName(m_trace.algorithm))
                    .arg(m_trace.center.x)
                    .arg(m_trace.center.y)
                    .arg(m_trace.rx)
                    .arg(m_trace.ry)
                    .arg(m_trace.stepCount()));
        } else if (m_trace.ry == 0 && m_trace.rx > 0) {
            m_summaryLabel->setText(
                tr("%1 (Degenerate Horizontal Line): center = (%2, %3), rx = %4, ry = %5, steps = %6")
                    .arg(algorithmDisplayName(m_trace.algorithm))
                    .arg(m_trace.center.x)
                    .arg(m_trace.center.y)
                    .arg(m_trace.rx)
                    .arg(m_trace.ry)
                    .arg(m_trace.stepCount()));
        } else {
            m_summaryLabel->setText(
                tr("%1 (Degenerate Single Point): center = (%2, %3), rx = %4, ry = %5, steps = %6")
                    .arg(algorithmDisplayName(m_trace.algorithm))
                    .arg(m_trace.center.x)
                    .arg(m_trace.center.y)
                    .arg(m_trace.rx)
                    .arg(m_trace.ry)
                    .arg(m_trace.stepCount()));
        }
        return;
    }

    switch (m_trace.algorithm) {
    case EllipseAlgorithm::DirectCartesian:
        m_summaryLabel->setText(
            tr("Direct Cartesian: center = (%1, %2), rx = %3, ry = %4, 4-way symmetry over x = 0..%3")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.rx)
                .arg(m_trace.ry));
        break;
    case EllipseAlgorithm::Parametric:
        m_summaryLabel->setText(
            tr("Parametric: center = (%1, %2), rx = %3, ry = %4, step = %5°, samples (0°..90°) = %6")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.rx)
                .arg(m_trace.ry)
                .arg(QString::number(m_trace.deltaThetaDegrees, 'f', 1))
                .arg(m_trace.stepCount()));
        break;
    case EllipseAlgorithm::Polar:
        m_summaryLabel->setText(
            tr("Polar: center = (%1, %2), rx = %3, ry = %4, step = %5°, samples (0°..90°) = %6")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.rx)
                .arg(m_trace.ry)
                .arg(QString::number(m_trace.deltaThetaDegrees, 'f', 1))
                .arg(m_trace.stepCount()));
        break;
    case EllipseAlgorithm::Midpoint:
        m_summaryLabel->setText(
            tr("Midpoint Ellipse: center = (%1, %2), rx = %3, ry = %4 | p1_0 = ry^2 - rx^2*ry + 0.25*rx^2 = %5 | R1->R2 at 2*ry^2*x >= 2*rx^2*y (p2_0 = %6)")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.rx)
                .arg(m_trace.ry)
                .arg(formatDecisionParameter(m_trace.initialP1))
                .arg(m_trace.initialP2.has_value()
                         ? formatDecisionParameter(*m_trace.initialP2)
                         : QStringLiteral("-")));
        break;
    }
}

void EllipseDrawingWorkspace::populateTable()
{
    const QSignalBlocker blocker(m_stepTable);
    m_stepTable->setRowCount(m_trace.stepCount());

    for (int row = 0; row < m_trace.stepCount(); ++row) {
        const EllipseStep* step = m_trace.stepAt(row);
        if (!step) {
            continue;
        }

        const QString regionText = regionDisplayName(step->region);
        const QString localText = Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)")
                .arg(step->localPoint.x)
                .arg(step->localPoint.y));

        QString calcText = QStringLiteral("-");
        if (m_trace.isDegenerate) {
            calcText = Localization::ltrIsolateIfRtl(
                QStringLiteral("(%1, %2)")
                    .arg(step->localPoint.x)
                    .arg(step->localPoint.y));
        } else if (m_trace.algorithm == EllipseAlgorithm::DirectCartesian && step->calculatedY.has_value()) {
            calcText = Localization::ltrIsolateIfRtl(
                QStringLiteral("y = %1").arg(QString::number(*step->calculatedY, 'f', 3)));
        } else if (m_trace.algorithm == EllipseAlgorithm::Parametric &&
                   step->angleDegrees.has_value() &&
                   step->calculatedX.has_value() &&
                   step->calculatedY.has_value()) {
            calcText = Localization::ltrIsolateIfRtl(
                QStringLiteral("%1° (%2, %3)")
                    .arg(QString::number(*step->angleDegrees, 'f', 1))
                    .arg(QString::number(*step->calculatedX, 'f', 2))
                    .arg(QString::number(*step->calculatedY, 'f', 2)));
        } else if (m_trace.algorithm == EllipseAlgorithm::Polar &&
                   step->angleDegrees.has_value() &&
                   step->radialDistance.has_value() &&
                   step->calculatedX.has_value() &&
                   step->calculatedY.has_value()) {
            calcText = Localization::ltrIsolateIfRtl(
                QStringLiteral("%1° r=%2 (%3, %4)")
                    .arg(QString::number(*step->angleDegrees, 'f', 1))
                    .arg(QString::number(*step->radialDistance, 'f', 2))
                    .arg(QString::number(*step->calculatedX, 'f', 2))
                    .arg(QString::number(*step->calculatedY, 'f', 2)));
        } else if (m_trace.algorithm == EllipseAlgorithm::Midpoint &&
                   step->dx.has_value() &&
                   step->dy.has_value()) {
            calcText = Localization::ltrIsolateIfRtl(
                QStringLiteral("dx=%1, dy=%2").arg(*step->dx).arg(*step->dy));
        }

        const QString pBeforeText = step->decisionBefore.has_value()
            ? Localization::ltrIsolateIfRtl(formatDecisionParameter(*step->decisionBefore))
            : QStringLiteral("-");
        const QString moveText = movementDisplayName(step->movement);
        const QString pAfterText = step->decisionAfter.has_value()
            ? Localization::ltrIsolateIfRtl(formatDecisionParameter(*step->decisionAfter))
            : QStringLiteral("-");
        const QString newCountText = QString::number(step->plottedPixels.size());

        auto makeItem = [](const QString& text) {
            auto* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };

        m_stepTable->setItem(row, 0, makeItem(QString::number(step->stepIndex + 1)));
        m_stepTable->setItem(row, 1, makeItem(regionText));
        m_stepTable->setItem(row, 2, makeItem(localText));
        m_stepTable->setItem(row, 3, makeItem(calcText));
        m_stepTable->setItem(row, 4, makeItem(pBeforeText));
        m_stepTable->setItem(row, 5, makeItem(moveText));
        m_stepTable->setItem(row, 6, makeItem(pAfterText));
        m_stepTable->setItem(row, 7, makeItem(newCountText));
    }
}

void EllipseDrawingWorkspace::applyStepToUi(int index)
{
    const EllipseStep* current = m_trace.stepAt(index);
    if (!current) {
        m_canvas->clearPlottedPixels();
        m_canvas->clearCurrentPixels();
        return;
    }

    std::vector<Point2i> cumulative;
    for (int i = 0; i <= index; ++i) {
        if (const EllipseStep* s = m_trace.stepAt(i)) {
            cumulative.insert(cumulative.end(), s->plottedPixels.begin(), s->plottedPixels.end());
        }
    }

    m_canvas->setPlottedPixels(cumulative);
    m_canvas->setCurrentPixels(current->activePixels);

    {
        const QSignalBlocker blocker(m_stepTable);
        const QSignalBlocker selBlocker(m_stepTable->selectionModel());
        const int colCount = m_stepTable->columnCount();
        const int col = (colCount > 0) ? std::clamp(m_stepTable->currentColumn(), 0, colCount - 1) : 0;
        m_stepTable->setCurrentCell(index, col, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        if (QTableWidgetItem* item = m_stepTable->item(index, 0)) {
            m_stepTable->scrollToItem(item);
        }
    }

    m_stepValue->setText(tr("Step %1 / %2").arg(index + 1).arg(m_trace.stepCount()));
    if (current->region != EllipseRegion::None) {
        m_regionLocalValue->setText(
            tr("%1 — (%2, %3)")
                .arg(regionDisplayName(current->region))
                .arg(current->localPoint.x)
                .arg(current->localPoint.y));
    } else {
        m_regionLocalValue->setText(Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)").arg(current->localPoint.x).arg(current->localPoint.y)));
    }

    m_algorithmValue->setText(algorithmDisplayName(m_trace.algorithm));

    if (current->dx.has_value() && current->dy.has_value()) {
        m_dxDyValue->setText(Localization::ltrIsolateIfRtl(
            QStringLiteral("dx = %1, dy = %2").arg(*current->dx).arg(*current->dy)));
    } else {
        m_dxDyValue->setText(QStringLiteral("-"));
    }

    if (current->decisionBefore.has_value() && current->decisionAfter.has_value()) {
        const QString pLabel = (current->region == EllipseRegion::Region2)
            ? QStringLiteral("p2")
            : QStringLiteral("p1");
        m_decisionValue->setText(
            tr("%1: %2 -> %3 (%4)")
                .arg(pLabel,
                     formatDecisionParameter(*current->decisionBefore),
                     formatDecisionParameter(*current->decisionAfter),
                     movementDisplayName(current->movement)));
    } else {
        m_decisionValue->setText(QStringLiteral("-"));
    }

    m_pixelsCountValue->setText(
        tr("%1 active / %2 new (%3 total)")
            .arg(current->activePixels.size())
            .arg(current->plottedPixels.size())
            .arg(cumulative.size()));

    m_explanationValue->setText(buildStepExplanation(*current));
}

QString EllipseDrawingWorkspace::algorithmDisplayName(EllipseAlgorithm algorithm) const
{
    switch (algorithm) {
    case EllipseAlgorithm::DirectCartesian:
        return tr("Direct Cartesian");
    case EllipseAlgorithm::Parametric:
        return tr("Parametric");
    case EllipseAlgorithm::Polar:
        return tr("Polar");
    case EllipseAlgorithm::Midpoint:
        return tr("Midpoint");
    }
    return tr("Midpoint");
}

QString EllipseDrawingWorkspace::regionDisplayName(EllipseRegion region) const
{
    switch (region) {
    case EllipseRegion::None:
        return QStringLiteral("-");
    case EllipseRegion::Region1:
        return tr("R1");
    case EllipseRegion::Region2:
        return tr("R2");
    }
    return QStringLiteral("-");
}

QString EllipseDrawingWorkspace::movementDisplayName(EllipseMove movement) const
{
    switch (movement) {
    case EllipseMove::Sample:
        return tr("Sample");
    case EllipseMove::East:
        return tr("E");
    case EllipseMove::South:
        return tr("S");
    case EllipseMove::SouthEast:
        return tr("SE");
    case EllipseMove::Degenerate:
        return tr("Degen");
    }
    return QStringLiteral("-");
}

QString EllipseDrawingWorkspace::formatDecisionParameter(double value) const
{
    if (std::abs(value - std::round(value)) < 1e-6) {
        return QString::number(static_cast<long long>(std::llround(value)));
    }
    return QString::number(value, 'f', 2);
}

QString EllipseDrawingWorkspace::buildStepExplanation(const EllipseStep& step) const
{
    const int displayStep = step.stepIndex + 1;

    if (m_trace.isDegenerate) {
        return tr("Step %1: Degenerate ellipse boundary at local (%2, %3) plotted via 4-way symmetry "
                  "(%4 unique active pixels) without division by zero.")
            .arg(displayStep)
            .arg(step.localPoint.x)
            .arg(step.localPoint.y)
            .arg(step.activePixels.size());
    }

    switch (m_trace.algorithm) {
    case EllipseAlgorithm::DirectCartesian:
        return tr("Step %1: Evaluated y = ry*sqrt(1 - x^2/rx^2) = %2 at x = %3, rounded to (%3, %4), "
                  "and plotted 4-way symmetry (%5 unique pixels around (%6, %7)).")
            .arg(displayStep)
            .arg(QString::number(step.calculatedY.value_or(0.0), 'f', 3))
            .arg(step.localPoint.x)
            .arg(step.localPoint.y)
            .arg(step.activePixels.size())
            .arg(m_trace.center.x)
            .arg(m_trace.center.y);

    case EllipseAlgorithm::Parametric:
        return tr("Step %1 (θ = %2°): Evaluated x = rx*cos(θ) = %3 and y = ry*sin(θ) = %4, "
                  "rounded to local (%5, %6) with 4-way symmetry (%7 unique pixels).")
            .arg(displayStep)
            .arg(QString::number(step.angleDegrees.value_or(0.0), 'f', 1))
            .arg(QString::number(step.calculatedX.value_or(0.0), 'f', 3))
            .arg(QString::number(step.calculatedY.value_or(0.0), 'f', 3))
            .arg(step.localPoint.x)
            .arg(step.localPoint.y)
            .arg(step.activePixels.size());

    case EllipseAlgorithm::Polar:
        return tr("Step %1 (θ = %2°): Evaluated r(θ) = 1/sqrt(cos^2(θ)/rx^2 + sin^2(θ)/ry^2) = %3, "
                  "giving (%4, %5) -> local (%6, %7) with 4-way symmetry (%8 unique pixels).")
            .arg(displayStep)
            .arg(QString::number(step.angleDegrees.value_or(0.0), 'f', 1))
            .arg(QString::number(step.radialDistance.value_or(0.0), 'f', 3))
            .arg(QString::number(step.calculatedX.value_or(0.0), 'f', 3))
            .arg(QString::number(step.calculatedY.value_or(0.0), 'f', 3))
            .arg(step.localPoint.x)
            .arg(step.localPoint.y)
            .arg(step.activePixels.size());

    case EllipseAlgorithm::Midpoint: {
        const double pBefore = step.decisionBefore.value_or(0.0);
        const double pAfter = step.decisionAfter.value_or(0.0);
        const std::int64_t rxSq = static_cast<std::int64_t>(m_trace.rx) * m_trace.rx;
        const std::int64_t rySq = static_cast<std::int64_t>(m_trace.ry) * m_trace.ry;
        const std::int64_t dxBefore = step.dx.value_or(0);
        const std::int64_t dyBefore = step.dy.value_or(0);
        const std::int64_t lx = step.localPoint.x;
        const std::int64_t ly = step.localPoint.y;

        if (step.region == EllipseRegion::Region1) {
            const std::int64_t dxNext = dxBefore + 2 * rySq;
            const std::int64_t dyNext = (pBefore < 0.0) ? dyBefore : (dyBefore - 2 * rxSq);
            const QString branch = (pBefore < 0.0)
                ? tr("p1 = %1 < 0 -> choose E (%2, %3), p1_next = p1 + dx_next + ry^2 = %1 + %4 + %5 = %6")
                      .arg(formatDecisionParameter(pBefore))
                      .arg(lx + 1)
                      .arg(ly)
                      .arg(dxNext)
                      .arg(rySq)
                      .arg(formatDecisionParameter(pAfter))
                : tr("p1 = %1 >= 0 -> choose SE (%2, %3), p1_next = p1 + dx_next - dy_next + ry^2 = %1 + %4 - %5 + %6 = %7")
                      .arg(formatDecisionParameter(pBefore))
                      .arg(lx + 1)
                      .arg(ly - 1)
                      .arg(dxNext)
                      .arg(dyNext)
                      .arg(rySq)
                      .arg(formatDecisionParameter(pAfter));

            const EllipseStep* nextStep = m_trace.stepAt(step.stepIndex + 1);
            const bool transitionsToR2 = (nextStep && nextStep->region == EllipseRegion::Region2 && m_trace.initialP2.has_value());

            if (step.stepIndex == 0 && transitionsToR2) {
                return tr("Step %1 [Region 1: 2*ry^2*x=%2 < 2*rx^2*y=%3]: Start (0, %4), p1_0 = ry^2 - rx^2*ry + 0.25*rx^2 = %5. "
                          "Plotted (%6, %7) via 4-way symmetry (%8 unique; diagonal symmetry invalid when rx != ry). %9. "
                          "After this update 2*ry^2*x >= 2*rx^2*y, transitioning to Region 2 at (%10, %11) with "
                          "p2_0 = ry^2*(x+0.5)^2 + rx^2*(y-1)^2 - rx^2*ry^2 = %12.")
                    .arg(displayStep)
                    .arg(dxBefore)
                    .arg(dyBefore)
                    .arg(m_trace.ry)
                    .arg(formatDecisionParameter(m_trace.initialP1))
                    .arg(lx)
                    .arg(ly)
                    .arg(step.activePixels.size())
                    .arg(branch)
                    .arg(nextStep->localPoint.x)
                    .arg(nextStep->localPoint.y)
                    .arg(formatDecisionParameter(*m_trace.initialP2));
            }
            if (step.stepIndex == 0) {
                return tr("Step %1 [Region 1: 2*ry^2*x=%2 < 2*rx^2*y=%3]: Start (0, %4), p1_0 = ry^2 - rx^2*ry + 0.25*rx^2 = %5. "
                          "Plotted (%6, %7) via 4-way symmetry (%8 unique; diagonal symmetry invalid when rx != ry). %9.")
                    .arg(displayStep)
                    .arg(dxBefore)
                    .arg(dyBefore)
                    .arg(m_trace.ry)
                    .arg(formatDecisionParameter(m_trace.initialP1))
                    .arg(lx)
                    .arg(ly)
                    .arg(step.activePixels.size())
                    .arg(branch);
            }
            if (transitionsToR2) {
                return tr("Step %1 [Region 1: 2*ry^2*x=%2 < 2*rx^2*y=%3]: Plotted (%4, %5) via 4-way symmetry "
                          "(%6 unique; diagonal symmetry invalid when rx != ry). %7. "
                          "After this update 2*ry^2*x >= 2*rx^2*y, transitioning to Region 2 at (%8, %9) with "
                          "p2_0 = ry^2*(x+0.5)^2 + rx^2*(y-1)^2 - rx^2*ry^2 = %10.")
                    .arg(displayStep)
                    .arg(dxBefore)
                    .arg(dyBefore)
                    .arg(lx)
                    .arg(ly)
                    .arg(step.activePixels.size())
                    .arg(branch)
                    .arg(nextStep->localPoint.x)
                    .arg(nextStep->localPoint.y)
                    .arg(formatDecisionParameter(*m_trace.initialP2));
            }
            return tr("Step %1 [Region 1: 2*ry^2*x=%2 < 2*rx^2*y=%3]: Plotted (%4, %5) via 4-way symmetry "
                      "(%6 unique; diagonal symmetry invalid when rx != ry). %7.")
                .arg(displayStep)
                .arg(dxBefore)
                .arg(dyBefore)
                .arg(lx)
                .arg(ly)
                .arg(step.activePixels.size())
                .arg(branch);
        }

        const std::int64_t dyNext = dyBefore - 2 * rxSq;
        const std::int64_t dxNext = (pBefore > 0.0) ? dxBefore : (dxBefore + 2 * rySq);
        const EllipseStep* prevStep = m_trace.stepAt(step.stepIndex - 1);
        const bool firstR2 = (!prevStep || prevStep->region != EllipseRegion::Region2) && m_trace.initialP2.has_value();
        const QString branch = (pBefore > 0.0)
            ? tr("p2 = %1 > 0 -> choose S (%2, %3), p2_next = p2 + rx^2 - dy_next = %1 + %4 - %5 = %6")
                  .arg(formatDecisionParameter(pBefore))
                  .arg(lx)
                  .arg(ly - 1)
                  .arg(rxSq)
                  .arg(dyNext)
                  .arg(formatDecisionParameter(pAfter))
            : tr("p2 = %1 <= 0 -> choose SE (%2, %3), p2_next = p2 + dx_next - dy_next + rx^2 = %1 + %4 - %5 + %6 = %7")
                  .arg(formatDecisionParameter(pBefore))
                  .arg(lx + 1)
                  .arg(ly - 1)
                  .arg(dxNext)
                  .arg(dyNext)
                  .arg(rxSq)
                  .arg(formatDecisionParameter(pAfter));

        if (firstR2) {
            return tr("Step %1 [Region 2: dx=%2 >= dy=%3, y>=0]: Entered Region 2 (2*ry^2*x=%2 >= 2*rx^2*y=%3) at (%4, %5) "
                      "with p2_0 = ry^2*(x+0.5)^2 + rx^2*(y-1)^2 - rx^2*ry^2 = %6. Plotted (%4, %5) via 4-way symmetry (%7 unique). %8.")
                .arg(displayStep)
                .arg(dxBefore)
                .arg(dyBefore)
                .arg(lx)
                .arg(ly)
                .arg(formatDecisionParameter(*m_trace.initialP2))
                .arg(step.activePixels.size())
                .arg(branch);
        }
        return tr("Step %1 [Region 2: dx=%2 >= dy=%3, y>=0]: Plotted (%4, %5) via 4-way symmetry (%6 unique). %7.")
            .arg(displayStep)
            .arg(dxBefore)
            .arg(dyBefore)
            .arg(lx)
            .arg(ly)
            .arg(step.activePixels.size())
            .arg(branch);
    }
    }

    return QStringLiteral("-");
}

Rect2d EllipseDrawingWorkspace::computeWorldBounds(const Point2i& center, int rx, int ry) const
{
    const int span = std::max(rx, ry);
    const int margin = std::max(2, span / 6);
    const int minX = std::min(-10, center.x - rx - margin);
    const int maxX = std::max(10, center.x + rx + margin);
    const int minY = std::min(-10, center.y - ry - margin);
    const int maxY = std::max(10, center.y + ry + margin);

    return Rect2d{
        static_cast<double>(minX),
        static_cast<double>(minY),
        static_cast<double>(maxX),
        static_cast<double>(maxY)
    };
}

void EllipseDrawingWorkspace::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void EllipseDrawingWorkspace::retranslateUi()
{
    m_algoLabel->setText(tr("Algorithm:"));
    m_exampleLabel->setText(tr("Example:"));
    m_xcLabel->setText(tr("Xc:"));
    m_ycLabel->setText(tr("Yc:"));
    m_rxLabel->setText(tr("Rx:"));
    m_ryLabel->setText(tr("Ry:"));
    m_deltaThetaLabel->setText(tr("Step Angle:"));
    m_legendIdealLabel->setText(tr("Ideal Ellipse"));
    m_legendPlottedLabel->setText(tr("Plotted Pixel"));
    m_legendActiveLabel->setText(tr("Active Group"));
    m_runButton->setText(tr("Run Algorithm"));

    {
        const QSignalBlocker blocker(m_algorithmCombo);
        if (m_algorithmCombo->count() >= 4) {
            m_algorithmCombo->setItemText(0, tr("Direct Cartesian"));
            m_algorithmCombo->setItemText(1, tr("Parametric"));
            m_algorithmCombo->setItemText(2, tr("Polar"));
            m_algorithmCombo->setItemText(3, tr("Midpoint"));
        }
    }
    {
        const QSignalBlocker blocker(m_exampleCombo);
        if (m_exampleCombo->count() >= 3) {
            m_exampleCombo->setItemText(0, tr("Lecture Midpoint Example"));
            m_exampleCombo->setItemText(1, tr("Standard Ellipse"));
            m_exampleCombo->setItemText(2, tr("Custom"));
        }
    }

    m_infoHeading->setText(tr("Current Step Details"));
    m_stepKeyLabel->setText(tr("Step:"));
    m_regionLocalKeyLabel->setText(tr("Region / Local:"));
    m_algoKeyLabel->setText(tr("Algorithm:"));
    m_dxDyKeyLabel->setText(tr("dx / dy:"));
    m_decisionKeyLabel->setText(tr("Decision:"));
    m_pixelsKeyLabel->setText(tr("Pixels in Step:"));
    m_tableHeading->setText(tr("Step Calculation Table"));

    const int savedRow = m_stepTable->currentRow();
    const int savedCol = m_stepTable->currentColumn();
    const int savedScroll = m_stepTable->verticalScrollBar() ? m_stepTable->verticalScrollBar()->value() : 0;
    m_stepTable->setHorizontalHeaderLabels({
        tr("Step"),
        tr("Region"),
        tr("Local"),
        tr("Calc / dx,dy"),
        tr("P Before"),
        tr("Move"),
        tr("P After"),
        tr("New")
    });

    if (m_traceValid) {
        updateParametersSummary();
        {
            const QSignalBlocker selBlocker(m_stepTable->selectionModel());
            populateTable();
            if (savedRow >= 0 && savedRow < m_stepTable->rowCount()) {
                const QSignalBlocker tableBlocker(m_stepTable);
                m_stepTable->setCurrentCell(savedRow, std::max(0, savedCol),
                                            QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            }
            if (m_stepTable->verticalScrollBar()) {
                m_stepTable->verticalScrollBar()->setValue(savedScroll);
            }
        }
        applyStepToUi(m_playbackBar->currentStep());
    } else {
        m_summaryLabel->setText(tr("Parameters modified — click Run Algorithm to generate a fresh trace."));
        m_algorithmValue->setText(algorithmDisplayName(selectedAlgorithm()));
        m_explanationValue->setText(tr("No active trace. Press Run Algorithm to execute."));
    }
}
