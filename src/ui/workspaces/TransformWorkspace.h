#pragma once

#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"

#include <QWidget>

#include <array>
#include <vector>

class CanvasWidget;
class PlaybackBar;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QGridLayout;
class QLabel;
class QListWidget;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class QShowEvent;
class QStackedWidget;
class QTableWidget;
class QTableWidgetItem;

class TransformWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit TransformWorkspace(QWidget* parent = nullptr);

    CanvasWidget* canvas() const;
    PlaybackBar* playbackBar() const;
    QTableWidget* vertexEditorTable() const;
    QTableWidget* coordinateTraceTable() const;
    QListWidget* operationListWidget() const;
    const TransformTrace& currentTrace() const;
    bool hasValidTrace() const;
    int currentStep() const;

public slots:
    void addVertex();
    void removeSelectedVertex();
    void addOperation();
    void removeSelectedOperation();
    void moveSelectedOperationUp();
    void moveSelectedOperationDown();
    void runSequence();

private slots:
    void onPresetChanged(int index);
    void onExampleSelected(int index);
    void onVertexItemChanged(QTableWidgetItem* item);
    void onTransformTypeChanged(int index);
    void onOperationSelectionChanged();
    void onPlaybackStepChanged(int index);

private:
    void loadPresetPolygon(int presetIndex);
    void applyOperationPreset(int exampleIndex);
    void applyOperationToBuilder(const TransformOperation& op);
    void markCustomExample();
    void setPolygonInEditor(const Polygon2d& polygon);
    Polygon2d readPolygonFromEditor(bool* ok = nullptr) const;
    TransformOperation readCurrentOperationInput() const;
    QString formatOperationLabel(int orderNumber, const TransformOperation& op) const;
    QString formatMatrixNumber(double value) const;
    void refreshOperationListLabels();
    void updateActionButtons();
    void invalidateTrace();
    void applyStepToUi(int index);
    void updateMatrixGrid(const std::array<QLabel*, 9>& cells, const Matrix3x3& matrix);
    QString buildStepExplanation(const TransformStep& step) const;
    Rect2d computeWorldBounds(const TransformTrace& trace) const;
    void updateResponsiveLayout();
    void retranslateUi();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void changeEvent(QEvent* event) override;

private:

    std::vector<TransformOperation> m_operations;
    TransformTrace m_trace;
    bool m_traceValid = false;
    bool m_invalidPolygonError = false;

    // Labels for retranslation
    QLabel* m_shapeHeading = nullptr;
    QLabel* m_presetLabel = nullptr;
    QLabel* m_opHeading = nullptr;
    QLabel* m_exampleLabel = nullptr;
    QLabel* m_typeLabel = nullptr;
    QLabel* m_txLabel = nullptr;
    QLabel* m_tyLabel = nullptr;
    QLabel* m_sxLabel = nullptr;
    QLabel* m_syLabel = nullptr;
    QLabel* m_angleLabel = nullptr;
    QLabel* m_pivotXLabel = nullptr;
    QLabel* m_pivotYLabel = nullptr;
    QLabel* m_reflAxisLabel = nullptr;
    QLabel* m_shearModeLabel = nullptr;
    QLabel* m_shearFactorLabel = nullptr;
    QLabel* m_orderHintLabel = nullptr;
    QLabel* m_legendOriginalLabel = nullptr;
    QLabel* m_legendTransformedLabel = nullptr;
    QLabel* m_detailsHeading = nullptr;
    QLabel* m_stepKeyLabel = nullptr;
    QLabel* m_opKeyLabel = nullptr;
    QLabel* m_appliedMatrixHeading = nullptr;
    QLabel* m_compositeMatrixHeading = nullptr;
    QLabel* m_traceHeading = nullptr;

    // Shape editor
    QComboBox* m_presetCombo = nullptr;
    QTableWidget* m_vertexEditorTable = nullptr;
    QPushButton* m_addVertexBtn = nullptr;
    QPushButton* m_removeVertexBtn = nullptr;

    // Operation builder
    QComboBox* m_exampleCombo = nullptr;
    QComboBox* m_transformTypeCombo = nullptr;
    QStackedWidget* m_paramStack = nullptr;
    QDoubleSpinBox* m_txSpin = nullptr;
    QDoubleSpinBox* m_tySpin = nullptr;
    QDoubleSpinBox* m_sxSpin = nullptr;
    QDoubleSpinBox* m_sySpin = nullptr;
    QDoubleSpinBox* m_angleSpin = nullptr;
    QDoubleSpinBox* m_pivotXSpin = nullptr;
    QDoubleSpinBox* m_pivotYSpin = nullptr;
    QComboBox* m_reflectionCombo = nullptr;
    QComboBox* m_shearAxisCombo = nullptr;
    QDoubleSpinBox* m_shearFactorSpin = nullptr;
    QPushButton* m_addOpBtn = nullptr;

    QListWidget* m_operationList = nullptr;
    QPushButton* m_moveUpBtn = nullptr;
    QPushButton* m_moveDownBtn = nullptr;
    QPushButton* m_removeOpBtn = nullptr;
    QPushButton* m_runBtn = nullptr;

    // Visualization & inspection
    QScrollArea* m_rightScroll = nullptr;
    QGridLayout* m_rightGrid = nullptr;
    QFrame* m_canvasCard = nullptr;
    QWidget* m_rightPanel = nullptr;
    bool m_compactLayout = false;
    CanvasWidget* m_canvas = nullptr;
    PlaybackBar* m_playbackBar = nullptr;
    QLabel* m_summaryLabel = nullptr;
    QLabel* m_stepValue = nullptr;
    QLabel* m_opValue = nullptr;
    std::array<QLabel*, 9> m_appliedMatrixLabels{};
    std::array<QLabel*, 9> m_compositeMatrixLabels{};
    QLabel* m_explanationValue = nullptr;
    QTableWidget* m_coordTraceTable = nullptr;
};
