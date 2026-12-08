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

class EllipseDrawingWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit EllipseDrawingWorkspace(QWidget* parent = nullptr);

    CanvasWidget* canvas() const;
    PlaybackBar* playbackBar() const;
    QTableWidget* stepTable() const;
    const EllipseTrace& currentTrace() const;
    bool hasValidTrace() const;
    EllipseAlgorithm selectedAlgorithm() const;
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

    QString algorithmDisplayName(EllipseAlgorithm algorithm) const;
    QString regionDisplayName(EllipseRegion region) const;
    QString movementDisplayName(EllipseMove movement) const;
    QString formatDecisionParameter(double value) const;
    QString buildStepExplanation(const EllipseStep& step) const;
    Rect2d computeWorldBounds(const Point2i& center, int rx, int ry) const;

    EllipseTrace m_trace;
    bool m_traceValid = false;

    QLabel* m_algoLabel = nullptr;
    QLabel* m_exampleLabel = nullptr;
    QLabel* m_xcLabel = nullptr;
    QLabel* m_ycLabel = nullptr;
    QLabel* m_rxLabel = nullptr;
    QLabel* m_ryLabel = nullptr;
    QLabel* m_legendIdealLabel = nullptr;
    QLabel* m_legendPlottedLabel = nullptr;
    QLabel* m_legendActiveLabel = nullptr;
    QLabel* m_infoHeading = nullptr;
    QLabel* m_stepKeyLabel = nullptr;
    QLabel* m_regionLocalKeyLabel = nullptr;
    QLabel* m_algoKeyLabel = nullptr;
    QLabel* m_dxDyKeyLabel = nullptr;
    QLabel* m_decisionKeyLabel = nullptr;
    QLabel* m_pixelsKeyLabel = nullptr;
    QLabel* m_tableHeading = nullptr;

    QComboBox* m_algorithmCombo = nullptr;
    QComboBox* m_exampleCombo = nullptr;
    QSpinBox* m_xcSpin = nullptr;
    QSpinBox* m_ycSpin = nullptr;
    QSpinBox* m_rxSpin = nullptr;
    QSpinBox* m_rySpin = nullptr;
    QLabel* m_deltaThetaLabel = nullptr;
    QDoubleSpinBox* m_deltaThetaSpin = nullptr;
    QPushButton* m_runButton = nullptr;
    QLabel* m_summaryLabel = nullptr;

    CanvasWidget* m_canvas = nullptr;
    PlaybackBar* m_playbackBar = nullptr;
    QTableWidget* m_stepTable = nullptr;

    QLabel* m_stepValue = nullptr;
    QLabel* m_regionLocalValue = nullptr;
    QLabel* m_algorithmValue = nullptr;
    QLabel* m_dxDyValue = nullptr;
    QLabel* m_decisionValue = nullptr;
    QLabel* m_pixelsCountValue = nullptr;
    QLabel* m_explanationValue = nullptr;
};
