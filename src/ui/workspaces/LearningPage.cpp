#include "ui/workspaces/LearningPage.h"

#include <QCoreApplication>
#include <QEvent>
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

    m_tabs->addTab(quickTab, QString());
    m_tabs->addTab(refTab, QString());
    m_tabs->addTab(aboutTab, QString());

    m_cornerWidget = new QWidget(m_tabs);
    auto* cornerLayout = new QHBoxLayout(m_cornerWidget);
    cornerLayout->setContentsMargins(0, 0, 0, 2);
    m_backButton = new QPushButton(m_cornerWidget);
    m_backButton->setObjectName(QStringLiteral("secondaryActionButton"));
    m_backButton->setCursor(Qt::PointingHandCursor);
    connect(m_backButton, &QPushButton::clicked, this, &LearningPage::backToDashboardRequested);
    cornerLayout->addWidget(m_backButton);

    updateCornerWidgetPosition();

    rootLayout->addWidget(m_tabs, 1);

    retranslateUi();
}

QTabWidget* LearningPage::tabs() const
{
    return m_tabs;
}

void LearningPage::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (!event) {
        return;
    }
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    } else if (event->type() == QEvent::LayoutDirectionChange) {
        updateCornerWidgetPosition();
    }
}

void LearningPage::updateCornerWidgetPosition()
{
    if (!m_tabs || !m_cornerWidget) {
        return;
    }

    // Qt mirrors Qt::TopRightCorner automatically to the physical top-left under RTL.
    if (m_tabs->cornerWidget(Qt::TopLeftCorner) == m_cornerWidget) {
        m_tabs->setCornerWidget(nullptr, Qt::TopLeftCorner);
    }
    if (m_tabs->cornerWidget(Qt::TopRightCorner) != m_cornerWidget) {
        m_tabs->setCornerWidget(m_cornerWidget, Qt::TopRightCorner);
    }
    m_cornerWidget->show();

    const Qt::Alignment leadAlign = (isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignTop;
    if (m_aboutIdentityCard.title) {
        m_aboutIdentityCard.title->setAlignment(leadAlign);
    }
    for (QLabel* keyLbl : m_aboutKeyLabels) {
        if (keyLbl) {
            keyLbl->setAlignment(leadAlign);
        }
    }
    for (QLabel* valLbl : m_aboutValLabels) {
        if (valLbl) {
            valLbl->setAlignment(leadAlign);
        }
    }
}

QFrame* LearningPage::createSectionCard(QWidget* parent, QVBoxLayout** outLayout, SectionCardRefs* outRefs)
{
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("learningSectionCard"));

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(8);

    auto* tagLabel = new QLabel(card);
    tagLabel->setObjectName(QStringLiteral("cardTag"));
    layout->addWidget(tagLabel);

    auto* titleLabel = new QLabel(card);
    titleLabel->setObjectName(QStringLiteral("cardTitle"));
    titleLabel->setWordWrap(true);
    layout->addWidget(titleLabel);

    if (outLayout) {
        *outLayout = layout;
    }
    if (outRefs) {
        outRefs->tag = tagLabel;
        outRefs->title = titleLabel;
    }
    return card;
}

void LearningPage::addConceptRow(QVBoxLayout* layout, QWidget* parent, ConceptRowRefs* outRefs)
{
    auto* row = new QFrame(parent);
    row->setObjectName(QStringLiteral("learningItemRow"));
    auto* rowLayout = new QVBoxLayout(row);
    rowLayout->setContentsMargins(12, 8, 12, 8);
    rowLayout->setSpacing(3);

    auto* nameLabel = new QLabel(row);
    nameLabel->setObjectName(QStringLiteral("learningItemTitle"));
    nameLabel->setWordWrap(true);

    auto* descLabel = new QLabel(row);
    descLabel->setObjectName(QStringLiteral("learningItemBody"));
    descLabel->setWordWrap(true);

    rowLayout->addWidget(nameLabel);
    rowLayout->addWidget(descLabel);
    layout->addWidget(row);

    if (outRefs) {
        outRefs->title = nameLabel;
        outRefs->body = descLabel;
    }
}

