#include "ui/workspaces/LearningPage.h"

#include <QCoreApplication>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

QScrollArea* wrapInScrollArea(QWidget* content, const QString& scrollName, QWidget* parent)
{
    auto* scroll = new QScrollArea(parent);
    scroll->setObjectName(scrollName);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(content);
    return scroll;
}

} // namespace

LearningPage::LearningPage(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("learningPage"));

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(16, 12, 16, 14);
    rootLayout->setSpacing(8);

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("learningTabs"));

    auto* quickTab = wrapInScrollArea(
        createQuickStartTab(m_tabs), QStringLiteral("learningQuickStartScroll"), m_tabs);
    auto* refTab = wrapInScrollArea(
        createAlgorithmReferenceTab(m_tabs), QStringLiteral("learningReferenceScroll"), m_tabs);
    auto* aboutTab = wrapInScrollArea(
        createAboutTab(m_tabs), QStringLiteral("learningAboutScroll"), m_tabs);

    m_tabs->addTab(quickTab, tr("Quick Start"));
    m_tabs->addTab(refTab, tr("Algorithm Reference"));
    m_tabs->addTab(aboutTab, tr("About"));

    auto* cornerWidget = new QWidget(m_tabs);
    auto* cornerLayout = new QHBoxLayout(cornerWidget);
    cornerLayout->setContentsMargins(0, 0, 0, 2);
    auto* backButton = new QPushButton(tr("Return to Dashboard"), cornerWidget);
    backButton->setObjectName(QStringLiteral("secondaryActionButton"));
    backButton->setCursor(Qt::PointingHandCursor);
    connect(backButton, &QPushButton::clicked, this, &LearningPage::backToDashboardRequested);
    cornerLayout->addWidget(backButton);
    m_tabs->setCornerWidget(cornerWidget, Qt::TopRightCorner);

    rootLayout->addWidget(m_tabs, 1);
}

QTabWidget* LearningPage::tabs() const
{
    return m_tabs;
}

QFrame* LearningPage::createSectionCard(const QString& tag,
                                        const QString& title,
                                        QWidget* parent,
                                        QVBoxLayout** outLayout)
{
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("learningSectionCard"));

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(8);

    if (!tag.isEmpty()) {
        auto* tagLabel = new QLabel(tag, card);
        tagLabel->setObjectName(QStringLiteral("cardTag"));
        layout->addWidget(tagLabel);
    }

    auto* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("cardTitle"));
    titleLabel->setWordWrap(true);
    layout->addWidget(titleLabel);

    if (outLayout) {
        *outLayout = layout;
    }
    return card;
}

void LearningPage::addConceptRow(QVBoxLayout* layout,
                                 const QString& name,
                                 const QString& description,
                                 QWidget* parent)
{
    auto* row = new QFrame(parent);
    row->setObjectName(QStringLiteral("learningItemRow"));
    auto* rowLayout = new QVBoxLayout(row);
    rowLayout->setContentsMargins(12, 8, 12, 8);
    rowLayout->setSpacing(3);

    auto* nameLabel = new QLabel(name, row);
    nameLabel->setObjectName(QStringLiteral("learningItemTitle"));
    nameLabel->setWordWrap(true);

    auto* descLabel = new QLabel(description, row);
    descLabel->setObjectName(QStringLiteral("learningItemBody"));
    descLabel->setWordWrap(true);

    rowLayout->addWidget(nameLabel);
    rowLayout->addWidget(descLabel);
    layout->addWidget(row);
}

