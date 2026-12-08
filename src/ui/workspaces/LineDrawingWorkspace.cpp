#include "ui/workspaces/LineDrawingWorkspace.h"

#include "core/raster/LineAlgorithms.h"
#include "ui/CanvasWidget.h"
#include "ui/PlaybackBar.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <vector>

namespace {

QWidget* createLegendSwatch(const QString& colorHex,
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

QSpinBox* createCoordSpinBox(int defaultValue, const QString& objectName, QWidget* parent)
{
    auto* spin = new QSpinBox(parent);
    spin->setObjectName(objectName);
    spin->setLocale(QLocale::c());
    spin->setLayoutDirection(Qt::LeftToRight);
    spin->setRange(-100, 100);
    spin->setValue(defaultValue);
    spin->setMinimumWidth(56);
    return spin;
}

} // namespace

LineDrawingWorkspace::LineDrawingWorkspace(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("lineDrawingWorkspace"));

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
    controlCard->setObjectName(QStringLiteral("lineControlCard"));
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
    m_algorithmCombo->setObjectName(QStringLiteral("comboAlgorithm"));
    m_algorithmCombo->addItem(tr("DDA"), static_cast<int>(LineAlgorithm::DDA));
    m_algorithmCombo->addItem(tr("Bresenham"), static_cast<int>(LineAlgorithm::Bresenham));
    m_algorithmCombo->setMinimumWidth(148);

    auto* legendWidget = new QWidget(controlCard);
    auto* legendRow = new QHBoxLayout(legendWidget);
    legendRow->setContentsMargins(0, 0, 0, 0);
    legendRow->setSpacing(10);
    legendRow->addWidget(createLegendSwatch(
        QStringLiteral("#2563EB"), QStringLiteral("#1D4ED8"), tr("Ideal Line"), legendWidget, &m_legendIdealLabel));
    legendRow->addWidget(createLegendSwatch(
        QStringLiteral("#1A6B7C"), QStringLiteral("#0F4C59"), tr("Plotted Pixel"), legendWidget, &m_legendPlottedLabel));
    legendRow->addWidget(createLegendSwatch(
        QStringLiteral("#F59E0B"), QStringLiteral("#92400E"), tr("Active Step"), legendWidget, &m_legendActiveLabel));

    m_exampleLabel = new QLabel(tr("Example:"), controlCard);
    m_exampleLabel->setObjectName(QStringLiteral("inputFieldLabel"));

    m_exampleCombo = new QComboBox(controlCard);
    m_exampleCombo->setObjectName(QStringLiteral("comboLineExample"));
    m_exampleCombo->addItem(tr("Lecture Example"));
    m_exampleCombo->addItem(tr("Custom"));
    m_exampleCombo->setCurrentIndex(0);
    m_exampleCombo->setMinimumWidth(148);

    m_runButton = new QPushButton(tr("Run Algorithm"), controlCard);
    m_runButton->setObjectName(QStringLiteral("btnRunAlgorithm"));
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

    m_x0Label = new QLabel(tr("X0:"), controlCard);
    m_x0Label->setObjectName(QStringLiteral("inputFieldLabel"));
    m_x0Spin = createCoordSpinBox(2, QStringLiteral("spinX0"), controlCard);

    m_y0Label = new QLabel(tr("Y0:"), controlCard);
    m_y0Label->setObjectName(QStringLiteral("inputFieldLabel"));
    m_y0Spin = createCoordSpinBox(1, QStringLiteral("spinY0"), controlCard);

    m_x1Label = new QLabel(tr("X1:"), controlCard);
    m_x1Label->setObjectName(QStringLiteral("inputFieldLabel"));
    m_x1Spin = createCoordSpinBox(9, QStringLiteral("spinX1"), controlCard);

    m_y1Label = new QLabel(tr("Y1:"), controlCard);
    m_y1Label->setObjectName(QStringLiteral("inputFieldLabel"));
    m_y1Spin = createCoordSpinBox(5, QStringLiteral("spinY1"), controlCard);

