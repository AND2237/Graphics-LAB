#include "ui/workspaces/CircleDrawingWorkspace.h"

#include "app/Localization.h"
#include "core/raster/CircleAlgorithms.h"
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
#include <vector>

namespace {

QWidget* createCircleLegendSwatch(const QString& colorHex,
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

QSpinBox* createCircleSpinBox(int minVal, int maxVal, int defaultVal, const QString& objectName, QWidget* parent)
{
    auto* spin = new QSpinBox(parent);
    spin->setObjectName(objectName);
    spin->setLocale(QLocale::c());
    spin->setLayoutDirection(Qt::LeftToRight);
    spin->setRange(minVal, maxVal);
    spin->setValue(defaultVal);
    spin->setMinimumWidth(54);
    return spin;
}

} // namespace

CircleDrawingWorkspace::CircleDrawingWorkspace(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("circleDrawingWorkspace"));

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
    controlCard->setObjectName(QStringLiteral("circleControlCard"));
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
    m_algorithmCombo->setObjectName(QStringLiteral("comboCircleAlgorithm"));
    m_algorithmCombo->addItem(tr("Direct Cartesian"), static_cast<int>(CircleAlgorithm::DirectCartesian));
    m_algorithmCombo->addItem(tr("Polar"), static_cast<int>(CircleAlgorithm::Polar));
    m_algorithmCombo->addItem(tr("Incremental Polar"), static_cast<int>(CircleAlgorithm::IncrementalPolar));
    m_algorithmCombo->addItem(tr("Midpoint"), static_cast<int>(CircleAlgorithm::Midpoint));
    m_algorithmCombo->addItem(tr("Bresenham"), static_cast<int>(CircleAlgorithm::Bresenham));
    m_algorithmCombo->setCurrentIndex(3); // Default to Midpoint r=8 standard circle
    m_algorithmCombo->setMinimumWidth(148);

    auto* legendWidget = new QWidget(controlCard);
    auto* legendRow = new QHBoxLayout(legendWidget);
    legendRow->setContentsMargins(0, 0, 0, 0);
    legendRow->setSpacing(10);
    legendRow->addWidget(createCircleLegendSwatch(
        QStringLiteral("#2563EB"), QStringLiteral("#1D4ED8"), tr("Ideal Circle"), legendWidget, &m_legendIdealLabel));
    legendRow->addWidget(createCircleLegendSwatch(
        QStringLiteral("#1A6B7C"), QStringLiteral("#0F4C59"), tr("Plotted Pixel"), legendWidget, &m_legendPlottedLabel));
    legendRow->addWidget(createCircleLegendSwatch(
        QStringLiteral("#F59E0B"), QStringLiteral("#92400E"), tr("Active Group"), legendWidget, &m_legendActiveLabel));

    m_exampleLabel = new QLabel(tr("Example:"), controlCard);
    m_exampleLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_exampleCombo = new QComboBox(controlCard);
    m_exampleCombo->setObjectName(QStringLiteral("comboCircleExample"));
    m_exampleCombo->addItem(tr("Lecture Example"));
    m_exampleCombo->addItem(tr("Standard Circle"));
    m_exampleCombo->addItem(tr("Off-Center Circle"));
    m_exampleCombo->addItem(tr("Custom"));
    m_exampleCombo->setCurrentIndex(1); // Matches default (0, 0), r=8
    m_exampleCombo->setMinimumWidth(148);

    m_runButton = new QPushButton(tr("Run Algorithm"), controlCard);
    m_runButton->setObjectName(QStringLiteral("btnRunCircleAlgorithm"));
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
    m_xcSpin = createCircleSpinBox(-100, 100, 0, QStringLiteral("spinCircleXc"), controlCard);

    m_ycLabel = new QLabel(tr("Yc:"), controlCard);
    m_ycLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_ycSpin = createCircleSpinBox(-100, 100, 0, QStringLiteral("spinCircleYc"), controlCard);

    m_rLabel = new QLabel(tr("R:"), controlCard);
    m_rLabel->setObjectName(QStringLiteral("inputFieldLabel"));
    m_radiusSpin = createCircleSpinBox(1, 100, 8, QStringLiteral("spinCircleRadius"), controlCard);