QWidget* LearningPage::createQuickStartTab(QWidget* parent)
{
    auto* container = new QWidget(parent);
    container->setObjectName(QStringLiteral("learningQuickStartTab"));

    auto* mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(6, 12, 6, 12);
    mainLayout->setSpacing(12);

    QVBoxLayout* introLayout = nullptr;
    QFrame* introCard = createSectionCard(
        tr("WORKFLOW GUIDE"),
        tr("Quick Start: Using GRAPHICS LAB"),
        container,
        &introLayout);
    auto* introDesc = new QLabel(
        tr("Follow these six steps to configure inputs, execute algorithms, and inspect mathematical "
           "decisions alongside the live coordinate canvas."),
        introCard);
    introDesc->setObjectName(QStringLiteral("cardDescription"));
    introDesc->setWordWrap(true);
    introLayout->addWidget(introDesc);
    mainLayout->addWidget(introCard);

    QVBoxLayout* stepsLayout = nullptr;
    QFrame* stepsCard = createSectionCard(
        tr("STEP-BY-STEP WORKFLOW"),
        tr("Standard Laboratory Sequence"),
        container,
        &stepsLayout);

    addConceptRow(
        stepsLayout,
        tr("1. Choose a Laboratory"),
        tr("Select a workspace from the sidebar or Dashboard: Rasterization Lab (scan-conversion for "
           "Line Drawing, Circle Drawing, and Ellipse Drawing), Transformations Lab (2D homogeneous "
           "polygon matrices and sequences), or Clipping Lab (Point Clipping, Line Clipping, "
           "Polygon Clipping, and Window-to-Viewport mapping)."),
        stepsCard);

    addConceptRow(
        stepsLayout,
        tr("2. Select an Algorithm or Operation"),
        tr("Inside the workspace, choose the method or mode: Algorithm (DDA / Bresenham; Direct Cartesian, "
           "Polar, Incremental Polar, Midpoint, Bresenham; or Direct Cartesian, Parametric, Polar, Midpoint), "
           "Transformations Type (Translation, Scaling, Rotation, Reflection, Shearing) queued top-to-bottom, "
           "or Clipping Mode and Line Algorithm (Cohen-Sutherland / Liang-Barsky)."),
        stepsCard);

    addConceptRow(
        stepsLayout,
        tr("3. Load an Example or Enter Custom Inputs"),
        tr("Use the Example (or Preset) selector to load ready-to-run coordinates, window bounds, or "
           "transformation queues into the editable controls. Selecting a preset does not run the "
           "algorithm automatically: you may edit any value before running, and manual edits switch "
           "the selector to Custom where supported."),
        stepsCard);

    addConceptRow(
        stepsLayout,
        tr("4. Execute the Algorithm"),
        tr("Click Run Algorithm (Rasterization), Run Sequence (Transformations), or Run Clipping / "
           "Run Mapping (Clipping Lab) to generate a fresh trace, update the parameter summary, and "
           "populate the Canvas and calculation tables."),
        stepsCard);

    addConceptRow(
        stepsLayout,
        tr("5. Inspect Execution Steps"),
        tr("Use the Canvas for visual geometry, the Step Calculation Table / Trace Steps table for tabular "
           "values, Current Step Details for mathematical explanations, and PlaybackBar (Restart, Previous, "
           "Play, Next, and Speed control). Clicking a calculation-table row jumps directly to that step; "
           "in Clipping Lab, trace tables also support keyboard Up/Down arrow navigation."),
        stepsCard);

    addConceptRow(
        stepsLayout,
        tr("6. Understand the Result"),
        tr("Canvas overlays stay synchronized with the mathematical explanation panel so you can connect each "
           "decision parameter, matrix product, or clipping boundary to its visual effect. All displayed "
           "trace sequence positions use consistent one-based numbering (for example, Step 2 / 8)."),
        stepsCard);

    mainLayout->addWidget(stepsCard);
    mainLayout->addStretch(1);
    return container;
}

