#pragma once

#include "core/TraceTypes.h"

#include <QWidget>

class CanvasWidget;
class PlaybackBar;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

class CircleDrawingWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit CircleDrawingWorkspace(QWidget* parent = nullptr);

    CanvasWidget* canvas() const;
    PlaybackBar* playbackBar() const;
    QTableWidget* stepTable() const;
    const CircleTrace& currentTrace() const;
    bool hasValidTrace() const;
    CircleAlgorithm selectedAlgorithm() const;
    int currentStep() const;

public slots:
    void runAlgorithm();

private slots:
    void onAlgorithmChanged(int index);
    void onExampleSelected(int index);
    void onInputsModified();
    void onPlaybackStepChanged(int index);
    void onTableSelectionChanged();

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslateUi();
    void applyExamplePreset(int index);
    void updateAngularControlState();
    void updateParametersSummary();
    void populateTable();
    void applyStepToUi(int index);
    void invalidateTrace();

    QString algorithmDisplayName(CircleAlgorithm algorithm) const;
    QString movementDisplayName(CircleMove movement) const;
    QString buildStepExplanation(const CircleStep& step) const;
    Rect2d computeWorldBounds(const Point2i& center, int radius) const;

    CircleTrace m_trace;
    bool m_traceValid = false;

    QLabel* m_algoLabel = nullptr;
    QLabel* m_exampleLabel = nullptr;
    QLabel* m_xcLabel = nullptr;
    QLabel* m_ycLabel = nullptr;
    QLabel* m_rLabel = nullptr;
    QLabel* m_legendIdealLabel = nullptr;
    QLabel* m_legendPlottedLabel = nullptr;
    QLabel* m_legendActiveLabel = nullptr;
    QLabel* m_infoHeading = nullptr;
    QLabel* m_stepKeyLabel = nullptr;
    QLabel* m_localKeyLabel = nullptr;
    QLabel* m_algoKeyLabel = nullptr;
    QLabel* m_decisionKeyLabel = nullptr;
    QLabel* m_pixelsKeyLabel = nullptr;
    QLabel* m_tableHeading = nullptr;

    QComboBox* m_algorithmCombo = nullptr;
    QComboBox* m_exampleCombo = nullptr;
    QSpinBox* m_xcSpin = nullptr;
    QSpinBox* m_ycSpin = nullptr;
    QSpinBox* m_radiusSpin = nullptr;
    QLabel* m_deltaThetaLabel = nullptr;
    QDoubleSpinBox* m_deltaThetaSpin = nullptr;
    QPushButton* m_runButton = nullptr;
    QLabel* m_summaryLabel = nullptr;

    CanvasWidget* m_canvas = nullptr;
    PlaybackBar* m_playbackBar = nullptr;
    QTableWidget* m_stepTable = nullptr;

    QLabel* m_stepValue = nullptr;
    QLabel* m_localPointValue = nullptr;
    QLabel* m_algorithmValue = nullptr;
    QLabel* m_decisionValue = nullptr;
    QLabel* m_pixelsCountValue = nullptr;
    QLabel* m_explanationValue = nullptr;
};