    m_deltaThetaLabel = new QLabel(tr("Step Angle:"), controlCard);
    m_deltaThetaLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_deltaThetaSpin = new QDoubleSpinBox(controlCard);
    m_deltaThetaSpin->setObjectName(QStringLiteral("spinCircleDeltaTheta"));
    m_deltaThetaSpin->setLocale(QLocale::c());
    m_deltaThetaSpin->setLayoutDirection(Qt::LeftToRight);
    m_deltaThetaSpin->setRange(0.5, 90.0);
    m_deltaThetaSpin->setDecimals(1);
    m_deltaThetaSpin->setSingleStep(1.0);
    m_deltaThetaSpin->setValue(5.0);
    m_deltaThetaSpin->setSuffix(QStringLiteral("°"));
    m_deltaThetaSpin->setMinimumWidth(64);

    inputRow->addWidget(m_xcLabel);
    inputRow->addWidget(m_xcSpin);
    inputRow->addSpacing(4);
    inputRow->addWidget(m_ycLabel);
    inputRow->addWidget(m_ycSpin);
    inputRow->addSpacing(6);
    inputRow->addWidget(m_rLabel);
    inputRow->addWidget(m_radiusSpin);
    inputRow->addSpacing(8);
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

    addInfoRow(0, tr("Step:"), &m_stepKeyLabel, &m_stepValue, QStringLiteral("lblCircleStepValue"));
    addInfoRow(1, tr("Local Point:"), &m_localKeyLabel, &m_localPointValue, QStringLiteral("lblCircleLocalValue"));
    addInfoRow(2, tr("Algorithm:"), &m_algoKeyLabel, &m_algorithmValue, QStringLiteral("lblCircleAlgorithmValue"));
    addInfoRow(3, tr("Decision:"), &m_decisionKeyLabel, &m_decisionValue, QStringLiteral("lblCircleDecisionValue"));
    addInfoRow(4, tr("Pixels in Step:"), &m_pixelsKeyLabel, &m_pixelsCountValue, QStringLiteral("lblCirclePixelsValue"));
    m_localPointValue->setLayoutDirection(Qt::LeftToRight);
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
    m_stepTable->setColumnCount(7);
    m_stepTable->setHorizontalHeaderLabels({
        tr("Step"),
        tr("Local"),
        tr("Calc / Angle"),
        tr("P/d Before"),
        tr("Move"),
        tr("P/d After"),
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

    connect(m_runButton, &QPushButton::clicked, this, &CircleDrawingWorkspace::runAlgorithm);
    connect(m_algorithmCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &CircleDrawingWorkspace::onAlgorithmChanged);
    connect(m_exampleCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &CircleDrawingWorkspace::onExampleSelected);
    connect(m_xcSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &CircleDrawingWorkspace::onInputsModified);
    connect(m_ycSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &CircleDrawingWorkspace::onInputsModified);
    connect(m_radiusSpin, qOverload<int>(&QSpinBox::valueChanged),
            this, &CircleDrawingWorkspace::onInputsModified);
    connect(m_deltaThetaSpin, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, &CircleDrawingWorkspace::onInputsModified);

    connect(m_playbackBar, &PlaybackBar::stepChanged,
            this, &CircleDrawingWorkspace::onPlaybackStepChanged);
    connect(m_stepTable, &QTableWidget::itemSelectionChanged,
            this, &CircleDrawingWorkspace::onTableSelectionChanged);

    updateAngularControlState();
    runAlgorithm();
}

CanvasWidget* CircleDrawingWorkspace::canvas() const
{
    return m_canvas;
}

PlaybackBar* CircleDrawingWorkspace::playbackBar() const
{
    return m_playbackBar;
}

QTableWidget* CircleDrawingWorkspace::stepTable() const
{
    return m_stepTable;
}

const CircleTrace& CircleDrawingWorkspace::currentTrace() const
{
    return m_trace;
}

bool CircleDrawingWorkspace::hasValidTrace() const
{
    return m_traceValid;
}

CircleAlgorithm CircleDrawingWorkspace::selectedAlgorithm() const
{
    return static_cast<CircleAlgorithm>(m_algorithmCombo->currentData().toInt());
}

int CircleDrawingWorkspace::currentStep() const
{
    return m_playbackBar->currentStep();
}

void CircleDrawingWorkspace::runAlgorithm()
{
    const Point2i center{m_xcSpin->value(), m_ycSpin->value()};
    const int radius = m_radiusSpin->value();
    const double deltaTheta = m_deltaThetaSpin->value();
    const CircleAlgorithm algo = selectedAlgorithm();

    if (radius <= 0) {
        invalidateTrace();
        return;
    }

    switch (algo) {
    case CircleAlgorithm::DirectCartesian:
        m_trace = generateDirectCartesianCircle(center, radius);
        break;
    case CircleAlgorithm::Polar:
        m_trace = generatePolarCircle(center, radius, deltaTheta);
        break;
    case CircleAlgorithm::IncrementalPolar:
        m_trace = generateIncrementalPolarCircle(center, radius, deltaTheta);
        break;
    case CircleAlgorithm::Midpoint:
        m_trace = generateMidpointCircle(center, radius);
        break;
    case CircleAlgorithm::Bresenham:
        m_trace = generateBresenhamCircle(center, radius);
        break;
    }

    m_traceValid = m_trace.isValid();
    if (!m_traceValid) {
        invalidateTrace();
        return;
    }

    m_canvas->setWorldBounds(computeWorldBounds(center, radius));
    m_canvas->setReferenceCircle(
        Point2d{static_cast<double>(center.x), static_cast<double>(center.y)},
        static_cast<double>(radius));

    updateParametersSummary();
    populateTable();

    m_playbackBar->setStepCount(m_trace.stepCount());
    applyStepToUi(0);
}

void CircleDrawingWorkspace::onAlgorithmChanged(int /*index*/)
{
    updateAngularControlState();
    invalidateTrace();
}

void CircleDrawingWorkspace::applyExamplePreset(int index)
{
    const QSignalBlocker bxc(m_xcSpin);
    const QSignalBlocker byc(m_ycSpin);
    const QSignalBlocker br(m_radiusSpin);

    if (index == 0) {
        // Lecture Example: (0, 0), r = 5
        m_xcSpin->setValue(0);
        m_ycSpin->setValue(0);
        m_radiusSpin->setValue(5);
    } else if (index == 1) {
        // Standard Circle: (0, 0), r = 8
        m_xcSpin->setValue(0);
        m_ycSpin->setValue(0);
        m_radiusSpin->setValue(8);
    } else if (index == 2) {
        // Off-Center Circle: (3, -2), r = 5
        m_xcSpin->setValue(3);
        m_ycSpin->setValue(-2);
        m_radiusSpin->setValue(5);
    }
}

void CircleDrawingWorkspace::onExampleSelected(int index)
{
    applyExamplePreset(index);
    invalidateTrace();
}

void CircleDrawingWorkspace::onInputsModified()
{
    QObject* src = sender();
    const bool geometryChanged = (src == m_xcSpin || src == m_ycSpin || src == m_radiusSpin);
    if (geometryChanged && m_exampleCombo && m_exampleCombo->currentIndex() != 3) {
        const QSignalBlocker blocker(m_exampleCombo);
        m_exampleCombo->setCurrentIndex(3); // Custom
    }
    invalidateTrace();
}

void CircleDrawingWorkspace::onPlaybackStepChanged(int index)
{
    if (!m_traceValid) {
        return;
    }
    applyStepToUi(index);
}

void CircleDrawingWorkspace::onTableSelectionChanged()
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

void CircleDrawingWorkspace::updateAngularControlState()
{
    const CircleAlgorithm algo = selectedAlgorithm();
    const bool isPolar = (algo == CircleAlgorithm::Polar || algo == CircleAlgorithm::IncrementalPolar);
    m_deltaThetaLabel->setEnabled(isPolar);
    m_deltaThetaSpin->setEnabled(isPolar);
}

void CircleDrawingWorkspace::invalidateTrace()
{
    m_traceValid = false;
    m_trace.steps.clear();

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
    m_localPointValue->setText(QStringLiteral("-"));
    m_algorithmValue->setText(algorithmDisplayName(selectedAlgorithm()));
    m_decisionValue->setText(QStringLiteral("-"));
    m_pixelsCountValue->setText(QStringLiteral("-"));
    m_explanationValue->setText(tr("No active trace. Press Run Algorithm to execute."));
}

void CircleDrawingWorkspace::updateParametersSummary()
{
    if (!m_traceValid) {
        return;
    }

    switch (m_trace.algorithm) {
    case CircleAlgorithm::DirectCartesian:
        m_summaryLabel->setText(
            tr("Direct Cartesian: center = (%1, %2), r = %3, 8-way symmetry over x = 0..%3")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.radius));
        break;
    case CircleAlgorithm::Polar:
        m_summaryLabel->setText(
            tr("Polar: center = (%1, %2), r = %3, step = %4°, samples = %5")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.radius)
                .arg(QString::number(m_trace.deltaThetaDegrees, 'f', 1))
                .arg(m_trace.stepCount()));
        break;
    case CircleAlgorithm::IncrementalPolar:
        m_summaryLabel->setText(
            tr("Incremental Polar: center = (%1, %2), r = %3, rotation Δθ = %4° recurrence, samples = %5")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.radius)
                .arg(QString::number(m_trace.deltaThetaDegrees, 'f', 1))
                .arg(m_trace.stepCount()));
        break;
    case CircleAlgorithm::Midpoint:
        m_summaryLabel->setText(
            tr("Midpoint Circle: center = (%1, %2), r = %3, p0 = 1 - r = %4, octant steps (E/SE) = %5")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.radius)
                .arg(m_trace.initialDecisionParameter)
                .arg(m_trace.stepCount()));
        break;
    case CircleAlgorithm::Bresenham:
        m_summaryLabel->setText(
            tr("Bresenham Circle: center = (%1, %2), r = %3, d0 = 3 - 2r = %4, octant steps (E/SE) = %5")
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(m_trace.radius)
                .arg(m_trace.initialDecisionParameter)
                .arg(m_trace.stepCount()));
        break;
    }
}