QWidget* LearningPage::createAlgorithmReferenceTab(QWidget* parent)
{
    auto* container = new QWidget(parent);
    container->setObjectName(QStringLiteral("learningReferenceTab"));

    auto* mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(6, 12, 6, 12);
    mainLayout->setSpacing(12);

    // Group A: Rasterization
    QVBoxLayout* rasterLayout = nullptr;
    QFrame* rasterCard = createSectionCard(
        tr("MODULE 01 • RASTERIZATION"),
        tr("Line, Circle, and Ellipse Scan-Conversion"),
        container,
        &rasterLayout);

    addConceptRow(
        rasterLayout,
        tr("Line Drawing — DDA"),
        tr("Samples points at equal increments along the dominant displacement axis (steps = max(|dx|, |dy|)), "
           "accumulating unrounded floating-point coordinates and rounding each position to a discrete pixel."),
        rasterCard);

    addConceptRow(
        rasterLayout,
        tr("Line Drawing — Bresenham"),
        tr("Uses generalized all-octant integer decision arithmetic along the major axis to choose between "
           "keeping the minor coordinate fixed or stepping both axes without floating-point increments."),
        rasterCard);

    addConceptRow(
        rasterLayout,
        tr("Circle Drawing — Direct Cartesian & Polar"),
        tr("Direct Cartesian solves y = sqrt(r^2 - x^2) over the first octant with 8-way symmetry; Polar "
           "evaluates (r*cos(θ), r*sin(θ)) at multiples of Step Angle around the full circle and shifts by (Xc, Yc)."),
        rasterCard);

    addConceptRow(
        rasterLayout,
        tr("Circle Drawing — Incremental Polar"),
        tr("Starts at (r, 0) and advances around the circle by applying an unrounded fixed-angle rotation "
           "matrix recurrence before rounding local offsets and translating by center (Xc, Yc)."),
        rasterCard);

    addConceptRow(
        rasterLayout,
        tr("Circle Drawing — Midpoint vs. Bresenham"),
        tr("Both test candidate pixels E and SE over the first octant (x <= y) using 8-way symmetry with duplicate "
           "removal. Midpoint initializes p0 = 1 - r from the midpoint test, whereas Bresenham uses a distinct "
           "squared-distance error formulation initialized at d0 = 3 - 2r."),
        rasterCard);

    addConceptRow(
        rasterLayout,
        tr("Ellipse Drawing — Direct Cartesian, Parametric & Polar"),
        tr("Direct Cartesian solves y = ry*sqrt(1 - x^2/rx^2) over x = 0..rx; Parametric evaluates "
           "(rx*cos(θ), ry*sin(θ)) over 0°..90°; Polar evaluates angle-dependent radius r(θ) over 0°..90°. "
           "All three mirror first-quadrant points by 4-way symmetry."),
        rasterCard);

    addConceptRow(
        rasterLayout,
        tr("Ellipse Drawing — Midpoint"),
        tr("Splits the first quadrant into Region 1 (stepping along X while 2*ry^2*x < 2*rx^2*y) and Region 2 "
           "(stepping along Y while y >= 0). When the slope derivative criterion crosses 2*ry^2*x >= 2*rx^2*y, "
           "the algorithm transitions to Region 2 decision parameter p2 and plots 4-way symmetric pixels."),
        rasterCard);

    mainLayout->addWidget(rasterCard);

    // Group B: Two-Dimensional Transformations
    QVBoxLayout* transformLayout = nullptr;
    QFrame* transformCard = createSectionCard(
        tr("MODULE 02 • TRANSFORMATIONS"),
        tr("Two-Dimensional Homogeneous Transformations"),
        container,
        &transformLayout);

    addConceptRow(
        transformLayout,
        tr("Homogeneous Coordinates & 3×3 Matrices"),
        tr("2D vertices are represented as homogeneous column vectors v = [x, y, 1]^T so linear and affine "
           "operations share uniform 3×3 matrix multiplication (v' = M * v)."),
        transformCard);

    addConceptRow(
        transformLayout,
        tr("Core Operations"),
        tr("Translation shifts vertices by (tx, ty); Scaling scales coordinates by (sx, sy) about the origin; "
           "Rotation rotates counter-clockwise about the origin; Arbitrary-Pivot Rotation translates the pivot "
           "to the origin, rotates, and translates back; Reflection mirrors across X-axis, Y-axis, Origin, or "
           "line y = x; Horizontal and Vertical Shearing skew coordinates by shx or shy."),
        transformCard);

    addConceptRow(
        transformLayout,
        tr("Composite Transformations"),
        tr("Queued operations combine in order into M_total = Mn × ... × M2 × M1. The rightmost matrix (M1) "
           "acts first on the column vector v, demonstrating why matrix multiplication order matters."),
        transformCard);

    mainLayout->addWidget(transformCard);

    // Group C: Clipping and Viewing
    QVBoxLayout* clippingLayout = nullptr;
    QFrame* clippingCard = createSectionCard(
        tr("MODULE 03 • CLIPPING & VIEWING"),
        tr("Clipping Algorithms and Coordinate Mapping"),
        container,
        &clippingLayout);

    addConceptRow(
        clippingLayout,
        tr("Point Clipping (Point-in-Window)"),
        tr("Classifies a single point P(x, y) against inclusive rectangle bounds (xmin <= x <= xmax) ∧ "
           "(ymin <= y <= ymax) to accept or reject the point."),
        clippingCard);

    addConceptRow(
        clippingLayout,
        tr("Cohen–Sutherland Line Clipping"),
        tr("Assigns 4-bit outcodes (Top, Bottom, Right, Left) to both endpoints for trivial accept, trivial "
           "reject, or iterative clipping where outside endpoints are replaced at window boundaries."),
        clippingCard);

    addConceptRow(
        clippingLayout,
        tr("Liang–Barsky Line Clipping"),
        tr("Parameterizes P(t) = P1 + t*(P2 - P1) on [0, 1] and tightens entering (tEnter) and leaving (tLeave) "
           "bounds from the four linear constraints t*p <= q, distinguishing parallel and intersecting cases."),
        clippingCard);

    addConceptRow(
        clippingLayout,
        tr("Sutherland–Hodgman Polygon Clipping"),
        tr("Clips a polygon sequentially against Left, Right, Bottom, and Top boundaries, classifying each edge "
           "transition (In->In, In->Out, Out->Out, Out->In) to emit the clipped output polygon."),
        clippingCard);

    addConceptRow(
        clippingLayout,
        tr("Window-to-Viewport Mapping"),
        tr("A coordinate mapping operation (distinct from clipping) that transforms geometry from a World Window "
           "into a target Viewport using scale factors (sx, sy) and offsets (tx, ty) in a 3×3 matrix."),
        clippingCard);

    mainLayout->addWidget(clippingCard);

    // Group D: Core Mathematical Concepts
    QVBoxLayout* conceptsLayout = nullptr;
    QFrame* conceptsCard = createSectionCard(
        tr("FOUNDATIONS"),
        tr("Core Mathematical Concepts"),
        container,
        &conceptsLayout);

    addConceptRow(
        conceptsLayout,
        tr("Cartesian Coordinate System & Pixel Discretization"),
        tr("Algorithms operate in mathematical 2D Cartesian space (X right, Y up), while raster methods map "
           "continuous curves onto discrete integer pixel centers through rounding or integer decisions."),
        conceptsCard);

    addConceptRow(
        conceptsLayout,
        tr("Decision Parameters & Incremental Updates"),
        tr("Integer decision variables replace repeated roots, trigonometry, or divisions by tracking sign tests "
           "and adding constant or linear step updates."),
        conceptsCard);

    addConceptRow(
        conceptsLayout,
        tr("Symmetry in Raster Drawing"),
        tr("8-way circle symmetry and 4-way ellipse symmetry compute only one octant or quadrant and mirror pixels "
           "around the shape center while removing duplicate axis and diagonal points."),
        conceptsCard);

    addConceptRow(
        conceptsLayout,
        tr("Homogeneous Matrices, Composition & Windows/Viewports"),
        tr("3×3 matrices unify affine transforms via M_total = Mn × ... × M2 × M1 and describe the linear "
           "scaling and translation mapping a World Window into a Viewport rectangle."),
        conceptsCard);

    addConceptRow(
        conceptsLayout,
        tr("Parametric Lines & Trace-Based Execution"),
        tr("Parametric representation P(t) = P1 + t*(P2 - P1) underlies line clipping constraints, while trace "
           "objects record every step so Canvas, tables, and PlaybackBar remain synchronized."),
        conceptsCard);

    mainLayout->addWidget(conceptsCard);
    mainLayout->addStretch(1);
    return container;
}

