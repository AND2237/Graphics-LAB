#pragma once

#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"

#include <QWidget>

#include <array>

class CanvasWidget;
class PlaybackBar;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QGridLayout;
class QLabel;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class QShowEvent;
class QStackedWidget;
class QTableWidget;
class QTableWidgetItem;

class ClippingWorkspace : public QWidget {
    Q_OBJECT

public:
    enum class Mode {
        Point = 0,
        Line,
        Polygon,
        WindowToViewport
    };
    Q_ENUM(Mode)

    explicit ClippingWorkspace(QWidget* parent = nullptr);

    CanvasWidget* canvas() const;
    PlaybackBar* playbackBar() const;
    QTableWidget* stepTable() const;
    QTableWidget* detailTable() const;

    Mode currentMode() const;
    ClipAlgorithm currentLineAlgorithm() const;
    Rect2d clipWindow() const;
    Rect2d viewportRect() const;

    const PointClipTrace& pointTrace() const;
    const LineClipTrace& lineTrace() const;
    const PolygonClipTrace& polygonTrace() const;
    const WindowViewportTrace& windowViewportTrace() const;
    bool hasValidTrace() const;
    int currentStep() const;

public slots:
    void setMode(int modeIndex);
    void runClipping();
    void addPolygonVertex();
    void removeSelectedPolygonVertex();

private slots:
    void onModeChanged(int index);
    void onLineAlgorithmChanged(int index);
    void onPointExampleSelected(int index);
    void onLineExampleSelected(int index);
    void onPolyPresetChanged(int index);
    void onPolyVertexItemChanged(QTableWidgetItem* item);
    void onInputModified();
    void onPlaybackStepChanged(int index);

private:
    void applyPointExamplePreset(int index);
    void applyLineExamplePreset(int index);
    void syncExampleCombosWithWindow();
    void loadPolygonPreset(int presetIndex);
    void setPolygonInEditor(const Polygon2d& polygon);
    Polygon2d readPolygonFromEditor(bool* ok = nullptr) const;
    Polygon2d windowPolygonForMapping() const;

    void updateWindowValidation();
    void invalidateTrace();
    void updateCanvasIdlePreview();
    void selectStepFromTableRow(int row);
    void syncStepTableSelection(int row);
    void applyStepToUi(int index);
    void updateMatrixGrid(const Matrix3x3& matrix);
    void populatePointStepTable();
    void populateLineStepTable();
    void populatePolygonStepTable();
    void populatePolygonEdgeDetailTable(const PolygonClipStep& step);
    void populateWindowViewportTables();

    QString formatOutcode(std::uint8_t code) const;
    QString formatBoundaryName(ClipBoundary boundary) const;
    QString formatDecisionName(ClipDecision decision) const;
    QString formatPolygonCaseName(PolygonClipCase clipCase) const;
    QString formatNum(double value) const;
    Rect2d computeWorldBounds() const;
    void updateResponsiveLayout();
    void retranslateUi();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void changeEvent(QEvent* event) override;

private:

    Mode m_mode = Mode::Line;
    bool m_traceValid = false;
    bool m_invalidPolygonError = false;

    // Static labels for retranslation
    QLabel* m_modeHeading = nullptr;
    QLabel* m_modeLabel = nullptr;
    QLabel* m_lineAlgoLabel = nullptr;
    QLabel* m_winXMinLabel = nullptr;
    QLabel* m_winXMaxLabel = nullptr;
    QLabel* m_winYMinLabel = nullptr;
    QLabel* m_winYMaxLabel = nullptr;
    QLabel* m_inputHeading = nullptr;
    QLabel* m_pointExampleLabel = nullptr;
    QLabel* m_pointXLabel = nullptr;
    QLabel* m_pointYLabel = nullptr;
    QLabel* m_lineExampleLabel = nullptr;
    QLabel* m_lineX1Label = nullptr;
    QLabel* m_lineY1Label = nullptr;
    QLabel* m_lineX2Label = nullptr;
    QLabel* m_lineY2Label = nullptr;
    QLabel* m_polyPresetLabel = nullptr;
    QLabel* m_vpTitleLabel = nullptr;
    QLabel* m_vpXMinLabel = nullptr;
    QLabel* m_vpXMaxLabel = nullptr;
    QLabel* m_vpYMinLabel = nullptr;
    QLabel* m_vpYMaxLabel = nullptr;
    QLabel* m_mapShapeLabel = nullptr;
    QLabel* m_mapPointXLabel = nullptr;
    QLabel* m_mapPointYLabel = nullptr;
    QLabel* m_canvasTitleLabel = nullptr;
    QLabel* m_legendWindowLabel = nullptr;
    QLabel* m_legendOriginalLabel = nullptr;
    QLabel* m_legendResultLabel = nullptr;
    QLabel* m_legendViewportLabel = nullptr;
    QLabel* m_legendIntersectionLabel = nullptr;
    QLabel* m_infoHeading = nullptr;
    QLabel* m_wvMatrixHeading = nullptr;
    QLabel* m_tableHeading = nullptr;