void CircleDrawingWorkspace::populateTable()
{
    const QSignalBlocker blocker(m_stepTable);
    m_stepTable->setRowCount(m_trace.stepCount());

    for (int row = 0; row < m_trace.stepCount(); ++row) {
        const CircleStep* step = m_trace.stepAt(row);
        if (!step) {
            continue;
        }

        const QString localText = Localization::ltrIsolateIfRtl(
            QStringLiteral("(%1, %2)")
                .arg(step->localPoint.x)
                .arg(step->localPoint.y));

        QString calcText = QStringLiteral("-");
        if (m_trace.algorithm == CircleAlgorithm::DirectCartesian && step->calculatedY.has_value()) {
            calcText = Localization::ltrIsolateIfRtl(
                QStringLiteral("y = %1").arg(QString::number(*step->calculatedY, 'f', 3)));
        } else if (step->angleDegrees.has_value() && step->calculatedX.has_value() && step->calculatedY.has_value()) {
            calcText = Localization::ltrIsolateIfRtl(
                QStringLiteral("%1° (%2, %3)")
                    .arg(QString::number(*step->angleDegrees, 'f', 1))
                    .arg(QString::number(*step->calculatedX, 'f', 2))
                    .arg(QString::number(*step->calculatedY, 'f', 2)));
        }

        const QString pBeforeText = step->decisionBefore.has_value()
            ? Localization::ltrIsolateIfRtl(QString::number(*step->decisionBefore))
            : QStringLiteral("-");
        const QString moveText = movementDisplayName(step->movement);
        const QString pAfterText = step->decisionAfter.has_value()
            ? Localization::ltrIsolateIfRtl(QString::number(*step->decisionAfter))
            : QStringLiteral("-");
        const QString newCountText = QString::number(step->plottedPixels.size());

        auto makeItem = [](const QString& text) {
            auto* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };

        m_stepTable->setItem(row, 0, makeItem(QString::number(step->stepIndex + 1)));
        m_stepTable->setItem(row, 1, makeItem(localText));
        m_stepTable->setItem(row, 2, makeItem(calcText));
        m_stepTable->setItem(row, 3, makeItem(pBeforeText));
        m_stepTable->setItem(row, 4, makeItem(moveText));
        m_stepTable->setItem(row, 5, makeItem(pAfterText));
        m_stepTable->setItem(row, 6, makeItem(newCountText));
    }
}