QWidget* LearningPage::createQuickStartTab(QWidget* parent)
{
    auto* container = new QWidget(parent);
    container->setObjectName(QStringLiteral("learningQuickStartTab"));

    auto* mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(6, 12, 6, 12);
    mainLayout->setSpacing(12);

    QVBoxLayout* introLayout = nullptr;
    QFrame* introCard = createSectionCard(container, &introLayout, &m_qsIntroCard);
    m_qsIntroDesc = new QLabel(introCard);
    m_qsIntroDesc->setObjectName(QStringLiteral("cardDescription"));
    m_qsIntroDesc->setWordWrap(true);
    introLayout->addWidget(m_qsIntroDesc);
    mainLayout->addWidget(introCard);

    QVBoxLayout* stepsLayout = nullptr;
    QFrame* stepsCard = createSectionCard(container, &stepsLayout, &m_qsStepsCard);
    for (ConceptRowRefs& row : m_qsSteps) {
        addConceptRow(stepsLayout, stepsCard, &row);
    }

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
    QFrame* rasterCard = createSectionCard(container, &rasterLayout, &m_refRasterCard);
    for (ConceptRowRefs& row : m_refRasterRows) {
        addConceptRow(rasterLayout, rasterCard, &row);
    }
    mainLayout->addWidget(rasterCard);

    // Group B: Two-Dimensional Transformations
    QVBoxLayout* transformLayout = nullptr;
    QFrame* transformCard = createSectionCard(container, &transformLayout, &m_refTransformCard);
    for (ConceptRowRefs& row : m_refTransformRows) {
        addConceptRow(transformLayout, transformCard, &row);
    }
    mainLayout->addWidget(transformCard);

    // Group C: Clipping and Viewing
    QVBoxLayout* clippingLayout = nullptr;
    QFrame* clippingCard = createSectionCard(container, &clippingLayout, &m_refClippingCard);
    for (ConceptRowRefs& row : m_refClippingRows) {
        addConceptRow(clippingLayout, clippingCard, &row);
    }
    mainLayout->addWidget(clippingCard);

    // Group D: Core Mathematical Concepts
    QVBoxLayout* conceptsLayout = nullptr;
    QFrame* conceptsCard = createSectionCard(container, &conceptsLayout, &m_refFoundationsCard);
    for (ConceptRowRefs& row : m_refFoundationsRows) {
        addConceptRow(conceptsLayout, conceptsCard, &row);
    }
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
    QFrame* identityCard = createSectionCard(container, &identityLayout, &m_aboutIdentityCard);

    m_aboutSubtitleLabel = new QLabel(identityCard);
    m_aboutSubtitleLabel->setObjectName(QStringLiteral("lblAboutSubtitle"));
    m_aboutSubtitleLabel->setWordWrap(true);

    m_aboutPurposeLabel = new QLabel(identityCard);
    m_aboutPurposeLabel->setObjectName(QStringLiteral("cardDescription"));
    m_aboutPurposeLabel->setWordWrap(true);

    identityLayout->addWidget(m_aboutSubtitleLabel);
    identityLayout->addWidget(m_aboutPurposeLabel);
    mainLayout->addWidget(identityCard);

    QVBoxLayout* techLayout = nullptr;
    QFrame* techCard = createSectionCard(container, &techLayout, &m_aboutTechCard);

    auto* metaGrid = new QGridLayout();
    metaGrid->setContentsMargins(0, 4, 0, 0);
    metaGrid->setHorizontalSpacing(18);
    metaGrid->setVerticalSpacing(6);

    const char* valueObjectNames[5] = {
        "lblAboutAppName",
        "lblAboutVersion",
        "lblAboutCpp",
        "lblAboutQt",
        "lblAboutBuild"
    };

    for (int row = 0; row < 5; ++row) {
        auto* keyLbl = new QLabel(techCard);
        keyLbl->setObjectName(QStringLiteral("infoKeyLabel"));
        auto* valLbl = new QLabel(techCard);
        valLbl->setObjectName(QString::fromLatin1(valueObjectNames[row]));
        valLbl->setProperty("infoValue", true);
        valLbl->setLayoutDirection(Qt::LeftToRight);
        valLbl->setWordWrap(true);
        metaGrid->addWidget(keyLbl, row, 0);
        metaGrid->addWidget(valLbl, row, 1);
        m_aboutKeyLabels[static_cast<std::size_t>(row)] = keyLbl;
        m_aboutValLabels[static_cast<std::size_t>(row)] = valLbl;
    }
    metaGrid->setColumnMinimumWidth(1, 130);
    metaGrid->setColumnStretch(0, 0);
    metaGrid->setColumnStretch(1, 0);
    metaGrid->setColumnStretch(2, 1);

    techLayout->addLayout(metaGrid);
    mainLayout->addWidget(techCard);
    mainLayout->addStretch(1);
    return container;
}