QWidget* LearningPage::createAboutTab(QWidget* parent)
{
    auto* container = new QWidget(parent);
    container->setObjectName(QStringLiteral("learningAboutTab"));

    auto* mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(6, 12, 6, 12);
    mainLayout->setSpacing(12);

    QVBoxLayout* identityLayout = nullptr;
    QFrame* identityCard = createSectionCard(
        tr("APPLICATION IDENTITY"),
        tr("GRAPHICS LAB"),
        container,
        &identityLayout);

    auto* subtitleLabel = new QLabel(tr("Interactive Computer Graphics Laboratory"), identityCard);
    subtitleLabel->setObjectName(QStringLiteral("lblAboutSubtitle"));
    subtitleLabel->setWordWrap(true);

    auto* purposeLabel = new QLabel(
        tr("GRAPHICS LAB is an educational desktop application for visualizing, stepping through, and "
           "analyzing fundamental 2D computer graphics algorithms, geometric transformations, and "
           "clipping/viewing pipelines with live mathematical traces."),
        identityCard);
    purposeLabel->setObjectName(QStringLiteral("cardDescription"));
    purposeLabel->setWordWrap(true);

    identityLayout->addWidget(subtitleLabel);
    identityLayout->addWidget(purposeLabel);
    mainLayout->addWidget(identityCard);

    QVBoxLayout* techLayout = nullptr;
    QFrame* techCard = createSectionCard(
        tr("BUILD & TECHNICAL DETAILS"),
        tr("Application & Technology Summary"),
        container,
        &techLayout);

    const QString appVersion = QCoreApplication::applicationVersion().isEmpty()
        ? QStringLiteral("0.1.0")
        : QCoreApplication::applicationVersion();

    auto* metaGrid = new QGridLayout();
    metaGrid->setContentsMargins(0, 4, 0, 0);
    metaGrid->setHorizontalSpacing(14);
    metaGrid->setVerticalSpacing(6);

    auto addMetaRow = [metaGrid, techCard](int row,
                                           const QString& key,
                                           const QString& val,
                                           const QString& objName) {
        auto* keyLbl = new QLabel(key, techCard);
        keyLbl->setObjectName(QStringLiteral("infoKeyLabel"));
        auto* valLbl = new QLabel(val, techCard);
        valLbl->setObjectName(objName);
        valLbl->setProperty("infoValue", true);
        valLbl->setWordWrap(true);
        metaGrid->addWidget(keyLbl, row, 0, Qt::AlignTop);
        metaGrid->addWidget(valLbl, row, 1, Qt::AlignTop);
    };

    addMetaRow(0, tr("Application:"), tr("GRAPHICS LAB"), QStringLiteral("lblAboutAppName"));
    addMetaRow(1, tr("Version:"), appVersion, QStringLiteral("lblAboutVersion"));
    addMetaRow(2, tr("Language Standard:"), tr("C++17"), QStringLiteral("lblAboutCpp"));
    addMetaRow(3, tr("UI Framework:"), tr("Qt 6 Widgets"), QStringLiteral("lblAboutQt"));
    addMetaRow(4, tr("Build System:"), tr("CMake"), QStringLiteral("lblAboutBuild"));
    metaGrid->setColumnStretch(1, 1);

    techLayout->addLayout(metaGrid);
    mainLayout->addWidget(techCard);
    mainLayout->addStretch(1);
    return container;
}