    PointClipTrace m_pointTrace;
    LineClipTrace m_lineTrace;
    PolygonClipTrace m_polygonTrace;
    WindowViewportTrace m_wvTrace;

    // Mode & algorithm controls
    QComboBox* m_modeCombo = nullptr;
    QWidget* m_lineAlgoRow = nullptr;
    QComboBox* m_lineAlgoCombo = nullptr;

    // Shared clipping window inputs
    QLabel* m_windowHeadingLabel = nullptr;
    QDoubleSpinBox* m_winXMinSpin = nullptr;
    QDoubleSpinBox* m_winXMaxSpin = nullptr;
    QDoubleSpinBox* m_winYMinSpin = nullptr;
    QDoubleSpinBox* m_winYMaxSpin = nullptr;
    QLabel* m_windowValidationLabel = nullptr;

    // Stacked mode-specific inputs
    QStackedWidget* m_inputStack = nullptr;

    // Point inputs
    QComboBox* m_pointExampleCombo = nullptr;
    QDoubleSpinBox* m_pointXSpin = nullptr;
    QDoubleSpinBox* m_pointYSpin = nullptr;

    // Line inputs
    QComboBox* m_lineExampleCombo = nullptr;
    QDoubleSpinBox* m_lineX1Spin = nullptr;
    QDoubleSpinBox* m_lineY1Spin = nullptr;
    QDoubleSpinBox* m_lineX2Spin = nullptr;
    QDoubleSpinBox* m_lineY2Spin = nullptr;

    // Polygon inputs
    QComboBox* m_polyPresetCombo = nullptr;
    QTableWidget* m_polyVertexTable = nullptr;
    QPushButton* m_addPolyVertexBtn = nullptr;
    QPushButton* m_removePolyVertexBtn = nullptr;

    // Window-to-Viewport inputs
    QDoubleSpinBox* m_vpXMinSpin = nullptr;
    QDoubleSpinBox* m_vpXMaxSpin = nullptr;
    QDoubleSpinBox* m_vpYMinSpin = nullptr;
    QDoubleSpinBox* m_vpYMaxSpin = nullptr;
    QComboBox* m_mapShapeCombo = nullptr;
    QDoubleSpinBox* m_mapPointXSpin = nullptr;
    QDoubleSpinBox* m_mapPointYSpin = nullptr;

    QPushButton* m_runBtn = nullptr;

    // Canvas + Playback + Right inspector layout
    QScrollArea* m_rightScroll = nullptr;
    QGridLayout* m_rightGrid = nullptr;
    QFrame* m_canvasCard = nullptr;
    QWidget* m_rightPanel = nullptr;
    bool m_compactLayout = false;
    CanvasWidget* m_canvas = nullptr;
    PlaybackBar* m_playbackBar = nullptr;
    QWidget* m_legendViewportSwatch = nullptr;
    QWidget* m_legendIntersectionSwatch = nullptr;

    // Right inspector
    QLabel* m_summaryLabel = nullptr;
    QLabel* m_infoPrimaryLabel = nullptr;
    QLabel* m_infoSecondaryLabel = nullptr;
    QFrame* m_matrixPanel = nullptr;
    std::array<QLabel*, 9> m_matrixCells{};
    QLabel* m_explanationLabel = nullptr;
    QTableWidget* m_stepTable = nullptr;
    QLabel* m_detailHeadingLabel = nullptr;
    QTableWidget* m_detailTable = nullptr;
};