void LearningPage::retranslateUi()
{
    if (m_tabs && m_tabs->count() >= 3) {
        m_tabs->setTabText(0, tr("Quick Start"));
        m_tabs->setTabText(1, tr("Algorithm Reference"));
        m_tabs->setTabText(2, tr("About"));
    }
    if (m_backButton) {
        m_backButton->setText(tr("Return to Dashboard"));
    }

    // Quick Start tab
    m_qsIntroCard.tag->setText(tr("WORKFLOW GUIDE"));
    m_qsIntroCard.title->setText(tr("Quick Start: Using GRAPHICS LAB"));
    m_qsIntroDesc->setText(tr(
        "Follow these six steps to configure inputs, execute algorithms, and inspect mathematical "
        "decisions alongside the live coordinate canvas."));

    m_qsStepsCard.tag->setText(tr("STEP-BY-STEP WORKFLOW"));
    m_qsStepsCard.title->setText(tr("Standard Laboratory Sequence"));

    m_qsSteps[0].title->setText(tr("1. Choose a Laboratory"));
    m_qsSteps[0].body->setText(tr(
        "Select a workspace from the sidebar or Dashboard: Rasterization Lab (scan-conversion for "
        "Line Drawing, Circle Drawing, and Ellipse Drawing), Transformations Lab (2D homogeneous "
        "polygon matrices and sequences), or Clipping Lab (Point Clipping, Line Clipping, "
        "Polygon Clipping, and Window-to-Viewport mapping)."));

    m_qsSteps[1].title->setText(tr("2. Select an Algorithm or Operation"));
    m_qsSteps[1].body->setText(tr(
        "Inside the workspace, choose the method or mode: Algorithm (DDA / Bresenham; Direct Cartesian, "
        "Polar, Incremental Polar, Midpoint, Bresenham; or Direct Cartesian, Parametric, Polar, Midpoint), "
        "Transformations Type (Translation, Scaling, Rotation, Reflection, Shearing) queued top-to-bottom, "
        "or Clipping Mode and Line Algorithm (Cohen-Sutherland / Liang-Barsky)."));

    m_qsSteps[2].title->setText(tr("3. Load an Example or Enter Custom Inputs"));
    m_qsSteps[2].body->setText(tr(
        "Use the Example (or Preset) selector to load ready-to-run coordinates, window bounds, or "
        "transformation queues into the editable controls. Selecting a preset does not run the "
        "algorithm automatically: you may edit any value before running, and manual edits switch "
        "the selector to Custom where supported."));

    m_qsSteps[3].title->setText(tr("4. Execute the Algorithm"));
    m_qsSteps[3].body->setText(tr(
        "Click Run Algorithm (Rasterization), Run Sequence (Transformations), or Run Clipping / "
        "Run Mapping (Clipping Lab) to generate a fresh trace, update the parameter summary, and "
        "populate the Canvas and calculation tables."));

    m_qsSteps[4].title->setText(tr("5. Inspect Execution Steps"));
    m_qsSteps[4].body->setText(tr(
        "Use the Canvas for visual geometry, the Step Calculation Table / Trace Steps table for tabular "
        "values, Current Step Details for mathematical explanations, and PlaybackBar (Restart, Previous, "
        "Play, Next, and Speed control). Clicking a calculation-table row jumps directly to that step; "
        "in Clipping Lab, trace tables also support keyboard Up/Down arrow navigation."));

    m_qsSteps[5].title->setText(tr("6. Understand the Result"));
    m_qsSteps[5].body->setText(tr(
        "Canvas overlays stay synchronized with the mathematical explanation panel so you can connect each "
        "decision parameter, matrix product, or clipping boundary to its visual effect. All displayed "
        "trace sequence positions use consistent one-based numbering (for example, Step 2 / 8)."));

    // Algorithm Reference tab
    m_refRasterCard.tag->setText(tr("MODULE 01 • RASTERIZATION"));
    m_refRasterCard.title->setText(tr("Line, Circle, and Ellipse Scan-Conversion"));

    m_refRasterRows[0].title->setText(tr("Line Drawing — DDA"));
    m_refRasterRows[0].body->setText(tr(
        "Samples points at equal increments along the dominant displacement axis (steps = max(|dx|, |dy|)), "
        "accumulating unrounded floating-point coordinates and rounding each position to a discrete pixel."));

    m_refRasterRows[1].title->setText(tr("Line Drawing — Bresenham"));
    m_refRasterRows[1].body->setText(tr(
        "Uses generalized all-octant integer decision arithmetic along the major axis to choose between "
        "keeping the minor coordinate fixed or stepping both axes without floating-point increments."));

    m_refRasterRows[2].title->setText(tr("Circle Drawing — Direct Cartesian & Polar"));
    m_refRasterRows[2].body->setText(tr(
        "Direct Cartesian solves y = sqrt(r^2 - x^2) over the first octant with 8-way symmetry; Polar "
        "evaluates (r*cos(θ), r*sin(θ)) at multiples of Step Angle around the full circle and shifts by (Xc, Yc)."));

    m_refRasterRows[3].title->setText(tr("Circle Drawing — Incremental Polar"));
    m_refRasterRows[3].body->setText(tr(
        "Starts at (r, 0) and advances around the circle by applying an unrounded fixed-angle rotation "
        "matrix recurrence before rounding local offsets and translating by center (Xc, Yc)."));

    m_refRasterRows[4].title->setText(tr("Circle Drawing — Midpoint vs. Bresenham"));
    m_refRasterRows[4].body->setText(tr(
        "Both test candidate pixels E and SE over the first octant (x <= y) using 8-way symmetry with duplicate "
        "removal. Midpoint initializes p0 = 1 - r from the midpoint test, whereas Bresenham uses a distinct "
        "squared-distance error formulation initialized at d0 = 3 - 2r."));

    m_refRasterRows[5].title->setText(tr("Ellipse Drawing — Direct Cartesian, Parametric & Polar"));
    m_refRasterRows[5].body->setText(tr(
        "Direct Cartesian solves y = ry*sqrt(1 - x^2/rx^2) over x = 0..rx; Parametric evaluates "
        "(rx*cos(θ), ry*sin(θ)) over 0°..90°; Polar evaluates angle-dependent radius r(θ) over 0°..90°. "
        "All three mirror first-quadrant points by 4-way symmetry."));

    m_refRasterRows[6].title->setText(tr("Ellipse Drawing — Midpoint"));
    m_refRasterRows[6].body->setText(tr(
        "Splits the first quadrant into Region 1 (stepping along X while 2*ry^2*x < 2*rx^2*y) and Region 2 "
        "(stepping along Y while y >= 0). When the slope derivative criterion crosses 2*ry^2*x >= 2*rx^2*y, "
        "the algorithm transitions to Region 2 decision parameter p2 and plots 4-way symmetric pixels."));

    m_refTransformCard.tag->setText(tr("MODULE 02 • TRANSFORMATIONS"));
    m_refTransformCard.title->setText(tr("Two-Dimensional Homogeneous Transformations"));

    m_refTransformRows[0].title->setText(tr("Homogeneous Coordinates & 3×3 Matrices"));
    m_refTransformRows[0].body->setText(tr(
        "2D vertices are represented as homogeneous column vectors v = [x, y, 1]^T so linear and affine "
        "operations share uniform 3×3 matrix multiplication (v' = M * v)."));

    m_refTransformRows[1].title->setText(tr("Core Operations"));
    m_refTransformRows[1].body->setText(tr(
        "Translation shifts vertices by (tx, ty); Scaling scales coordinates by (sx, sy) about the origin; "
        "Rotation rotates counter-clockwise about the origin; Arbitrary-Pivot Rotation translates the pivot "
        "to the origin, rotates, and translates back; Reflection mirrors across X-axis, Y-axis, Origin, or "
        "line y = x; Horizontal and Vertical Shearing skew coordinates by shx or shy."));

    m_refTransformRows[2].title->setText(tr("Composite Transformations"));
    m_refTransformRows[2].body->setText(tr(
        "Queued operations combine in order into M_total = Mn × ... × M2 × M1. The rightmost matrix (M1) "
        "acts first on the column vector v, demonstrating why matrix multiplication order matters."));

    m_refClippingCard.tag->setText(tr("MODULE 03 • CLIPPING & VIEWING"));
    m_refClippingCard.title->setText(tr("Clipping Algorithms and Coordinate Mapping"));

    m_refClippingRows[0].title->setText(tr("Point Clipping (Point-in-Window)"));
    m_refClippingRows[0].body->setText(tr(
        "Classifies a single point P(x, y) against inclusive rectangle bounds (xmin <= x <= xmax) ∧ "
        "(ymin <= y <= ymax) to accept or reject the point."));

    m_refClippingRows[1].title->setText(tr("Cohen–Sutherland Line Clipping"));
    m_refClippingRows[1].body->setText(tr(
        "Assigns 4-bit outcodes (Top, Bottom, Right, Left) to both endpoints for trivial accept, trivial "
        "reject, or iterative clipping where outside endpoints are replaced at window boundaries."));

    m_refClippingRows[2].title->setText(tr("Liang–Barsky Line Clipping"));
    m_refClippingRows[2].body->setText(tr(
        "Parameterizes P(t) = P1 + t*(P2 - P1) on [0, 1] and tightens entering (tEnter) and leaving (tLeave) "
        "bounds from the four linear constraints t*p <= q, distinguishing parallel and intersecting cases."));

    m_refClippingRows[3].title->setText(tr("Sutherland–Hodgman Polygon Clipping"));
    m_refClippingRows[3].body->setText(tr(
        "Clips a polygon sequentially against Left, Right, Bottom, and Top boundaries, classifying each edge "
        "transition (In->In, In->Out, Out->Out, Out->In) to emit the clipped output polygon."));

    m_refClippingRows[4].title->setText(tr("Window-to-Viewport Mapping"));
    m_refClippingRows[4].body->setText(tr(
        "A coordinate mapping operation (distinct from clipping) that transforms geometry from a World Window "
        "into a target Viewport using scale factors (sx, sy) and offsets (tx, ty) in a 3×3 matrix."));

    m_refFoundationsCard.tag->setText(tr("FOUNDATIONS"));
    m_refFoundationsCard.title->setText(tr("Core Mathematical Concepts"));

    m_refFoundationsRows[0].title->setText(tr("Cartesian Coordinate System & Pixel Discretization"));
    m_refFoundationsRows[0].body->setText(tr(
        "Algorithms operate in mathematical 2D Cartesian space (X right, Y up), while raster methods map "
        "continuous curves onto discrete integer pixel centers through rounding or integer decisions."));

    m_refFoundationsRows[1].title->setText(tr("Decision Parameters & Incremental Updates"));
    m_refFoundationsRows[1].body->setText(tr(
        "Integer decision variables replace repeated roots, trigonometry, or divisions by tracking sign tests "
        "and adding constant or linear step updates."));

    m_refFoundationsRows[2].title->setText(tr("Symmetry in Raster Drawing"));
    m_refFoundationsRows[2].body->setText(tr(
        "8-way circle symmetry and 4-way ellipse symmetry compute only one octant or quadrant and mirror pixels "
        "around the shape center while removing duplicate axis and diagonal points."));

    m_refFoundationsRows[3].title->setText(tr("Homogeneous Matrices, Composition & Windows/Viewports"));
    m_refFoundationsRows[3].body->setText(tr(
        "3×3 matrices unify affine transforms via M_total = Mn × ... × M2 × M1 and describe the linear "
        "scaling and translation mapping a World Window into a Viewport rectangle."));

    m_refFoundationsRows[4].title->setText(tr("Parametric Lines & Trace-Based Execution"));
    m_refFoundationsRows[4].body->setText(tr(
        "Parametric representation P(t) = P1 + t*(P2 - P1) underlies line clipping constraints, while trace "
        "objects record every step so Canvas, tables, and PlaybackBar remain synchronized."));

    // About tab
    m_aboutIdentityCard.tag->setText(tr("APPLICATION IDENTITY"));
    m_aboutIdentityCard.title->setText(tr("GRAPHICS LAB"));
    m_aboutSubtitleLabel->setText(tr("Interactive Computer Graphics Laboratory"));
    m_aboutPurposeLabel->setText(tr(
        "GRAPHICS LAB is an educational desktop application for visualizing, stepping through, and "
        "analyzing fundamental 2D computer graphics algorithms, geometric transformations, and "
        "clipping/viewing pipelines with live mathematical traces."));

    m_aboutTechCard.tag->setText(tr("BUILD & TECHNICAL DETAILS"));
    m_aboutTechCard.title->setText(tr("Application & Technology Summary"));

    const QString appVersion = QCoreApplication::applicationVersion().isEmpty()
        ? QStringLiteral("0.1.0")
        : QCoreApplication::applicationVersion();

    m_aboutKeyLabels[0]->setText(tr("Application:"));
    m_aboutValLabels[0]->setText(tr("GRAPHICS LAB"));

    m_aboutKeyLabels[1]->setText(tr("Version:"));
    m_aboutValLabels[1]->setText(appVersion);

    m_aboutKeyLabels[2]->setText(tr("Language Standard:"));
    m_aboutValLabels[2]->setText(tr("C++17"));

    m_aboutKeyLabels[3]->setText(tr("UI Framework:"));
    m_aboutValLabels[3]->setText(tr("Qt 6 Widgets"));

    m_aboutKeyLabels[4]->setText(tr("Build System:"));
    m_aboutValLabels[4]->setText(tr("CMake"));
}
