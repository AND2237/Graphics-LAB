#pragma once

#include "core/TraceTypes.h"

#include <QWidget>

class CanvasWidget;
class PlaybackBar;
class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

class LineDrawingWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit LineDrawingWorkspace(QWidget* parent = nullptr);

    CanvasWidget* canvas() const;
    PlaybackBar* playbackBar() const;
    QTableWidget* stepTable() const;
    const LineTrace& currentTrace() const;
    bool hasValidTrace() const;
    LineAlgorithm selectedAlgorithm() const;
    int currentStep() const;

public slots:
    void runAlgorithm();

private slots:
    void onExampleSelected(int index);
    void onInputsModified();
    void onPlaybackStepChanged(int index);
    void onTableSelectionChanged();

private:
    void applyExamplePreset(int index);
    void updateParametersSummary();
    void populateTable();
    void applyStepToUi(int index);
    void invalidateTrace();

    QString algorithmDisplayName(LineAlgorithm algorithm) const;
    QString movementDisplayName(LineMove movement) const;
    QString buildStepExplanation(const LineStep& step) const;
    Rect2d computeWorldBounds(const Point2i& start, const Point2i& end) const;

    LineTrace m_trace;
    bool m_traceValid = false;

    QComboBox* m_algorithmCombo = nullptr;
    QComboBox* m_exampleCombo = nullptr;
    QSpinBox* m_x0Spin = nullptr;
    QSpinBox* m_y0Spin = nullptr;
    QSpinBox* m_x1Spin = nullptr;
    QSpinBox* m_y1Spin = nullptr;
    QPushButton* m_runButton = nullptr;
    QLabel* m_summaryLabel = nullptr;

    CanvasWidget* m_canvas = nullptr;
    PlaybackBar* m_playbackBar = nullptr;
    QTableWidget* m_stepTable = nullptr;

    QLabel* m_stepValue = nullptr;
    QLabel* m_pixelValue = nullptr;
    QLabel* m_algorithmValue = nullptr;
    QLabel* m_decisionValue = nullptr;
    QLabel* m_movementValue = nullptr;
    QLabel* m_explanationValue = nullptr;
};