void CircleDrawingWorkspace::applyStepToUi(int index)
{
    const CircleStep* current = m_trace.stepAt(index);
    if (!current) {
        m_canvas->clearPlottedPixels();
        m_canvas->clearCurrentPixels();
        return;
    }

    std::vector<Point2i> cumulative;
    for (int i = 0; i <= index; ++i) {
        if (const CircleStep* s = m_trace.stepAt(i)) {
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
    m_localPointValue->setText(Localization::ltrIsolateIfRtl(
        QStringLiteral("(%1, %2)").arg(current->localPoint.x).arg(current->localPoint.y)));
    m_algorithmValue->setText(algorithmDisplayName(m_trace.algorithm));

    if (current->decisionBefore.has_value() && current->decisionAfter.has_value()) {
        const QString varName = (m_trace.algorithm == CircleAlgorithm::Bresenham)
            ? QStringLiteral("d")
            : QStringLiteral("p");
        m_decisionValue->setText(
            tr("%1: %2 -> %3 (%4)")
                .arg(varName)
                .arg(*current->decisionBefore)
                .arg(*current->decisionAfter)
                .arg(movementDisplayName(current->movement)));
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

QString CircleDrawingWorkspace::algorithmDisplayName(CircleAlgorithm algorithm) const
{
    switch (algorithm) {
    case CircleAlgorithm::DirectCartesian:
        return tr("Direct Cartesian");
    case CircleAlgorithm::Polar:
        return tr("Polar");
    case CircleAlgorithm::IncrementalPolar:
        return tr("Incremental Polar");
    case CircleAlgorithm::Midpoint:
        return tr("Midpoint");
    case CircleAlgorithm::Bresenham:
        return tr("Bresenham");
    }
    return tr("Midpoint");
}

QString CircleDrawingWorkspace::movementDisplayName(CircleMove movement) const
{
    switch (movement) {
    case CircleMove::Start:
        return tr("Start");
    case CircleMove::East:
        return tr("E");
    case CircleMove::SouthEast:
        return tr("SE");
    case CircleMove::CartesianSample:
        return tr("Sample");
    case CircleMove::PolarSample:
        return tr("Polar");
    case CircleMove::IncrementalRotation:
        return tr("Rotate");
    }
    return QStringLiteral("-");
}

QString CircleDrawingWorkspace::buildStepExplanation(const CircleStep& step) const
{
    const int displayStep = step.stepIndex + 1;

    switch (m_trace.algorithm) {
    case CircleAlgorithm::DirectCartesian:
        return tr("Step %1: Evaluated y = sqrt(r^2 - x^2) = %2 at x = %3, rounded to local (%3, %4), "
                  "translated by center (%5, %6), and plotted 8-way symmetry (%7 unique pixels).")
            .arg(displayStep)
            .arg(QString::number(step.calculatedY.value_or(0.0), 'f', 3))
            .arg(step.localPoint.x)
            .arg(step.localPoint.y)
            .arg(m_trace.center.x)
            .arg(m_trace.center.y)
            .arg(step.activePixels.size());

    case CircleAlgorithm::Polar:
        return tr("Step %1: At θ = %2°, x = r*cos(θ) = %3 and y = r*sin(θ) = %4; rounded to local (%5, %6) "
                  "and translated by center (%7, %8) -> (%9, %10).")
            .arg(displayStep)
            .arg(QString::number(step.angleDegrees.value_or(0.0), 'f', 1))
            .arg(QString::number(step.calculatedX.value_or(0.0), 'f', 3))
            .arg(QString::number(step.calculatedY.value_or(0.0), 'f', 3))
            .arg(step.localPoint.x)
            .arg(step.localPoint.y)
            .arg(m_trace.center.x)
            .arg(m_trace.center.y)
            .arg(m_trace.center.x + step.localPoint.x)
            .arg(m_trace.center.y + step.localPoint.y);

    case CircleAlgorithm::IncrementalPolar: {
        const int worldX = m_trace.center.x + step.localPoint.x;
        const int worldY = m_trace.center.y + step.localPoint.y;
        if (step.movement == CircleMove::Start) {
            return tr("Step %1: Initialized unrounded vector (x0, y0) = (r, 0) = (%2, 0) at 0.0°, "
                      "translated by center (%3, %4) to (%5, %6). Subsequent points use rotation Δθ = %7°: "
                      "x_{k+1} = x_k*cos(Δθ) - y_k*sin(Δθ), y_{k+1} = x_k*sin(Δθ) + y_k*cos(Δθ).")
                .arg(displayStep)
                .arg(m_trace.radius)
                .arg(m_trace.center.x)
                .arg(m_trace.center.y)
                .arg(worldX)
                .arg(worldY)
                .arg(QString::number(m_trace.deltaThetaDegrees, 'f', 1));
        }
        const CircleStep* prev = m_trace.stepAt(step.stepIndex - 1);
        const QString px = QString::number(prev && prev->calculatedX.has_value() ? *prev->calculatedX : 0.0, 'f', 3);
        const QString py = QString::number(prev && prev->calculatedY.has_value() ? *prev->calculatedY : 0.0, 'f', 3);
        return tr("Step %1 (θ = %2°): Rotated unrounded (%3, %4) by Δθ = %5° via "
                  "x_{k} = x_{k-1}cos(Δθ) - y_{k-1}sin(Δθ) = %6 and "
                  "y_{k} = x_{k-1}sin(Δθ) + y_{k-1}cos(Δθ) = %7; rounded to local (%8, %9) "
                  "+ center (%10, %11) -> (%12, %13).")
            .arg(displayStep)
            .arg(QString::number(step.angleDegrees.value_or(0.0), 'f', 1),
                 px,
                 py,
                 QString::number(m_trace.deltaThetaDegrees, 'f', 1),
                 QString::number(step.calculatedX.value_or(0.0), 'f', 3),
                 QString::number(step.calculatedY.value_or(0.0), 'f', 3))
            .arg(step.localPoint.x)
            .arg(step.localPoint.y)
            .arg(m_trace.center.x)
            .arg(m_trace.center.y)
            .arg(worldX)
            .arg(worldY);
    }

    case CircleAlgorithm::Midpoint: {
        const std::int64_t pBefore = step.decisionBefore.value_or(0);
        const std::int64_t pAfter = step.decisionAfter.value_or(0);
        const std::int64_t lx = step.localPoint.x;
        const std::int64_t ly = step.localPoint.y;
        const QString branch = (pBefore < 0)
            ? tr("p = %1 < 0 -> select E (%2, %3), p_next = p + 2x + 3 = %1 + 2(%4) + 3 = %5")
                  .arg(pBefore)
                  .arg(lx + 1)
                  .arg(ly)
                  .arg(lx)
                  .arg(pAfter)
            : tr("p = %1 >= 0 -> select SE (%2, %3), p_next = p + 2(x - y) + 5 = %1 + 2(%4 - %5) + 5 = %6")
                  .arg(pBefore)
                  .arg(lx + 1)
                  .arg(ly - 1)
                  .arg(lx)
                  .arg(ly)
                  .arg(pAfter);
        if (step.stepIndex == 0) {
            return tr("Step %1: Initialized (x, y) = (0, %2) and p0 = 1 - r = %3. Plotted (%4, %5) across 8 octants (%6 unique active; axis/diagonal duplicates removed). %7.")
                .arg(displayStep)
                .arg(m_trace.radius)
                .arg(m_trace.initialDecisionParameter)
                .arg(lx)
                .arg(ly)
                .arg(step.activePixels.size())
                .arg(branch);
        }
        return tr("Step %1: Plotted (%2, %3) across 8 octants (%4 unique active; axis/diagonal duplicates removed). %5.")
            .arg(displayStep)
            .arg(lx)
            .arg(ly)
            .arg(step.activePixels.size())
            .arg(branch);
    }

    case CircleAlgorithm::Bresenham: {
        const std::int64_t dBefore = step.decisionBefore.value_or(0);
        const std::int64_t dAfter = step.decisionAfter.value_or(0);
        const std::int64_t lx = step.localPoint.x;
        const std::int64_t ly = step.localPoint.y;
        const QString branch = (dBefore < 0)
            ? tr("d = %1 < 0 -> select E (%2, %3), d_next = d + 4x + 6 = %1 + 4(%4) + 6 = %5")
                  .arg(dBefore)
                  .arg(lx + 1)
                  .arg(ly)
                  .arg(lx)
                  .arg(dAfter)
            : tr("d = %1 >= 0 -> select SE (%2, %3), d_next = d + 4(x - y) + 10 = %1 + 4(%4 - %5) + 10 = %6")
                  .arg(dBefore)
                  .arg(lx + 1)
                  .arg(ly - 1)
                  .arg(lx)
                  .arg(ly)
                  .arg(dAfter);
        if (step.stepIndex == 0) {
            return tr("Step %1: Initialized (x, y) = (0, %2) with Bresenham's d0 = 3 - 2r = %3 (distinct from Midpoint's p0 = 1 - r). Plotted (%4, %5) via 8-way symmetry (%6 unique active; duplicates removed). %7.")
                .arg(displayStep)
                .arg(m_trace.radius)
                .arg(m_trace.initialDecisionParameter)
                .arg(lx)
                .arg(ly)
                .arg(step.activePixels.size())
                .arg(branch);
        }
        return tr("Step %1: Plotted (%2, %3) via 8-way symmetry (%4 unique active; duplicates removed). %5.")
            .arg(displayStep)
            .arg(lx)
            .arg(ly)
            .arg(step.activePixels.size())
            .arg(branch);
    }
    }

    return QStringLiteral("-");
}

Rect2d CircleDrawingWorkspace::computeWorldBounds(const Point2i& center, int radius) const
{
    const int margin = std::max(2, radius / 6);
    const int minX = std::min(-10, center.x - radius - margin);
    const int maxX = std::max(10, center.x + radius + margin);
    const int minY = std::min(-10, center.y - radius - margin);
    const int maxY = std::max(10, center.y + radius + margin);

    return Rect2d{
        static_cast<double>(minX),
        static_cast<double>(minY),
        static_cast<double>(maxX),
        static_cast<double>(maxY)
    };
}

void CircleDrawingWorkspace::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void CircleDrawingWorkspace::retranslateUi()
{
    m_algoLabel->setText(tr("Algorithm:"));
    m_exampleLabel->setText(tr("Example:"));
    m_xcLabel->setText(tr("Xc:"));
    m_ycLabel->setText(tr("Yc:"));
    m_rLabel->setText(tr("R:"));
    m_deltaThetaLabel->setText(tr("Step Angle:"));
    m_legendIdealLabel->setText(tr("Ideal Circle"));
    m_legendPlottedLabel->setText(tr("Plotted Pixel"));
    m_legendActiveLabel->setText(tr("Active Group"));
    m_runButton->setText(tr("Run Algorithm"));

    {
        const QSignalBlocker blocker(m_algorithmCombo);
        if (m_algorithmCombo->count() >= 5) {
            m_algorithmCombo->setItemText(0, tr("Direct Cartesian"));
            m_algorithmCombo->setItemText(1, tr("Polar"));
            m_algorithmCombo->setItemText(2, tr("Incremental Polar"));
            m_algorithmCombo->setItemText(3, tr("Midpoint"));
            m_algorithmCombo->setItemText(4, tr("Bresenham"));
        }
    }
    {
        const QSignalBlocker blocker(m_exampleCombo);
        if (m_exampleCombo->count() >= 4) {
            m_exampleCombo->setItemText(0, tr("Lecture Example"));
            m_exampleCombo->setItemText(1, tr("Standard Circle"));
            m_exampleCombo->setItemText(2, tr("Off-Center Circle"));
            m_exampleCombo->setItemText(3, tr("Custom"));
        }
    }

    m_infoHeading->setText(tr("Current Step Details"));
    m_stepKeyLabel->setText(tr("Step:"));
    m_localKeyLabel->setText(tr("Local Point:"));
    m_algoKeyLabel->setText(tr("Algorithm:"));
    m_decisionKeyLabel->setText(tr("Decision:"));
    m_pixelsKeyLabel->setText(tr("Pixels in Step:"));
    m_tableHeading->setText(tr("Step Calculation Table"));

    const int savedRow = m_stepTable->currentRow();
    const int savedCol = m_stepTable->currentColumn();
    const int savedScroll = m_stepTable->verticalScrollBar() ? m_stepTable->verticalScrollBar()->value() : 0;
    m_stepTable->setHorizontalHeaderLabels({
        tr("Step"),
        tr("Local"),
        tr("Calc / Angle"),
        tr("P/d Before"),
        tr("Move"),
        tr("P/d After"),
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