    inputRow->addWidget(m_x0Label);
    inputRow->addWidget(m_x0Spin);
    inputRow->addSpacing(4);
    inputRow->addWidget(m_y0Label);
    inputRow->addWidget(m_y0Spin);
    inputRow->addSpacing(8);
    inputRow->addWidget(m_x1Label);
    inputRow->addWidget(m_x1Spin);
    inputRow->addSpacing(4);
    inputRow->addWidget(m_y1Label);
    inputRow->addWidget(m_y1Spin);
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

    addInfoRow(0, tr("Step:"), &m_stepKeyLabel, &m_stepValue, QStringLiteral("lblStepValue"));
    addInfoRow(1, tr("Selected Pixel:"), &m_pixelKeyLabel, &m_pixelValue, QStringLiteral("lblPixelValue"));
    addInfoRow(2, tr("Algorithm:"), &m_algoKeyLabel, &m_algorithmValue, QStringLiteral("lblAlgorithmValue"));
    addInfoRow(3, tr("Decision P:"), &m_decisionKeyLabel, &m_decisionValue, QStringLiteral("lblDecisionValue"));
    addInfoRow(4, tr("Movement:"), &m_movementKeyLabel, &m_movementValue, QStringLiteral("lblMovementValue"));
    m_pixelValue->setLayoutDirection(Qt::LeftToRight);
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
    m_stepTable->setColumnCount(6);
    m_stepTable->setHorizontalHeaderLabels({
        tr("Step"),
        tr("Pixel"),
        tr("Calculated X"),
        tr("Calculated Y"),
        tr("Decision P"),
        tr("Movement")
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

    connect(m_runButton, &QPushButton::clicked, this, &LineDrawingWorkspace::runAlgorithm);
    connect(m_algorithmCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &LineDrawingWorkspace::invalidateTrace);
    connect(m_exampleCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &LineDrawingWorkspace::onExampleSelected);
    connect(m_x0Spin, qOverload<int>(&QSpinBox::valueChanged),
            this, &LineDrawingWorkspace::onInputsModified);
    connect(m_y0Spin, qOverload<int>(&QSpinBox::valueChanged),
            this, &LineDrawingWorkspace::onInputsModified);
    connect(m_x1Spin, qOverload<int>(&QSpinBox::valueChanged),
            this, &LineDrawingWorkspace::onInputsModified);
    connect(m_y1Spin, qOverload<int>(&QSpinBox::valueChanged),
            this, &LineDrawingWorkspace::onInputsModified);

    connect(m_playbackBar, &PlaybackBar::stepChanged,
            this, &LineDrawingWorkspace::onPlaybackStepChanged);
    connect(m_stepTable, &QTableWidget::itemSelectionChanged,
            this, &LineDrawingWorkspace::onTableSelectionChanged);

    // Load default lecture example (2,1) -> (9,5) with DDA immediately.
    runAlgorithm();
}

CanvasWidget* LineDrawingWorkspace::canvas() const
{
    return m_canvas;
}

PlaybackBar* LineDrawingWorkspace::playbackBar() const
{
    return m_playbackBar;
}

QTableWidget* LineDrawingWorkspace::stepTable() const
{
    return m_stepTable;
}

const LineTrace& LineDrawingWorkspace::currentTrace() const
{
    return m_trace;
}

bool LineDrawingWorkspace::hasValidTrace() const
{
    return m_traceValid;
}

LineAlgorithm LineDrawingWorkspace::selectedAlgorithm() const
{
    return static_cast<LineAlgorithm>(m_algorithmCombo->currentData().toInt());
}

int LineDrawingWorkspace::currentStep() const
{
    return m_playbackBar->currentStep();
}

void LineDrawingWorkspace::runAlgorithm()
{
    const Point2i start{m_x0Spin->value(), m_y0Spin->value()};
    const Point2i end{m_x1Spin->value(), m_y1Spin->value()};
    const LineAlgorithm algo = selectedAlgorithm();

    m_trace = (algo == LineAlgorithm::DDA)
        ? generateDdaLine(start, end)
        : generateBresenhamLine(start, end);
    m_traceValid = m_trace.isValid();

    m_canvas->setWorldBounds(computeWorldBounds(start, end));
    m_canvas->setReferenceLine(
        Point2d{static_cast<double>(start.x), static_cast<double>(start.y)},
        Point2d{static_cast<double>(end.x), static_cast<double>(end.y)});

    updateParametersSummary();
    populateTable();

    m_playbackBar->setStepCount(m_trace.stepCount());
    if (m_traceValid) {
        applyStepToUi(0);
    }
}

void LineDrawingWorkspace::applyExamplePreset(int index)
{
    if (index == 0) {
        const QSignalBlocker bx0(m_x0Spin);
        const QSignalBlocker by0(m_y0Spin);
        const QSignalBlocker bx1(m_x1Spin);
        const QSignalBlocker by1(m_y1Spin);
        m_x0Spin->setValue(2);
        m_y0Spin->setValue(1);
        m_x1Spin->setValue(9);
        m_y1Spin->setValue(5);
    }
}

void LineDrawingWorkspace::onExampleSelected(int index)
{
    applyExamplePreset(index);
    invalidateTrace();
}

void LineDrawingWorkspace::onInputsModified()
{
    if (m_exampleCombo && m_exampleCombo->currentIndex() != 1) {
        const QSignalBlocker blocker(m_exampleCombo);
        m_exampleCombo->setCurrentIndex(1); // Custom
    }
    invalidateTrace();
}

void LineDrawingWorkspace::onPlaybackStepChanged(int index)
{
    if (!m_traceValid) {
        return;
    }
    applyStepToUi(index);
}

void LineDrawingWorkspace::onTableSelectionChanged()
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

void LineDrawingWorkspace::invalidateTrace()
{
    m_traceValid = false;
    m_trace.steps.clear();

    m_playbackBar->setStepCount(0);
    m_canvas->clearPlottedPixels();
    m_canvas->clearCurrentPixel();
    m_canvas->clearReferenceGeometry();

    {
        const QSignalBlocker blocker(m_stepTable);
        m_stepTable->setRowCount(0);
    }

    m_summaryLabel->setText(tr("Parameters modified — click Run Algorithm to generate a fresh trace."));
    m_stepValue->setText(QStringLiteral("-"));
    m_pixelValue->setText(QStringLiteral("-"));
    m_algorithmValue->setText(algorithmDisplayName(selectedAlgorithm()));
    m_decisionValue->setText(QStringLiteral("-"));
    m_movementValue->setText(QStringLiteral("-"));
    m_explanationValue->setText(tr("No active trace. Press Run Algorithm to execute."));
}

void LineDrawingWorkspace::updateParametersSummary()
{
    if (!m_traceValid) {
        return;
    }

    if (m_trace.algorithm == LineAlgorithm::DDA) {
        if (m_trace.totalSteps == 0) {
            m_summaryLabel->setText(
                tr("DDA (Degenerate): start = end = (%1, %2), dx = 0, dy = 0, steps = max(|dx|,|dy|) = 0 (single pixel, no division).")
                    .arg(m_trace.start.x)
                    .arg(m_trace.start.y));
        } else {
            m_summaryLabel->setText(
                tr("DDA: dx = %1, dy = %2, steps = max(|dx|,|dy|) = %3, xInc = dx/steps = %4, yInc = dy/steps = %5")
                    .arg(m_trace.dx)
                    .arg(m_trace.dy)
                    .arg(m_trace.totalSteps)
                    .arg(QString::number(m_trace.xIncrement, 'f', 3))
                    .arg(QString::number(m_trace.yIncrement, 'f', 3)));
        }
    } else {
        const QString majorAxis = m_trace.xMajor ? tr("X") : tr("Y");
        const int minorSpan = m_trace.xMajor ? m_trace.dy : m_trace.dx;
        m_summaryLabel->setText(
            tr("Bresenham (%1-major): |dx| = %2, |dy| = %3, major = %4, minor = %5, p0 = 2*minor - major = %6, step = (%7, %8)")
                .arg(majorAxis)
                .arg(m_trace.dx)
                .arg(m_trace.dy)
                .arg(m_trace.totalSteps)
                .arg(minorSpan)
                .arg(m_trace.initialDecisionParameter)
                .arg(m_trace.sx)
                .arg(m_trace.sy));
    }
}

void LineDrawingWorkspace::populateTable()
{
    const QSignalBlocker blocker(m_stepTable);
    m_stepTable->setRowCount(m_trace.stepCount());

    const bool isDda = (m_trace.algorithm == LineAlgorithm::DDA);

    for (int row = 0; row < m_trace.stepCount(); ++row) {
        const LineStep* step = m_trace.stepAt(row);
        if (!step) {
            continue;
        }

        const QString pixelText = QStringLiteral("(%1, %2)").arg(step->pixel.x).arg(step->pixel.y);
        const QString calcXText = step->calculatedX.has_value()
            ? QString::number(*step->calculatedX, 'f', 3)
            : QStringLiteral("-");
        const QString calcYText = step->calculatedY.has_value()
            ? QString::number(*step->calculatedY, 'f', 3)
            : QStringLiteral("-");
        const QString decisionText = step->decisionParameter.has_value()
            ? QString::number(*step->decisionParameter)
            : QStringLiteral("-");

        QString moveText = QStringLiteral("-");
        if (isDda) {
            if (step->movement == LineMove::Start) {
                moveText = movementDisplayName(step->movement);
            }
        } else {
            moveText = movementDisplayName(step->movement);
        }

        auto makeItem = [](const QString& text) {
            auto* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };

        m_stepTable->setItem(row, 0, makeItem(QString::number(step->stepIndex + 1)));
        m_stepTable->setItem(row, 1, makeItem(pixelText));
        m_stepTable->setItem(row, 2, makeItem(calcXText));
        m_stepTable->setItem(row, 3, makeItem(calcYText));
        m_stepTable->setItem(row, 4, makeItem(decisionText));
        m_stepTable->setItem(row, 5, makeItem(moveText));
    }
}

void LineDrawingWorkspace::applyStepToUi(int index)
{
    const LineStep* current = m_trace.stepAt(index);
    if (!current) {
        m_canvas->clearPlottedPixels();
        m_canvas->clearCurrentPixel();
        return;
    }

    std::vector<Point2i> cumulative;
    cumulative.reserve(static_cast<std::size_t>(index) + 1);
    for (int i = 0; i <= index; ++i) {
        if (const LineStep* s = m_trace.stepAt(i)) {
            cumulative.push_back(s->pixel);
        }
    }

    m_canvas->setPlottedPixels(cumulative);
    m_canvas->setCurrentPixel(current->pixel);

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
    m_pixelValue->setText(QStringLiteral("(%1, %2)").arg(current->pixel.x).arg(current->pixel.y));
    m_algorithmValue->setText(algorithmDisplayName(m_trace.algorithm));

    if (current->decisionParameter.has_value()) {
        m_decisionValue->setText(QString::number(*current->decisionParameter));
    } else {
        m_decisionValue->setText(QStringLiteral("-"));
    }

    if (m_trace.algorithm == LineAlgorithm::DDA) {
        m_movementValue->setText(
            current->movement == LineMove::Start ? movementDisplayName(LineMove::Start) : tr("DDA Step"));
    } else {
        m_movementValue->setText(movementDisplayName(current->movement));
    }

    m_explanationValue->setText(buildStepExplanation(*current));
}

QString LineDrawingWorkspace::algorithmDisplayName(LineAlgorithm algorithm) const
{
    switch (algorithm) {
    case LineAlgorithm::DDA:
        return tr("DDA");
    case LineAlgorithm::Bresenham:
        return tr("Bresenham");
    }
    return tr("DDA");
}

QString LineDrawingWorkspace::movementDisplayName(LineMove movement) const
{
    switch (movement) {
    case LineMove::Start:
        return tr("Start");
    case LineMove::DDAIncrement:
        return tr("DDA Increment");
    case LineMove::East:
        return tr("E");
    case LineMove::West:
        return tr("W");
    case LineMove::North:
        return tr("N");
    case LineMove::South:
        return tr("S");
    case LineMove::NorthEast:
        return tr("NE");
    case LineMove::NorthWest:
        return tr("NW");
    case LineMove::SouthEast:
        return tr("SE");
    case LineMove::SouthWest:
        return tr("SW");
    }
    return QStringLiteral("-");
}

QString LineDrawingWorkspace::buildStepExplanation(const LineStep& step) const
{
    const int displayStep = step.stepIndex + 1;

    if (m_trace.algorithm == LineAlgorithm::DDA) {
        const QString cx = QString::number(step.calculatedX.value_or(0.0), 'f', 3);
        const QString cy = QString::number(step.calculatedY.value_or(0.0), 'f', 3);
        if (m_trace.totalSteps == 0) {
            return tr("Step %1 (degenerate k = 0): Start = End = (%2, %3), so steps = max(|dx|, |dy|) = 0 "
                      "avoids division by zero; plotted single pixel (%2, %3).")
                .arg(displayStep)
                .arg(step.pixel.x)
                .arg(step.pixel.y);
        }
        if (step.movement == LineMove::Start) {
            return tr("Step %1 (k = 0): dx = %2, dy = %3, steps = max(|dx|, |dy|) = %4 so |xInc|, |yInc| <= 1 "
                      "(prevents pixel gaps). Initialized exact (x0, y0) = (%5, %6) -> pixel (%7, %8); "
                      "next x_{k+1} = x_k + xInc, y_{k+1} = y_k + yInc.")
                .arg(displayStep)
                .arg(m_trace.dx)
                .arg(m_trace.dy)
                .arg(m_trace.totalSteps)
                .arg(cx, cy)
                .arg(step.pixel.x)
                .arg(step.pixel.y);
        }

        const LineStep* prev = m_trace.stepAt(step.stepIndex - 1);
        const QString prevX = QString::number(prev && prev->calculatedX.has_value() ? *prev->calculatedX : 0.0, 'f', 3);
        const QString prevY = QString::number(prev && prev->calculatedY.has_value() ? *prev->calculatedY : 0.0, 'f', 3);
        return tr("Step %1 (k = %2): x_k = %3 + (%4) = %5, y_k = %6 + (%7) = %8; "
                  "rounds unrounded coordinates to pixel (%9, %10).")
            .arg(displayStep)
            .arg(step.stepIndex)
            .arg(prevX,
                 QString::number(m_trace.xIncrement, 'f', 3),
                 cx,
                 prevY,
                 QString::number(m_trace.yIncrement, 'f', 3),
                 cy)
            .arg(step.pixel.x)
            .arg(step.pixel.y);
    }

    const int majorSpan = m_trace.totalSteps;
    const int minorSpan = m_trace.xMajor ? m_trace.dy : m_trace.dx;
    const QString majorName = m_trace.xMajor ? tr("X-major") : tr("Y-major");

    if (step.movement == LineMove::Start) {
        if (majorSpan == 0) {
            return tr("Step %1 (degenerate): Start = End = (%2, %3), so major = max(|dx|, |dy|) = 0 "
                      "and no iterative steps are required.")
                .arg(displayStep)
                .arg(step.pixel.x)
                .arg(step.pixel.y);
        }
        return tr("Step %1: Generalized %2 Bresenham uses integer p0 = 2*minor - major = 2(%3) - %4 = %5 "
                  "(eliminates floating-point math by scaling error by 2*major). Start pixel: (%6, %7).")
            .arg(displayStep)
            .arg(majorName)
            .arg(minorSpan)
            .arg(majorSpan)
            .arg(step.decisionParameter.value_or(0))
            .arg(step.pixel.x)
            .arg(step.pixel.y);
    }

    const std::int64_t pBefore = step.decisionParameterBeforeMove.value_or(0);
    const std::int64_t pAfter = step.decisionParameter.value_or(0);
    const QString moveName = movementDisplayName(step.movement);
    const std::int64_t twoMinor = 2LL * minorSpan;
    const std::int64_t twoDiff = 2LL * minorSpan - 2LL * majorSpan;

    if (pBefore < 0) {
        return tr("Step %1 (%2): Prior integer p = %3 < 0 -> move %4 along major axis only (minor fixed) "
                  "to (%5, %6); updated p = p + 2*minor = %3 + %7 = %8.")
            .arg(displayStep)
            .arg(majorName)
            .arg(pBefore)
            .arg(moveName)
            .arg(step.pixel.x)
            .arg(step.pixel.y)
            .arg(twoMinor)
            .arg(pAfter);
    }

    return tr("Step %1 (%2): Prior integer p = %3 >= 0 -> move %4 (step both major and minor axes) "
              "to (%5, %6); updated p = p + 2*minor - 2*major = %3 + (%7) = %8.")
        .arg(displayStep)
        .arg(majorName)
        .arg(pBefore)
        .arg(moveName)
        .arg(step.pixel.x)
        .arg(step.pixel.y)
        .arg(twoDiff)
        .arg(pAfter);
}

Rect2d LineDrawingWorkspace::computeWorldBounds(const Point2i& start, const Point2i& end) const
{
    const int minX = std::min({-10, start.x - 2, end.x - 2});
    const int maxX = std::max({10, start.x + 2, end.x + 2});
    const int minY = std::min({-10, start.y - 2, end.y - 2});
    const int maxY = std::max({10, start.y + 2, end.y + 2});

    return Rect2d{
        static_cast<double>(minX),
        static_cast<double>(minY),
        static_cast<double>(maxX),
        static_cast<double>(maxY)
    };
}

void LineDrawingWorkspace::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void LineDrawingWorkspace::retranslateUi()
{
    m_algoLabel->setText(tr("Algorithm:"));
    m_exampleLabel->setText(tr("Example:"));
    m_x0Label->setText(tr("X0:"));
    m_y0Label->setText(tr("Y0:"));
    m_x1Label->setText(tr("X1:"));
    m_y1Label->setText(tr("Y1:"));
    m_legendIdealLabel->setText(tr("Ideal Line"));
    m_legendPlottedLabel->setText(tr("Plotted Pixel"));
    m_legendActiveLabel->setText(tr("Active Step"));
    m_runButton->setText(tr("Run Algorithm"));

    {
        const QSignalBlocker blocker(m_algorithmCombo);
        if (m_algorithmCombo->count() >= 2) {
            m_algorithmCombo->setItemText(0, tr("DDA"));
            m_algorithmCombo->setItemText(1, tr("Bresenham"));
        }
    }
    {
        const QSignalBlocker blocker(m_exampleCombo);
        if (m_exampleCombo->count() >= 2) {
            m_exampleCombo->setItemText(0, tr("Lecture Example"));
            m_exampleCombo->setItemText(1, tr("Custom"));
        }
    }

    m_infoHeading->setText(tr("Current Step Details"));
    m_stepKeyLabel->setText(tr("Step:"));
    m_pixelKeyLabel->setText(tr("Selected Pixel:"));
    m_algoKeyLabel->setText(tr("Algorithm:"));
    m_decisionKeyLabel->setText(tr("Decision P:"));
    m_movementKeyLabel->setText(tr("Movement:"));
    m_tableHeading->setText(tr("Step Calculation Table"));

    const int savedRow = m_stepTable->currentRow();
    const int savedCol = m_stepTable->currentColumn();
    m_stepTable->setHorizontalHeaderLabels({
        tr("Step"),
        tr("Pixel"),
        tr("Calculated X"),
        tr("Calculated Y"),
        tr("Decision P"),
        tr("Movement")
    });

    if (m_traceValid) {
        updateParametersSummary();
        {
            const QSignalBlocker tableBlocker(m_stepTable);
            const QSignalBlocker selBlocker(m_stepTable->selectionModel());
            const bool isDda = (m_trace.algorithm == LineAlgorithm::DDA);
            for (int row = 0; row < m_stepTable->rowCount(); ++row) {
                const LineStep* step = m_trace.stepAt(row);
                if (!step) {
                    continue;
                }
                QString moveText = QStringLiteral("-");
                if (!isDda || step->movement == LineMove::Start) {
                    moveText = movementDisplayName(step->movement);
                }
                if (QTableWidgetItem* item = m_stepTable->item(row, 5)) {
                    item->setText(moveText);
                }
            }
            if (savedRow >= 0 && savedRow < m_stepTable->rowCount()) {
                m_stepTable->setCurrentCell(savedRow, std::max(0, savedCol),
                                            QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            }
        }
        applyStepToUi(m_playbackBar->currentStep());
    } else {
        m_summaryLabel->setText(tr("Parameters modified — click Run Algorithm to generate a fresh trace."));
        m_algorithmValue->setText(algorithmDisplayName(selectedAlgorithm()));
        m_explanationValue->setText(tr("No active trace. Press Run Algorithm to execute."));
    }
}
