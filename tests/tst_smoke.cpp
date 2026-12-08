#include "app/Localization.h"
#include "app/MainWindow.h"
#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"
#include "core/raster/CircleAlgorithms.h"
#include "core/raster/EllipseAlgorithms.h"
#include "core/raster/LineAlgorithms.h"
#include "core/transform/TransformationAlgorithms.h"
#include "core/clipping/ClippingAlgorithms.h"
#include "ui/CanvasWidget.h"
#include "ui/PlaybackBar.h"
#include "ui/workspaces/CircleDrawingWorkspace.h"
#include "ui/workspaces/ClippingWorkspace.h"
#include "ui/workspaces/EllipseDrawingWorkspace.h"
#include "ui/workspaces/LearningPage.h"
#include "ui/workspaces/LineDrawingWorkspace.h"
#include "ui/workspaces/TransformWorkspace.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <utility>
#include <vector>

namespace {

void verifyLineProperties(const LineTrace& trace, const Point2i& start, const Point2i& end)
{
    const int dx = std::abs(end.x - start.x);
    const int dy = std::abs(end.y - start.y);
    const int expectedCount = std::max(dx, dy) + 1;

    QVERIFY(trace.isValid());
    QCOMPARE(trace.stepCount(), expectedCount);
    QCOMPARE(trace.steps.front().pixel, start);
    QCOMPARE(trace.steps.back().pixel, end);

    std::set<std::pair<int, int>> uniquePixels;
    for (int i = 0; i < trace.stepCount(); ++i) {
        const Point2i& p = trace.steps[static_cast<std::size_t>(i)].pixel;
        QVERIFY(uniquePixels.insert({p.x, p.y}).second);

        if (i > 0) {
            const Point2i& prev = trace.steps[static_cast<std::size_t>(i - 1)].pixel;
            const int stepDx = std::abs(p.x - prev.x);
            const int stepDy = std::abs(p.y - prev.y);
            QCOMPARE(std::max(stepDx, stepDy), 1);
        }
    }
}

} // namespace

class SmokeTest : public QObject {
    Q_OBJECT

private slots:
    // WP-1 shell & navigation
    void windowLaunchesWithDashboard();
    void sidebarNavigationSwitchesAllPages();
    void dashboardCardsNavigateToLabs();
    void windowResizeAndRtlSupport();

    // WP-2 Canvas, Playback & Core infrastructure
    void geometryAndTraceModel();
    void playbackBarControlsAndTimer();
    void canvasWidgetCoordinatesAndRendering();

    // WP-3 Line algorithms & workspace integration
    void ddaLineAlgorithm();
    void bresenhamLineAlgorithm();
    void lineGeneralProperties();
    void lineWorkspaceIntegration();

    // WP-4 Circle algorithms & workspace integration
    void circleSymmetry();
    void circleDirectCartesian();
    void circlePolar();
    void circleIncrementalPolar();
    void circlePolarEdgeCases();
    void circleMidpoint();
    void circleBresenham();
    void circleWorkspaceIntegration();

    // WP-5 Ellipse algorithms & workspace integration
    void ellipseSymmetryAndDegenerate();
    void ellipseDirectCartesian();
    void ellipseParametric();
    void ellipsePolar();
    void ellipseMidpoint();
    void ellipseWorkspaceIntegration();

    // WP-6 2D Transformations & workspace integration
    void transformMatricesAndPrimitives();
    void transformCompositionAndTrace();
    void transformWorkspaceIntegration();

    // WP-7 Clipping & Viewing
    void pointClippingCases();
    void cohenSutherlandLineClipping();
    void liangBarskyLineClippingAndParity();
    void sutherlandHodgmanPolygonClipping();
    void windowToViewportMapping();
    void clippingWorkspaceIntegration();

    // WP-8.3 P0 Example selectors and presets
    void examplePresetsIntegration();

    // WP-8.4 Explanations, formulas, and one-based step numbering
    void explanationsAndStepNumbering();
    void clippingTableSelectionSync();

    // WP-8.5 Learning & Analysis educational reference page
    void learningAnalysisPageIntegration();

    // WP-8.6.2 Bilingual infrastructure, persistence, and state-preserving retranslation
    void localizationStartupAndPersistence();
    void localizationRuntimeSwitchingAndRealTranslation();
    void localizationStatePreservationAndDirections();

    // WP-8.6.3 Complete Persian catalog, bidi/LTR fixes, and RTL layout verification
    void localizationTranslationCompletenessAndBidi();
};

void SmokeTest::windowLaunchesWithDashboard()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QVERIFY(window.isVisible());
    QCOMPARE(window.currentPage(), MainWindow::PageId::Dashboard);

    auto* stacked = window.findChild<QStackedWidget*>(QStringLiteral("mainStackedWidget"));
    QVERIFY(stacked != nullptr);
    QCOMPARE(stacked->count(), 5);
    QCOMPARE(stacked->currentIndex(), 0);

    auto* headerTitle = window.findChild<QLabel*>(QStringLiteral("headerTitle"));
    QVERIFY(headerTitle != nullptr);
    QCOMPARE(headerTitle->text(), QStringLiteral("Dashboard"));
}

void SmokeTest::sidebarNavigationSwitchesAllPages()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    struct NavCase {
        const char* buttonName;
        MainWindow::PageId expectedPage;
        const char* expectedHeader;
    };

    const NavCase cases[] = {
        {"navBtnRasterization", MainWindow::PageId::Rasterization, "Rasterization Lab"},
        {"navBtnTransformations", MainWindow::PageId::Transformations, "Transformations Lab"},
        {"navBtnClipping", MainWindow::PageId::Clipping, "Clipping Lab"},
        {"navBtnLearningAnalysis", MainWindow::PageId::LearningAnalysis, "Learning & Analysis"},
        {"navBtnDashboard", MainWindow::PageId::Dashboard, "Dashboard"},
    };

    auto* headerTitle = window.findChild<QLabel*>(QStringLiteral("headerTitle"));
    QVERIFY(headerTitle != nullptr);

    for (const auto& c : cases) {
        auto* btn = window.findChild<QPushButton*>(QString::fromLatin1(c.buttonName));
        QVERIFY2(btn != nullptr, c.buttonName);
        QTest::mouseClick(btn, Qt::LeftButton);
        QCOMPARE(window.currentPage(), c.expectedPage);
        QCOMPARE(headerTitle->text(), QString::fromLatin1(c.expectedHeader));
        QVERIFY(btn->isChecked());
    }
}

void SmokeTest::dashboardCardsNavigateToLabs()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* rasterBtn = window.findChild<QPushButton*>(QStringLiteral("cardBtnRasterization"));
    auto* transformBtn = window.findChild<QPushButton*>(QStringLiteral("cardBtnTransformations"));
    auto* clippingBtn = window.findChild<QPushButton*>(QStringLiteral("cardBtnClipping"));
    auto* dashNav = window.findChild<QPushButton*>(QStringLiteral("navBtnDashboard"));
    QVERIFY(rasterBtn && transformBtn && clippingBtn && dashNav);

    QTest::mouseClick(rasterBtn, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Rasterization);

    QTest::mouseClick(dashNav, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Dashboard);

    QTest::mouseClick(transformBtn, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Transformations);

    QTest::mouseClick(dashNav, Qt::LeftButton);
    QTest::mouseClick(clippingBtn, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Clipping);

    auto* learningNav = window.findChild<QPushButton*>(QStringLiteral("navBtnLearningAnalysis"));
    QVERIFY(learningNav != nullptr);
    QTest::mouseClick(learningNav, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::LearningAnalysis);

    auto* stacked = window.findChild<QStackedWidget*>(QStringLiteral("mainStackedWidget"));
    QVERIFY(stacked != nullptr);
    auto* currentWidget = stacked->currentWidget();
    QVERIFY(currentWidget != nullptr);
    auto* backBtn = currentWidget->findChild<QPushButton*>(QStringLiteral("secondaryActionButton"));
    QVERIFY(backBtn != nullptr);
    QTest::mouseClick(backBtn, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Dashboard);
}

void SmokeTest::windowResizeAndRtlSupport()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    window.resize(920, 600);
    QApplication::processEvents();
    QVERIFY(window.width() >= 900);
    QVERIFY(window.height() >= 580);

    window.setLayoutDirection(Qt::RightToLeft);
    QApplication::processEvents();
    QVERIFY(window.isRightToLeft());

    window.setLayoutDirection(Qt::LeftToRight);
    QApplication::processEvents();
    QVERIFY(!window.isRightToLeft());
}

void SmokeTest::geometryAndTraceModel()
{
    Point2i piDefault;
    QCOMPARE(piDefault.x, 0);
    QCOMPARE(piDefault.y, 0);

    Point2i pi{3, -5};
    QCOMPARE(pi.x, 3);
    QCOMPARE(pi.y, -5);
    QVERIFY(pi == (Point2i{3, -5}));
    QVERIFY(pi != piDefault);

    Point2d pd{1.5, -2.25};
    QCOMPARE(pd.x, 1.5);
    QCOMPARE(pd.y, -2.25);
    QVERIFY(pd == (Point2d{1.5, -2.25}));

    Rect2d validRect{-10.0, -10.0, 10.0, 10.0};
    QVERIFY(validRect.isValid());
    QCOMPARE(validRect.width(), 20.0);
    QCOMPARE(validRect.height(), 20.0);
    QVERIFY(validRect.contains(Point2d{0.0, 0.0}));
    QVERIFY(!validRect.contains(Point2d{11.0, 0.0}));

    Rect2d invalidRect{5.0, 0.0, 5.0, 10.0};
    QVERIFY(!invalidRect.isValid());

    RasterizationTrace emptyTrace;
    QVERIFY(emptyTrace.isEmpty());
    QVERIFY(!emptyTrace.isValid());
    QCOMPARE(emptyTrace.stepCount(), 0);
    QVERIFY(emptyTrace.stepAt(0) == nullptr);

    RasterizationTrace trace;
    RasterizationStep s0;
    s0.stepIndex = 0;
    s0.plottedPixels = {{0, 5}, {0, -5}, {5, 0}, {-5, 0}};
    s0.activePixel = Point2i{0, 5};
    trace.steps.push_back(s0);

    QVERIFY(!trace.isEmpty());
    QVERIFY(trace.isValid());
    QCOMPARE(trace.stepCount(), 1);
    QCOMPARE(static_cast<int>(trace.stepAt(0)->plottedPixels.size()), 4);
}

void SmokeTest::playbackBarControlsAndTimer()
{
    PlaybackBar bar;

    auto* btnRestart = bar.findChild<QPushButton*>(QStringLiteral("btnRestart"));
    auto* btnPrev = bar.findChild<QPushButton*>(QStringLiteral("btnPrevious"));
    auto* btnPlayPause = bar.findChild<QPushButton*>(QStringLiteral("btnPlayPause"));
    auto* btnNext = bar.findChild<QPushButton*>(QStringLiteral("btnNext"));
    auto* comboSpeed = bar.findChild<QComboBox*>(QStringLiteral("comboSpeed"));
    QVERIFY(btnRestart && btnPrev && btnPlayPause && btnNext && comboSpeed);

    QCOMPARE(bar.stepCount(), 0);
    QCOMPARE(bar.currentStep(), -1);
    QVERIFY(!btnRestart->isEnabled());
    QVERIFY(!btnPrev->isEnabled());
    QVERIFY(!btnPlayPause->isEnabled());
    QVERIFY(!btnNext->isEnabled());

    bar.setStepCount(1);
    QCOMPARE(bar.currentStep(), 0);
    QVERIFY(!btnRestart->isEnabled());
    QVERIFY(!btnPrev->isEnabled());
    QVERIFY(!btnPlayPause->isEnabled());
    QVERIFY(!btnNext->isEnabled());

    bar.setStepCount(4);
    QCOMPARE(bar.currentStep(), 0);
    QTest::mouseClick(btnPrev, Qt::LeftButton);
    QCOMPARE(bar.currentStep(), 0);

    QTest::mouseClick(btnNext, Qt::LeftButton);
    QCOMPARE(bar.currentStep(), 1);
    QTest::mouseClick(btnNext, Qt::LeftButton);
    QTest::mouseClick(btnNext, Qt::LeftButton);
    QCOMPARE(bar.currentStep(), 3);
    bar.nextStep();
    QCOMPARE(bar.currentStep(), 3);

    QTest::mouseClick(btnPrev, Qt::LeftButton);
    QCOMPARE(bar.currentStep(), 2);
    QTest::mouseClick(btnRestart, Qt::LeftButton);
    QCOMPARE(bar.currentStep(), 0);
    QVERIFY(!bar.isPlaying());

    QCOMPARE(bar.intervalMs(), 800);
    comboSpeed->setCurrentIndex(1);
    QCOMPARE(bar.intervalMs(), 400);
    comboSpeed->setCurrentIndex(2);
    QCOMPARE(bar.intervalMs(), 200);

    QTest::mouseClick(btnPlayPause, Qt::LeftButton);
    QVERIFY(bar.isPlaying());
    QTest::mouseClick(btnNext, Qt::LeftButton);
    QVERIFY(!bar.isPlaying());
    QCOMPARE(bar.currentStep(), 1);

    bar.setStepCount(3);
    comboSpeed->setCurrentIndex(2);
    QSignalSpy stepSpy(&bar, &PlaybackBar::stepChanged);
    bar.play();
    QVERIFY(bar.isPlaying());
    QTRY_VERIFY_WITH_TIMEOUT(!bar.isPlaying(), 2000);
    QCOMPARE(bar.currentStep(), 2);
    QVERIFY(stepSpy.count() >= 2);
}

void SmokeTest::canvasWidgetCoordinatesAndRendering()
{
    CanvasWidget canvas;
    canvas.resize(620, 420);
    canvas.show();
    QVERIFY(QTest::qWaitForWindowExposed(&canvas));

    const QPointF origin = canvas.worldToScreen(Point2d{0.0, 0.0});
    const QPointF right = canvas.worldToScreen(Point2d{1.0, 0.0});
    const QPointF up = canvas.worldToScreen(Point2d{0.0, 1.0});
    QVERIFY(right.x() > origin.x());
    QVERIFY(up.y() < origin.y());

    const double dx = right.x() - origin.x();
    const double dy = origin.y() - up.y();
    QVERIFY(std::abs(dx - dy) < 1e-6);
    QVERIFY(std::abs(dx - canvas.cellSize()) < 1e-6);

    canvas.setPlottedPixels({{0, 0}, {1, 1}, {2, 2}});
    canvas.setCurrentPixel(Point2i{2, 2});
    canvas.setReferenceLine(Point2d{0.0, 0.0}, Point2d{2.0, 2.0});
    QVERIFY(!canvas.grab().isNull());

    canvas.setCurrentPixels({{1, 2}, {-1, 2}, {2, 1}, {-2, 1}});
    QCOMPARE(static_cast<int>(canvas.currentPixels().size()), 4);
    canvas.setReferenceCircle(Point2d{0.0, 0.0}, 2.0);
    QVERIFY(canvas.hasReferenceCircle());
    canvas.setReferenceEllipse(Point2d{0.0, 0.0}, 6.0, 4.0);
    QVERIFY(canvas.hasReferenceEllipse());
    canvas.setOriginalPolygon({{1.0, 1.0}, {4.0, 1.0}, {2.0, 3.0}});
    canvas.setTransformedPolygon({{3.0, 4.0}, {6.0, 4.0}, {4.0, 6.0}});
    QCOMPARE(static_cast<int>(canvas.originalPolygon().size()), 3);
    QCOMPARE(static_cast<int>(canvas.transformedPolygon().size()), 3);
    QVERIFY(!canvas.grab().isNull());
    canvas.clearPolygons();
    QVERIFY(canvas.originalPolygon().empty());
    QVERIFY(canvas.transformedPolygon().empty());

    canvas.clearCurrentPixels();
    QVERIFY(canvas.currentPixels().empty());
    QCOMPARE(static_cast<int>(canvas.plottedPixels().size()), 3);

    canvas.resize(400, 620);
    QApplication::processEvents();
    const QPointF o2 = canvas.worldToScreen(Point2d{0.0, 0.0});
    const QPointF r2 = canvas.worldToScreen(Point2d{1.0, 0.0});
    const QPointF u2 = canvas.worldToScreen(Point2d{0.0, 1.0});
    QVERIFY(std::abs((r2.x() - o2.x()) - (o2.y() - u2.y())) < 1e-6);
    QVERIFY(!canvas.grab().isNull());

    canvas.clearCurrentPixel();
    canvas.clearReferenceGeometry();
    canvas.clearPlottedPixels();
    QVERIFY(!canvas.currentPixel().has_value());
    QVERIFY(!canvas.hasReferenceLine());
    QVERIFY(canvas.plottedPixels().empty());
}

void SmokeTest::ddaLineAlgorithm()
{
    // 1. Primary lecture example: (2,1) -> (9,5)
    const LineTrace lecture = generateDdaLine({2, 1}, {9, 5});
    QCOMPARE(lecture.algorithm, LineAlgorithm::DDA);
    QCOMPARE(lecture.dx, 7);
    QCOMPARE(lecture.dy, 4);
    QCOMPARE(lecture.totalSteps, 7);
    QVERIFY(std::abs(lecture.xIncrement - 1.0) < 1e-9);
    QVERIFY(std::abs(lecture.yIncrement - (4.0 / 7.0)) < 1e-9);

    const std::vector<Point2i> expectedLecturePixels = {
        {2, 1}, {3, 2}, {4, 2}, {5, 3}, {6, 3}, {7, 4}, {8, 4}, {9, 5}
    };
    const double expectedY[] = {1.000, 1.571, 2.143, 2.714, 3.286, 3.857, 4.429, 5.000};
    QCOMPARE(lecture.stepCount(), static_cast<int>(expectedLecturePixels.size()));
    for (int i = 0; i < lecture.stepCount(); ++i) {
        const LineStep& s = lecture.steps[static_cast<std::size_t>(i)];
        QCOMPARE(s.stepIndex, i);
        QCOMPARE(s.pixel, expectedLecturePixels[static_cast<std::size_t>(i)]);
        QVERIFY(s.calculatedX.has_value());
        QVERIFY(s.calculatedY.has_value());
        QCOMPARE(QString::number(*s.calculatedX, 'f', 3),
                 QString::number(2.0 + i, 'f', 3));
        QCOMPARE(QString::number(*s.calculatedY, 'f', 3),
                 QString::number(expectedY[i], 'f', 3));
        QCOMPARE(s.movement, i == 0 ? LineMove::Start : LineMove::DDAIncrement);
        QVERIFY(!s.decisionParameter.has_value());
    }

    // 2. Second course exercise example: (1,2) -> (6,4)
    const LineTrace ex2 = generateDdaLine({1, 2}, {6, 4});
    const std::vector<Point2i> expectedEx2Pixels = {
        {1, 2}, {2, 2}, {3, 3}, {4, 3}, {5, 4}, {6, 4}
    };
    QCOMPARE(ex2.stepCount(), static_cast<int>(expectedEx2Pixels.size()));
    for (int i = 0; i < ex2.stepCount(); ++i) {
        QCOMPARE(ex2.steps[static_cast<std::size_t>(i)].pixel,
                 expectedEx2Pixels[static_cast<std::size_t>(i)]);
    }

    // 3. Horizontal, vertical, negative slope, steep positive slope, right-to-left, identical
    verifyLineProperties(generateDdaLine({-3, 4}, {5, 4}), {-3, 4}, {5, 4});
    verifyLineProperties(generateDdaLine({2, -4}, {2, 5}), {2, -4}, {2, 5});
    verifyLineProperties(generateDdaLine({-2, 6}, {5, -1}), {-2, 6}, {5, -1});
    verifyLineProperties(generateDdaLine({1, 1}, {3, 8}), {1, 1}, {3, 8});
    verifyLineProperties(generateDdaLine({9, 5}, {2, 1}), {9, 5}, {2, 1});

    const LineTrace single = generateDdaLine({-4, 7}, {-4, 7});
    QCOMPARE(single.stepCount(), 1);
    QCOMPARE(single.totalSteps, 0);
    QCOMPARE(single.steps[0].pixel, (Point2i{-4, 7}));
    QCOMPARE(single.steps[0].movement, LineMove::Start);
}

void SmokeTest::bresenhamLineAlgorithm()
{
    // 1. Primary lecture example: (2,1) -> (9,5)
    const LineTrace lecture = generateBresenhamLine({2, 1}, {9, 5});
    QCOMPARE(lecture.algorithm, LineAlgorithm::Bresenham);
    QCOMPARE(lecture.initialDecisionParameter, static_cast<std::int64_t>(1));

    const std::vector<Point2i> expectedPixels = {
        {2, 1}, {3, 2}, {4, 2}, {5, 3}, {6, 3}, {7, 4}, {8, 4}, {9, 5}
    };
    const std::int64_t expectedP[] = {1, -5, 3, -3, 5, -1, 7, 1};
    const LineMove expectedMoves[] = {
        LineMove::Start,
        LineMove::NorthEast,
        LineMove::East,
        LineMove::NorthEast,
        LineMove::East,
        LineMove::NorthEast,
        LineMove::East,
        LineMove::NorthEast
    };

    QCOMPARE(lecture.stepCount(), 8);
    for (int i = 0; i < lecture.stepCount(); ++i) {
        const LineStep& s = lecture.steps[static_cast<std::size_t>(i)];
        QCOMPARE(s.stepIndex, i);
        QCOMPARE(s.pixel, expectedPixels[static_cast<std::size_t>(i)]);
        QVERIFY(s.decisionParameter.has_value());
        QCOMPARE(*s.decisionParameter, expectedP[i]);
        QCOMPARE(s.movement, expectedMoves[i]);
        QVERIFY(!s.calculatedX.has_value());
        QVERIFY(!s.calculatedY.has_value());
        if (i == 0) {
            QVERIFY(!s.decisionParameterBeforeMove.has_value());
        } else {
            QVERIFY(s.decisionParameterBeforeMove.has_value());
            QCOMPARE(*s.decisionParameterBeforeMove, expectedP[i - 1]);
        }
    }

    // 2. All eight octants
    const std::pair<Point2i, Point2i> octants[] = {
        {{0, 0}, {7, 3}},   // Octant 1: +X major, +Y
        {{0, 0}, {3, 7}},   // Octant 2: +Y major, +X
        {{0, 0}, {-3, 7}},  // Octant 3: +Y major, -X
        {{0, 0}, {-7, 3}},  // Octant 4: -X major, +Y
        {{0, 0}, {-7, -3}}, // Octant 5: -X major, -Y
        {{0, 0}, {-3, -7}}, // Octant 6: -Y major, -X
        {{0, 0}, {3, -7}},  // Octant 7: -Y major, +X
        {{0, 0}, {7, -3}},  // Octant 8: +X major, -Y
    };
    for (const auto& seg : octants) {
        verifyLineProperties(generateBresenhamLine(seg.first, seg.second), seg.first, seg.second);
    }

    // 3. Horizontal, vertical, negative slope, right-to-left, identical endpoints
    verifyLineProperties(generateBresenhamLine({-5, 2}, {4, 2}), {-5, 2}, {4, 2});
    verifyLineProperties(generateBresenhamLine({4, 2}, {-5, 2}), {4, 2}, {-5, 2});
    verifyLineProperties(generateBresenhamLine({-1, -6}, {-1, 4}), {-1, -6}, {-1, 4});
    verifyLineProperties(generateBresenhamLine({-1, 4}, {-1, -6}), {-1, 4}, {-1, -6});
    verifyLineProperties(generateBresenhamLine({9, 5}, {2, 1}), {9, 5}, {2, 1});

    const LineTrace single = generateBresenhamLine({5, -3}, {5, -3});
    QCOMPARE(single.stepCount(), 1);
    QCOMPARE(single.steps[0].pixel, (Point2i{5, -3}));
    QCOMPARE(single.steps[0].movement, LineMove::Start);
    QVERIFY(!single.steps[0].decisionParameterBeforeMove.has_value());
}

void SmokeTest::lineGeneralProperties()
{
    const std::pair<Point2i, Point2i> cases[] = {
        {{0, 0}, {10, 0}},
        {{0, 0}, {0, -10}},
        {{-8, -4}, {6, 5}},
        {{6, 5}, {-8, -4}},
        {{-5, 9}, {3, -6}},
        {{3, -6}, {-5, 9}},
        {{1, 2}, {6, 4}},
        {{2, 1}, {9, 5}},
    };

    for (const auto& c : cases) {
        verifyLineProperties(generateDdaLine(c.first, c.second), c.first, c.second);
        verifyLineProperties(generateBresenhamLine(c.first, c.second), c.first, c.second);
    }
}

void SmokeTest::lineWorkspaceIntegration()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* navRaster = window.findChild<QPushButton*>(QStringLiteral("navBtnRasterization"));
    QVERIFY(navRaster != nullptr);
    QTest::mouseClick(navRaster, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Rasterization);

    auto* workspace = window.findChild<LineDrawingWorkspace*>(QStringLiteral("lineDrawingWorkspace"));
    QVERIFY(workspace != nullptr);

    auto* algoCombo = workspace->findChild<QComboBox*>(QStringLiteral("comboAlgorithm"));
    auto* x0Spin = workspace->findChild<QSpinBox*>(QStringLiteral("spinX0"));
    auto* y0Spin = workspace->findChild<QSpinBox*>(QStringLiteral("spinY0"));
    auto* x1Spin = workspace->findChild<QSpinBox*>(QStringLiteral("spinX1"));
    auto* y1Spin = workspace->findChild<QSpinBox*>(QStringLiteral("spinY1"));
    auto* runBtn = workspace->findChild<QPushButton*>(QStringLiteral("btnRunAlgorithm"));
    QVERIFY(algoCombo && x0Spin && y0Spin && x1Spin && y1Spin && runBtn);

    CanvasWidget* canvas = workspace->canvas();
    PlaybackBar* playback = workspace->playbackBar();
    QTableWidget* table = workspace->stepTable();
    QVERIFY(canvas && playback && table);

    // Default initial state: DDA (2,1) -> (9,5)
    QCOMPARE(workspace->selectedAlgorithm(), LineAlgorithm::DDA);
    QVERIFY(workspace->hasValidTrace());
    QCOMPARE(x0Spin->value(), 2);
    QCOMPARE(y0Spin->value(), 1);
    QCOMPARE(x1Spin->value(), 9);
    QCOMPARE(y1Spin->value(), 5);
    QCOMPARE(table->rowCount(), 8);
    QCOMPARE(table->columnCount(), 6);
    QCOMPARE(playback->currentStep(), 0);
    QCOMPARE(table->currentRow(), 0);
    QVERIFY(canvas->hasReferenceLine());
    QCOMPARE(canvas->currentPixel().value(), (Point2i{2, 1}));

    // Switch to Bresenham -> invalidates until Run -> Run generates Bresenham trace
    algoCombo->setCurrentIndex(1);
    QVERIFY(!workspace->hasValidTrace());
    QCOMPARE(table->rowCount(), 0);
    QCOMPARE(playback->stepCount(), 0);

    QTest::mouseClick(runBtn, Qt::LeftButton);
    QVERIFY(workspace->hasValidTrace());
    QCOMPARE(workspace->currentTrace().algorithm, LineAlgorithm::Bresenham);
    QCOMPARE(table->rowCount(), 8);
    QCOMPARE(table->item(1, 4)->text(), QStringLiteral("-5"));
    QCOMPARE(table->item(1, 5)->text(), QStringLiteral("NE"));

    // Table selection synchronizes Canvas and Playback
    table->selectRow(4);
    QApplication::processEvents();
    QCOMPARE(playback->currentStep(), 4);
    QCOMPARE(static_cast<int>(canvas->plottedPixels().size()), 5);
    QCOMPARE(canvas->currentPixel().value(), (Point2i{6, 3}));

    // Playback Next/Previous/Play/Pause/Restart synchronization
    auto* btnNext = playback->findChild<QPushButton*>(QStringLiteral("btnNext"));
    auto* btnPrev = playback->findChild<QPushButton*>(QStringLiteral("btnPrevious"));
    auto* btnPlayPause = playback->findChild<QPushButton*>(QStringLiteral("btnPlayPause"));
    auto* btnRestart = playback->findChild<QPushButton*>(QStringLiteral("btnRestart"));
    QVERIFY(btnNext && btnPrev && btnPlayPause && btnRestart);

    QTest::mouseClick(btnNext, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 5);
    QCOMPARE(table->currentRow(), 5);
    QCOMPARE(canvas->currentPixel().value(), (Point2i{7, 4}));

    QTest::mouseClick(btnPrev, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 4);
    QCOMPARE(table->currentRow(), 4);

    QTest::mouseClick(btnPlayPause, Qt::LeftButton);
    QVERIFY(playback->isPlaying());
    QTest::mouseClick(btnPlayPause, Qt::LeftButton);
    QVERIFY(!playback->isPlaying());

    QTest::mouseClick(btnRestart, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 0);
    QCOMPARE(table->currentRow(), 0);
    QCOMPARE(canvas->currentPixel().value(), (Point2i{2, 1}));

    // Changing input invalidates old trace, Run replaces with new trace
    x0Spin->setValue(-3);
    y0Spin->setValue(4);
    x1Spin->setValue(2);
    y1Spin->setValue(-1);
    QVERIFY(!workspace->hasValidTrace());
    QCOMPARE(table->rowCount(), 0);

    QTest::mouseClick(runBtn, Qt::LeftButton);
    QVERIFY(workspace->hasValidTrace());
    QCOMPARE(table->rowCount(), 6);
    QCOMPARE(workspace->currentTrace().steps.front().pixel, (Point2i{-3, 4}));
    QCOMPARE(workspace->currentTrace().steps.back().pixel, (Point2i{2, -1}));
    QVERIFY(canvas->hasReferenceLine());
}

void SmokeTest::circleSymmetry()
{
    const std::vector<Point2i> originPts = generateSymmetricCirclePoints({2, 5}, {0, 0});
    const std::vector<Point2i> expectedOrigin = {
        {2, 5}, {5, 2}, {-2, 5}, {-5, 2}, {2, -5}, {5, -2}, {-2, -5}, {-5, -2}
    };
    QCOMPARE(originPts, expectedOrigin);

    const std::vector<Point2i> translated = generateSymmetricCirclePoints({2, 5}, {3, -2});
    const std::vector<Point2i> expectedTranslated = {
        {5, 3}, {8, 0}, {1, 3}, {-2, 0}, {5, -7}, {8, -4}, {1, -7}, {-2, -4}
    };
    QCOMPARE(translated, expectedTranslated);

    // Axis and diagonal duplicates removed
    const std::vector<Point2i> axisPts = generateSymmetricCirclePoints({0, 5}, {0, 0});
    QCOMPARE(static_cast<int>(axisPts.size()), 4);

    const std::vector<Point2i> diagPts = generateSymmetricCirclePoints({4, 4}, {0, 0});
    QCOMPARE(static_cast<int>(diagPts.size()), 4);
}

void SmokeTest::circleDirectCartesian()
{
    const CircleTrace trace = generateDirectCartesianCircle({0, 0}, 5);
    QCOMPARE(trace.algorithm, CircleAlgorithm::DirectCartesian);
    QCOMPARE(trace.stepCount(), 6);

    const int expectedRoundedY[] = {5, 5, 5, 4, 3, 0};
    const double expectedCalcY[] = {5.000, 4.899, 4.583, 4.000, 3.000, 0.000};
    std::set<std::pair<int, int>> cumulativeUnique;

    for (int i = 0; i < trace.stepCount(); ++i) {
        const CircleStep& s = trace.steps[static_cast<std::size_t>(i)];
        QCOMPARE(s.localPoint.x, i);
        QCOMPARE(s.localPoint.y, expectedRoundedY[i]);
        QVERIFY(s.calculatedY.has_value());
        QCOMPARE(QString::number(*s.calculatedY, 'f', 3),
                 QString::number(expectedCalcY[i], 'f', 3));
        QVERIFY(!s.activePixels.empty());
        for (const Point2i& p : s.plottedPixels) {
            QVERIFY(cumulativeUnique.insert({p.x, p.y}).second);
        }
    }

    const CircleTrace translated = generateDirectCartesianCircle({3, -2}, 5);
    QCOMPARE(translated.center, (Point2i{3, -2}));
    QVERIFY(std::find(translated.steps[0].activePixels.begin(),
                      translated.steps[0].activePixels.end(),
                      Point2i{3, 3}) != translated.steps[0].activePixels.end());
}

void SmokeTest::circlePolar()
{
    const CircleTrace cardinal = generatePolarCircle({0, 0}, 5, 90.0);
    QCOMPARE(cardinal.algorithm, CircleAlgorithm::Polar);
    QCOMPARE(cardinal.stepCount(), 4);
    QCOMPARE(cardinal.steps[0].activePixels.front(), (Point2i{5, 0}));
    QCOMPARE(cardinal.steps[1].activePixels.front(), (Point2i{0, 5}));
    QCOMPARE(cardinal.steps[2].activePixels.front(), (Point2i{-5, 0}));
    QCOMPARE(cardinal.steps[3].activePixels.front(), (Point2i{0, -5}));

    // 30-degree std::lround consistency check for r=5
    const CircleTrace deg30 = generatePolarCircle({0, 0}, 5, 30.0);
    QCOMPARE(deg30.stepCount(), 12);
    QCOMPARE(deg30.steps[1].localPoint.x,
             static_cast<int>(std::lround(*deg30.steps[1].calculatedX)));
    QCOMPARE(deg30.steps[1].localPoint.y,
             static_cast<int>(std::lround(*deg30.steps[1].calculatedY)));

    // Dense sampling deduplicates repeated pixels from plottedPixels
    const CircleTrace dense = generatePolarCircle({0, 0}, 5, 5.0);
    QCOMPARE(dense.stepCount(), 72);
    std::set<std::pair<int, int>> seen;
    int totalPlotted = 0;
    for (const CircleStep& s : dense.steps) {
        totalPlotted += static_cast<int>(s.plottedPixels.size());
        for (const Point2i& p : s.plottedPixels) {
            QVERIFY(seen.insert({p.x, p.y}).second);
        }
    }
    QVERIFY(totalPlotted < dense.stepCount());
}

void SmokeTest::circleIncrementalPolar()
{
    const CircleTrace cardinal = generateIncrementalPolarCircle({0, 0}, 5, 90.0);
    QCOMPARE(cardinal.algorithm, CircleAlgorithm::IncrementalPolar);
    QCOMPARE(cardinal.stepCount(), 4);
    QCOMPARE(cardinal.steps[0].activePixels.front(), (Point2i{5, 0}));
    QCOMPARE(cardinal.steps[1].activePixels.front(), (Point2i{0, 5}));
    QCOMPARE(cardinal.steps[2].activePixels.front(), (Point2i{-5, 0}));
    QCOMPARE(cardinal.steps[3].activePixels.front(), (Point2i{0, -5}));

    // Verify floating-point radius preservation across 72 incremental rotation steps
    const CircleTrace dense = generateIncrementalPolarCircle({0, 0}, 8, 5.0);
    QCOMPARE(dense.stepCount(), 72);
    const CircleStep& last = dense.steps.back();
    QVERIFY(last.calculatedX.has_value() && last.calculatedY.has_value());
    const double finalRadius = std::hypot(*last.calculatedX, *last.calculatedY);
    QVERIFY(std::abs(finalRadius - 8.0) < 1e-6);
}

void SmokeTest::circlePolarEdgeCases()
{
    const double invalidAngles[] = {
        0.0,
        -5.0,
        0.01,
        0.049,
        360.1,
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity()
    };

    for (double angle : invalidAngles) {
        const CircleTrace polar = generatePolarCircle({0, 0}, 5, angle);
        const CircleTrace incPolar = generateIncrementalPolarCircle({0, 0}, 5, angle);
        QVERIFY(!polar.isValid());
        QVERIFY(polar.isEmpty());
        QVERIFY(!incPolar.isValid());
        QVERIFY(incPolar.isEmpty());
    }

    // Boundary 0.05 degrees must produce a complete 7200-sample revolution up to 359.95 deg
    const CircleTrace minPolar = generatePolarCircle({0, 0}, 5, 0.05);
    const CircleTrace minInc = generateIncrementalPolarCircle({0, 0}, 5, 0.05);
    QVERIFY(minPolar.isValid());
    QVERIFY(minInc.isValid());
    QCOMPARE(minPolar.stepCount(), 7200);
    QCOMPARE(minInc.stepCount(), 7200);
    QVERIFY(std::abs(*minPolar.steps.back().angleDegrees - 359.95) < 1e-6);
    QVERIFY(std::abs(*minInc.steps.back().angleDegrees - 359.95) < 1e-6);

    // Consistent sample count across valid step sizes including UI minimum (0.5 deg)
    const double validAngles[] = {0.5, 5.0, 45.0, 90.0};
    for (double angle : validAngles) {
        const CircleTrace polar = generatePolarCircle({0, 0}, 8, angle);
        const CircleTrace incPolar = generateIncrementalPolarCircle({0, 0}, 8, angle);
        QCOMPARE(polar.stepCount(), incPolar.stepCount());
        QVERIFY(*polar.steps.back().angleDegrees + angle >= 360.0 - 1e-9);
    }
}

void SmokeTest::circleMidpoint()
{
    // Lecture Example 1: r = 5
    const CircleTrace r5 = generateMidpointCircle({0, 0}, 5);
    QCOMPARE(r5.algorithm, CircleAlgorithm::Midpoint);
    QCOMPARE(r5.initialDecisionParameter, static_cast<std::int64_t>(-4));
    QCOMPARE(r5.stepCount(), 4);

    const Point2i pts5[] = {{0, 5}, {1, 5}, {2, 5}, {3, 4}};
    const std::int64_t pBefore5[] = {-4, -1, 4, 3};
    const std::int64_t pAfter5[] = {-1, 4, 3, 6};
    const CircleMove moves5[] = {
        CircleMove::East, CircleMove::East, CircleMove::SouthEast, CircleMove::SouthEast
    };
    for (int i = 0; i < 4; ++i) {
        const CircleStep& s = r5.steps[static_cast<std::size_t>(i)];
        QCOMPARE(s.localPoint, pts5[i]);
        QCOMPARE(*s.decisionBefore, pBefore5[i]);
        QCOMPARE(*s.decisionAfter, pAfter5[i]);
        QCOMPARE(s.movement, moves5[i]);
    }

    // Lecture Example 2: r = 8
    const CircleTrace r8 = generateMidpointCircle({0, 0}, 8);
    QCOMPARE(r8.initialDecisionParameter, static_cast<std::int64_t>(-7));
    QCOMPARE(r8.stepCount(), 6);

    const Point2i pts8[] = {{0, 8}, {1, 8}, {2, 8}, {3, 7}, {4, 7}, {5, 6}};
    const std::int64_t pBefore8[] = {-7, -4, 1, -6, 3, 2};
    const std::int64_t pAfter8[] = {-4, 1, -6, 3, 2, 5};
    const CircleMove moves8[] = {
        CircleMove::East, CircleMove::East, CircleMove::SouthEast,
        CircleMove::East, CircleMove::SouthEast, CircleMove::SouthEast
    };
    for (int i = 0; i < 6; ++i) {
        const CircleStep& s = r8.steps[static_cast<std::size_t>(i)];
        QCOMPARE(s.localPoint, pts8[i]);
        QCOMPARE(*s.decisionBefore, pBefore8[i]);
        QCOMPARE(*s.decisionAfter, pAfter8[i]);
        QCOMPARE(s.movement, moves8[i]);
    }
    QCOMPARE(r8.steps.back().localPoint, (Point2i{5, 6}));
}

void SmokeTest::circleBresenham()
{
    const CircleTrace r5 = generateBresenhamCircle({0, 0}, 5);
    QCOMPARE(r5.algorithm, CircleAlgorithm::Bresenham);
    QCOMPARE(r5.initialDecisionParameter, static_cast<std::int64_t>(-7));
    QCOMPARE(r5.stepCount(), 4);

    const Point2i pts5[] = {{0, 5}, {1, 5}, {2, 5}, {3, 4}};
    const std::int64_t dBefore5[] = {-7, -1, 9, 7};
    const std::int64_t dAfter5[] = {-1, 9, 7, 13};
    const CircleMove moves5[] = {
        CircleMove::East, CircleMove::East, CircleMove::SouthEast, CircleMove::SouthEast
    };
    for (int i = 0; i < 4; ++i) {
        const CircleStep& s = r5.steps[static_cast<std::size_t>(i)];
        QCOMPARE(s.localPoint, pts5[i]);
        QCOMPARE(*s.decisionBefore, dBefore5[i]);
        QCOMPARE(*s.decisionAfter, dAfter5[i]);
        QCOMPARE(s.movement, moves5[i]);
    }
}

void SmokeTest::circleWorkspaceIntegration()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* navRaster = window.findChild<QPushButton*>(QStringLiteral("navBtnRasterization"));
    QVERIFY(navRaster != nullptr);
    QTest::mouseClick(navRaster, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Rasterization);

    auto* tabs = window.findChild<QTabWidget*>(QStringLiteral("rasterizationTabs"));
    QVERIFY(tabs != nullptr);
    QCOMPARE(tabs->count(), 3);

    // Tab 0: Line Drawing remains operational
    auto* lineWs = tabs->widget(0)->findChild<LineDrawingWorkspace*>(QStringLiteral("lineDrawingWorkspace"));
    if (!lineWs) {
        lineWs = qobject_cast<LineDrawingWorkspace*>(tabs->widget(0));
    }
    QVERIFY(lineWs != nullptr);
    QVERIFY(lineWs->hasValidTrace());

    // Switch to Tab 1: Circle Drawing
    tabs->setCurrentIndex(1);
    auto* circleWs = qobject_cast<CircleDrawingWorkspace*>(tabs->widget(1));
    QVERIFY(circleWs != nullptr);

    auto* algoCombo = circleWs->findChild<QComboBox*>(QStringLiteral("comboCircleAlgorithm"));
    auto* xcSpin = circleWs->findChild<QSpinBox*>(QStringLiteral("spinCircleXc"));
    auto* ycSpin = circleWs->findChild<QSpinBox*>(QStringLiteral("spinCircleYc"));
    auto* rSpin = circleWs->findChild<QSpinBox*>(QStringLiteral("spinCircleRadius"));
    auto* angleSpin = circleWs->findChild<QDoubleSpinBox*>(QStringLiteral("spinCircleDeltaTheta"));
    auto* runBtn = circleWs->findChild<QPushButton*>(QStringLiteral("btnRunCircleAlgorithm"));
    QVERIFY(algoCombo && xcSpin && ycSpin && rSpin && angleSpin && runBtn);

    CanvasWidget* canvas = circleWs->canvas();
    PlaybackBar* playback = circleWs->playbackBar();
    QTableWidget* table = circleWs->stepTable();
    QVERIFY(canvas && playback && table);

    // Default Midpoint r=8 (0,0)
    QCOMPARE(circleWs->selectedAlgorithm(), CircleAlgorithm::Midpoint);
    QVERIFY(circleWs->hasValidTrace());
    QVERIFY(!angleSpin->isEnabled());
    QCOMPARE(table->rowCount(), 6);
    QCOMPARE(static_cast<int>(canvas->currentPixels().size()), 4);
    QVERIFY(canvas->hasReferenceCircle());

    // Table selection highlights 8 symmetric active pixels on step 4 (4,7)
    table->selectRow(4);
    QApplication::processEvents();
    QCOMPARE(playback->currentStep(), 4);
    QCOMPARE(static_cast<int>(canvas->currentPixels().size()), 8);

    // Switching algorithm invalidates trace and toggles angular control for Polar methods
    for (int idx = 0; idx < 5; ++idx) {
        algoCombo->setCurrentIndex(idx);
        QVERIFY(!circleWs->hasValidTrace());
        QCOMPARE(table->rowCount(), 0);

        const bool expectAngle = (idx == 1 || idx == 2);
        QCOMPARE(angleSpin->isEnabled(), expectAngle);

        QTest::mouseClick(runBtn, Qt::LeftButton);
        QVERIFY(circleWs->hasValidTrace());
        QVERIFY(table->rowCount() > 0);
    }

    // Center & radius update
    algoCombo->setCurrentIndex(3); // Midpoint
    xcSpin->setValue(3);
    ycSpin->setValue(-2);
    rSpin->setValue(5);
    QVERIFY(!circleWs->hasValidTrace());

    QTest::mouseClick(runBtn, Qt::LeftButton);
    QVERIFY(circleWs->hasValidTrace());
    QCOMPARE(circleWs->currentTrace().center, (Point2i{3, -2}));
    QCOMPARE(circleWs->currentTrace().radius, 5);
    QCOMPARE(table->rowCount(), 4);
}

void SmokeTest::ellipseSymmetryAndDegenerate()
{
    const std::vector<Point2i> sym = generateFourSymmetricEllipsePoints({3, 2}, {10, 8});
    const std::vector<Point2i> expected = {{13, 10}, {7, 10}, {13, 6}, {7, 6}};
    QCOMPARE(sym, expected);

    // Axis and center duplicate removal
    QCOMPARE(static_cast<int>(generateFourSymmetricEllipsePoints({0, 4}, {10, 8}).size()), 2);
    QCOMPARE(static_cast<int>(generateFourSymmetricEllipsePoints({6, 0}, {10, 8}).size()), 2);
    QCOMPARE(static_cast<int>(generateFourSymmetricEllipsePoints({0, 0}, {10, 8}).size()), 1);

    // Degenerate cases across all 4 algorithms (no crash or division by zero)
    for (int algoIdx = 0; algoIdx < 4; ++algoIdx) {
        auto runAlgo = [algoIdx](const Point2i& c, int rx, int ry) {
            switch (algoIdx) {
            case 0: return generateDirectCartesianEllipse(c, rx, ry);
            case 1: return generateParametricEllipse(c, rx, ry, 5.0);
            case 2: return generatePolarEllipse(c, rx, ry, 5.0);
            default: return generateMidpointEllipse(c, rx, ry);
            }
        };

        const EllipseTrace vert = runAlgo({2, -1}, 0, 4);
        QVERIFY(vert.isValid());
        QVERIFY(vert.isDegenerate);
        QCOMPARE(static_cast<int>(vert.cumulativePixels.size()), 9);

        const EllipseTrace horiz = runAlgo({2, -1}, 5, 0);
        QVERIFY(horiz.isValid());
        QVERIFY(horiz.isDegenerate);
        QCOMPARE(static_cast<int>(horiz.cumulativePixels.size()), 11);

        const EllipseTrace single = runAlgo({2, -1}, 0, 0);
        QVERIFY(single.isValid());
        QVERIFY(single.isDegenerate);
        QCOMPARE(static_cast<int>(single.cumulativePixels.size()), 1);
        QCOMPARE(single.cumulativePixels.front(), (Point2i{2, -1}));

        QVERIFY(!runAlgo({0, 0}, -1, 4).isValid());
        QVERIFY(!runAlgo({0, 0}, 4, -1).isValid());
    }

    // Bounding extents for rx > ry, ry > rx, rx == ry
    const auto checkBounds = [](const EllipseTrace& t, int rx, int ry) {
        QVERIFY(t.isValid());
        int minX = t.cumulativePixels[0].x, maxX = minX;
        int minY = t.cumulativePixels[0].y, maxY = minY;
        for (const Point2i& p : t.cumulativePixels) {
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y);
            maxY = std::max(maxY, p.y);
        }
        QCOMPARE(maxX - t.center.x, rx);
        QCOMPARE(t.center.x - minX, rx);
        QCOMPARE(maxY - t.center.y, ry);
        QCOMPARE(t.center.y - minY, ry);
    };

    checkBounds(generateMidpointEllipse({1, -2}, 8, 5), 8, 5); // rx > ry
    checkBounds(generateMidpointEllipse({1, -2}, 4, 7), 4, 7); // ry > rx
    checkBounds(generateMidpointEllipse({1, -2}, 6, 6), 6, 6); // rx == ry
}

void SmokeTest::ellipseDirectCartesian()
{
    const EllipseTrace trace = generateDirectCartesianEllipse({0, 0}, 6, 4);
    QCOMPARE(trace.algorithm, EllipseAlgorithm::DirectCartesian);
    QCOMPARE(trace.stepCount(), 7);

    const int expectedRoundedY[] = {4, 4, 4, 3, 3, 2, 0};
    std::set<std::pair<int, int>> seen;
    for (int i = 0; i < trace.stepCount(); ++i) {
        const EllipseStep& s = trace.steps[static_cast<std::size_t>(i)];
        QCOMPARE(s.localPoint.x, i);
        QCOMPARE(s.localPoint.y, expectedRoundedY[i]);
        QVERIFY(s.calculatedY.has_value());
        QVERIFY(!s.activePixels.empty());
        for (const Point2i& p : s.plottedPixels) {
            QVERIFY(seen.insert({p.x, p.y}).second);
        }
    }
    QCOMPARE(trace.cumulativePixels.size(), seen.size());
}

void SmokeTest::ellipseParametric()
{
    // Non-dividing angular step (40 deg) must still hit 0 deg and 90 deg exactly once
    const EllipseTrace trace = generateParametricEllipse({10, 8}, 6, 4, 40.0);
    QVERIFY(trace.isValid());
    QCOMPARE(trace.stepCount(), 4); // 0, 40, 80, 90
    QCOMPARE(*trace.steps.front().angleDegrees, 0.0);
    QCOMPARE(*trace.steps.back().angleDegrees, 90.0);
    QCOMPARE(trace.steps.front().localPoint, (Point2i{6, 0}));
    QCOMPARE(trace.steps.back().localPoint, (Point2i{0, 4}));
    QVERIFY(std::find(trace.steps.front().activePixels.begin(),
                      trace.steps.front().activePixels.end(),
                      Point2i{16, 8}) != trace.steps.front().activePixels.end());
    QVERIFY(std::find(trace.steps.back().activePixels.begin(),
                      trace.steps.back().activePixels.end(),
                      Point2i{10, 12}) != trace.steps.back().activePixels.end());

    // Invalid angular inputs rejected
    const double invalidAngles[] = {0.0, -5.0, 0.4, 95.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()};
    for (double a : invalidAngles) {
        QVERIFY(!generateParametricEllipse({0, 0}, 6, 4, a).isValid());
    }
}

void SmokeTest::ellipsePolar()
{
    const EllipseTrace trace = generatePolarEllipse({10, 8}, 6, 4, 40.0);
    QVERIFY(trace.isValid());
    QCOMPARE(trace.stepCount(), 4); // 0, 40, 80, 90
    QCOMPARE(*trace.steps.front().angleDegrees, 0.0);
    QCOMPARE(*trace.steps.back().angleDegrees, 90.0);
    QVERIFY(std::abs(*trace.steps.front().radialDistance - 6.0) < 1e-9);
    QVERIFY(std::abs(*trace.steps.back().radialDistance - 4.0) < 1e-9);
    QCOMPARE(trace.steps.front().localPoint, (Point2i{6, 0}));
    QCOMPARE(trace.steps.back().localPoint, (Point2i{0, 4}));

    QVERIFY(std::find(trace.steps.front().activePixels.begin(),
                      trace.steps.front().activePixels.end(),
                      Point2i{4, 8}) != trace.steps.front().activePixels.end());

    const double invalidAngles[] = {0.0, -5.0, 0.4, 95.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()};
    for (double a : invalidAngles) {
        QVERIFY(!generatePolarEllipse({0, 0}, 6, 4, a).isValid());
    }
}

void SmokeTest::ellipseMidpoint()
{
    // Lecture reference rx = 6, ry = 4
    const EllipseTrace t = generateMidpointEllipse({0, 0}, 6, 4);
    QVERIFY(t.isValid());
    QCOMPARE(t.algorithm, EllipseAlgorithm::Midpoint);
    QVERIFY(std::abs(t.initialP1 - (-119.0)) < 1e-9);
    QVERIFY(t.initialP2.has_value());
    QVERIFY(std::abs(*t.initialP2 - (-56.0)) < 1e-9);

    // Region 1 expected 5 steps (0..4)
    const Point2i r1Pts[] = {{0, 4}, {1, 4}, {2, 4}, {3, 3}, {4, 3}};
    const std::int64_t r1Dx[] = {0, 32, 64, 96, 128};
    const std::int64_t r1Dy[] = {288, 288, 288, 216, 216};
    const double r1PBefore[] = {-119.0, -71.0, 9.0, -95.0, 49.0};
    const double r1PAfter[] = {-71.0, 9.0, -95.0, 49.0, 81.0};
    const EllipseMove r1Moves[] = {
        EllipseMove::East, EllipseMove::East, EllipseMove::SouthEast,
        EllipseMove::East, EllipseMove::SouthEast
    };

    QVERIFY(t.stepCount() >= 7);
    for (int i = 0; i < 5; ++i) {
        const EllipseStep& s = t.steps[static_cast<std::size_t>(i)];
        QCOMPARE(s.region, EllipseRegion::Region1);
        QCOMPARE(s.localPoint, r1Pts[i]);
        QCOMPARE(*s.dx, r1Dx[i]);
        QCOMPARE(*s.dy, r1Dy[i]);
        QVERIFY(std::abs(*s.decisionBefore - r1PBefore[i]) < 1e-9);
        QVERIFY(std::abs(*s.decisionAfter - r1PAfter[i]) < 1e-9);
        QCOMPARE(s.movement, r1Moves[i]);
    }

    // Region 2 transition at (5,2) with p2 = -56 -> SE -> p2 = 100, next (6,1)
    const EllipseStep& r2First = t.steps[5];
    QCOMPARE(r2First.region, EllipseRegion::Region2);
    QCOMPARE(r2First.localPoint, (Point2i{5, 2}));
    QVERIFY(std::abs(*r2First.decisionBefore - (-56.0)) < 1e-9);
    QCOMPARE(r2First.movement, EllipseMove::SouthEast);
    QVERIFY(std::abs(*r2First.decisionAfter - 100.0) < 1e-9);

    const EllipseStep& r2Second = t.steps[6];
    QCOMPARE(r2Second.region, EllipseRegion::Region2);
    QCOMPARE(r2Second.localPoint, (Point2i{6, 1}));

    // Verify cumulative unique pixels
    std::set<std::pair<int, int>> uniqueCheck;
    for (const EllipseStep& s : t.steps) {
        for (const Point2i& p : s.plottedPixels) {
            QVERIFY(uniqueCheck.insert({p.x, p.y}).second);
        }
    }
    QCOMPARE(t.cumulativePixels.size(), uniqueCheck.size());
}

void SmokeTest::ellipseWorkspaceIntegration()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* navRaster = window.findChild<QPushButton*>(QStringLiteral("navBtnRasterization"));
    QVERIFY(navRaster != nullptr);
    QTest::mouseClick(navRaster, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Rasterization);

    auto* tabs = window.findChild<QTabWidget*>(QStringLiteral("rasterizationTabs"));
    QVERIFY(tabs != nullptr);
    QCOMPARE(tabs->count(), 3);

    // Tab 0 & Tab 1 intact
    QVERIFY(qobject_cast<LineDrawingWorkspace*>(tabs->widget(0)) != nullptr);
    QVERIFY(qobject_cast<CircleDrawingWorkspace*>(tabs->widget(1)) != nullptr);

    // Switch to Tab 2: Ellipse Drawing
    tabs->setCurrentIndex(2);
    auto* ellipseWs = qobject_cast<EllipseDrawingWorkspace*>(tabs->widget(2));
    QVERIFY(ellipseWs != nullptr);

    auto* algoCombo = ellipseWs->findChild<QComboBox*>(QStringLiteral("comboEllipseAlgorithm"));
    auto* rxSpin = ellipseWs->findChild<QSpinBox*>(QStringLiteral("spinEllipseRx"));
    auto* rySpin = ellipseWs->findChild<QSpinBox*>(QStringLiteral("spinEllipseRy"));
    auto* angleSpin = ellipseWs->findChild<QDoubleSpinBox*>(QStringLiteral("spinEllipseDeltaTheta"));
    auto* runBtn = ellipseWs->findChild<QPushButton*>(QStringLiteral("btnRunEllipseAlgorithm"));
    QVERIFY(algoCombo && rxSpin && rySpin && angleSpin && runBtn);

    CanvasWidget* canvas = ellipseWs->canvas();
    PlaybackBar* playback = ellipseWs->playbackBar();
    QTableWidget* table = ellipseWs->stepTable();
    QVERIFY(canvas && playback && table);

    // Default Midpoint rx=8, ry=5
    QCOMPARE(ellipseWs->selectedAlgorithm(), EllipseAlgorithm::Midpoint);
    QVERIFY(ellipseWs->hasValidTrace());
    QVERIFY(!angleSpin->isEnabled());
    QVERIFY(canvas->hasReferenceEllipse());
    QCOMPARE(static_cast<int>(canvas->currentPixels().size()), 2); // (0, 5) and (0, -5)

    // Table selection syncs Playback and highlights 4 symmetric pixels on interior step
    table->selectRow(2);
    QApplication::processEvents();
    QCOMPARE(playback->currentStep(), 2);
    QCOMPARE(static_cast<int>(canvas->currentPixels().size()), 4);

    // Switch through all 4 methods
    for (int idx = 0; idx < 4; ++idx) {
        algoCombo->setCurrentIndex(idx);
        QVERIFY(!ellipseWs->hasValidTrace());
        QCOMPARE(table->rowCount(), 0);

        const bool expectAngle = (idx == 1 || idx == 2);
        QCOMPARE(angleSpin->isEnabled(), expectAngle);

        QTest::mouseClick(runBtn, Qt::LeftButton);
        QVERIFY(ellipseWs->hasValidTrace());
        QVERIFY(table->rowCount() > 0);
    }

    // Degenerate UI test: rx = 0, ry = 4 runs safely
    rxSpin->setValue(0);
    rySpin->setValue(4);
    QVERIFY(!ellipseWs->hasValidTrace());
    QTest::mouseClick(runBtn, Qt::LeftButton);
    QVERIFY(ellipseWs->hasValidTrace());
    QVERIFY(ellipseWs->currentTrace().isDegenerate);
    QVERIFY(table->rowCount() > 0);
}

namespace {
bool approxEqual(double a, double b, double eps = 1e-6)
{
    return std::abs(a - b) <= eps;
}

bool pointApproxEqual(const Point2d& a, const Point2d& b, double eps = 1e-6)
{
    return approxEqual(a.x, b.x, eps) && approxEqual(a.y, b.y, eps);
}

bool matrixApproxEqual(const Matrix3x3& a, const Matrix3x3& b, double eps = 1e-6)
{
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (!approxEqual(a.at(r, c), b.at(r, c), eps)) {
                return false;
            }
        }
    }
    return true;
}
} // namespace

void SmokeTest::transformMatricesAndPrimitives()
{
    // A. Identity & multiplication
    const Matrix3x3 id = makeIdentityMatrix();
    QVERIFY(pointApproxEqual(transformPoint(id, {3.5, -2.25}), {3.5, -2.25}));

    const Matrix3x3 tExample = makeTranslationMatrix(5.0, -2.0);
    QVERIFY(matrixApproxEqual(multiplyMatrices(id, tExample), tExample));
    QVERIFY(matrixApproxEqual(multiplyMatrices(tExample, id), tExample));

    // B. Translation: P=(2,3), tx=5, ty=-2 -> (7,1)
    QVERIFY(pointApproxEqual(transformPoint(tExample, {2.0, 3.0}), {7.0, 1.0}));
    const Polygon2d tri{{1.0, 1.0}, {4.0, 1.0}, {2.0, 3.0}};
    const Polygon2d triT = transformPolygon(tExample, tri);
    QCOMPARE(static_cast<int>(triT.size()), 3);
    QVERIFY(pointApproxEqual(triT[0], {6.0, -1.0}));
    QVERIFY(pointApproxEqual(triT[1], {9.0, -1.0}));
    QVERIFY(pointApproxEqual(triT[2], {7.0, 1.0}));

    // C. Scaling: P=(3,2), sx=2, sy=3 -> (6,6)
    const Matrix3x3 sExample = makeScalingMatrix(2.0, 3.0);
    QVERIFY(pointApproxEqual(transformPoint(sExample, {3.0, 2.0}), {6.0, 6.0}));
    QVERIFY(pointApproxEqual(transformPoint(makeScalingMatrix(1.0, 1.0), {3.0, 2.0}), {3.0, 2.0}));

    // D. Rotation: P=(3,2), theta=90 deg -> (-2,3)
    QVERIFY(pointApproxEqual(transformPoint(makeRotationMatrix(90.0), {3.0, 2.0}), {-2.0, 3.0}));
    QVERIFY(pointApproxEqual(transformPoint(makeRotationMatrix(0.0), {3.0, 2.0}), {3.0, 2.0}));
    QVERIFY(pointApproxEqual(transformPoint(makeRotationMatrix(180.0), {3.0, 2.0}), {-3.0, -2.0}));
    QVERIFY(pointApproxEqual(transformPoint(makeRotationMatrix(-90.0), {3.0, 2.0}), {2.0, -3.0}));

    // E. Pivot rotation: C=(2,-1), theta=90 deg
    const Point2d pivot{2.0, -1.0};
    const Matrix3x3 pivotMat = makePivotRotationMatrix(90.0, pivot);
    const Matrix3x3 expectedPivotMat = multiplyMatrices(
        makeTranslationMatrix(2.0, -1.0),
        multiplyMatrices(makeRotationMatrix(90.0), makeTranslationMatrix(-2.0, 1.0)));
    QVERIFY(matrixApproxEqual(pivotMat, expectedPivotMat));
    QVERIFY(pointApproxEqual(transformPoint(pivotMat, pivot), pivot));
    QVERIFY(pointApproxEqual(transformPoint(pivotMat, {3.0, -1.0}), {2.0, 0.0}));

    // F. Reflection: all 4 modes on (2,3)
    QVERIFY(pointApproxEqual(transformPoint(makeReflectionMatrix(ReflectionAxis::XAxis), {2.0, 3.0}), {2.0, -3.0}));
    QVERIFY(pointApproxEqual(transformPoint(makeReflectionMatrix(ReflectionAxis::YAxis), {2.0, 3.0}), {-2.0, 3.0}));
    QVERIFY(pointApproxEqual(transformPoint(makeReflectionMatrix(ReflectionAxis::Origin), {2.0, 3.0}), {-2.0, -3.0}));
    QVERIFY(pointApproxEqual(transformPoint(makeReflectionMatrix(ReflectionAxis::LineYEqualsX), {2.0, 3.0}), {3.0, 2.0}));

    // G. Shearing
    QVERIFY(pointApproxEqual(transformPoint(makeHorizontalShearMatrix(2.0), {2.0, 3.0}), {8.0, 3.0}));
    QVERIFY(pointApproxEqual(transformPoint(makeVerticalShearMatrix(1.5), {2.0, 3.0}), {2.0, 6.0}));
}

void SmokeTest::transformCompositionAndTrace()
{
    // H. Composite lecture example: (2,1) -> Scale(2,2) -> (4,2) -> Translate(3,-1) -> (7,1)
    TransformOperation opScale;
    opScale.type = TransformType::Scaling;
    opScale.sx = 2.0;
    opScale.sy = 2.0;

    TransformOperation opTrans;
    opTrans.type = TransformType::Translation;
    opTrans.tx = 3.0;
    opTrans.ty = -1.0;

    const Matrix3x3 mCombined = composeTransformationSequence({opScale, opTrans});
    const Matrix3x3 expectedM = multiplyMatrices(makeTranslationMatrix(3.0, -1.0), makeScalingMatrix(2.0, 2.0));
    QVERIFY(matrixApproxEqual(mCombined, expectedM));
    QVERIFY(pointApproxEqual(transformPoint(mCombined, {2.0, 1.0}), {7.0, 1.0}));

    // Non-commutativity on P=(1,0)
    TransformOperation tr2;
    tr2.type = TransformType::Translation;
    tr2.tx = 2.0;
    tr2.ty = 0.0;
    TransformOperation rot90;
    rot90.type = TransformType::Rotation;
    rot90.angleDegrees = 90.0;

    const Point2d tThenR = transformPoint(composeTransformationSequence({tr2, rot90}), {1.0, 0.0});
    const Point2d rThenT = transformPoint(composeTransformationSequence({rot90, tr2}), {1.0, 0.0});
    QVERIFY(pointApproxEqual(tThenR, {0.0, 3.0}));
    QVERIFY(pointApproxEqual(rThenT, {2.0, 1.0}));
    QVERIFY(!pointApproxEqual(tThenR, rThenT));

    // I. Polygon and Trace
    const Polygon2d tri{{2.0, 1.0}, {4.0, 1.0}, {2.0, 3.0}};
    const TransformTrace trace = generateTransformTrace(tri, {opScale, opTrans});
    QVERIFY(trace.isValid());
    QCOMPARE(trace.stepCount(), 3); // Step 0 + 2 ops
    QVERIFY(matrixApproxEqual(trace.steps[0].appliedMatrix, makeIdentityMatrix()));
    QVERIFY(matrixApproxEqual(trace.steps[0].compositeMatrix, makeIdentityMatrix()));
    QVERIFY(pointApproxEqual(trace.steps[0].verticesAfter[0], {2.0, 1.0}));
    QVERIFY(pointApproxEqual(trace.steps[1].verticesBefore[0], {2.0, 1.0}));
    QVERIFY(pointApproxEqual(trace.steps[1].verticesAfter[0], {4.0, 2.0}));
    QVERIFY(pointApproxEqual(trace.steps[2].verticesBefore[0], {4.0, 2.0}));
    QVERIFY(pointApproxEqual(trace.steps[2].verticesAfter[0], {7.0, 1.0}));
    QVERIFY(matrixApproxEqual(trace.steps[2].compositeMatrix, mCombined));

    // Reordering changes trace
    const TransformTrace reversed = generateTransformTrace(tri, {opTrans, opScale});
    QVERIFY(reversed.isValid());
    QVERIFY(!pointApproxEqual(reversed.finalPolygon[0], trace.finalPolygon[0]));

    // Invalid inputs rejected cleanly
    QVERIFY(!generateTransformTrace({{0.0, 0.0}, {1.0, 1.0}}, {opScale}).isValid());
    QVERIFY(!generateTransformTrace({{0.0, 0.0}, {1.0, 1.0}, {std::numeric_limits<double>::quiet_NaN(), 0.0}}, {opScale}).isValid());
    TransformOperation badOp;
    badOp.tx = std::numeric_limits<double>::infinity();
    QVERIFY(!generateTransformTrace(tri, {badOp}).isValid());
}

void SmokeTest::transformWorkspaceIntegration()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* navTrans = window.findChild<QPushButton*>(QStringLiteral("navBtnTransformations"));
    QVERIFY(navTrans != nullptr);
    QTest::mouseClick(navTrans, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Transformations);

    auto* ws = window.findChild<TransformWorkspace*>(QStringLiteral("transformWorkspace"));
    QVERIFY(ws != nullptr);

    auto* presetCombo = ws->findChild<QComboBox*>(QStringLiteral("comboShapePreset"));
    auto* addVertexBtn = ws->findChild<QPushButton*>(QStringLiteral("btnAddVertex"));
    auto* removeVertexBtn = ws->findChild<QPushButton*>(QStringLiteral("btnRemoveVertex"));
    auto* typeCombo = ws->findChild<QComboBox*>(QStringLiteral("comboTransformType"));
    auto* pivotXSpin = ws->findChild<QDoubleSpinBox*>(QStringLiteral("spinPivotX"));
    auto* pivotYSpin = ws->findChild<QDoubleSpinBox*>(QStringLiteral("spinPivotY"));
    auto* addOpBtn = ws->findChild<QPushButton*>(QStringLiteral("btnAddOperation"));
    auto* moveUpBtn = ws->findChild<QPushButton*>(QStringLiteral("btnMoveOpUp"));
    auto* moveDownBtn = ws->findChild<QPushButton*>(QStringLiteral("btnMoveOpDown"));
    auto* removeOpBtn = ws->findChild<QPushButton*>(QStringLiteral("btnRemoveOp"));
    auto* runBtn = ws->findChild<QPushButton*>(QStringLiteral("btnRunTransform"));
    QVERIFY(presetCombo && addVertexBtn && removeVertexBtn && typeCombo &&
            pivotXSpin && pivotYSpin && addOpBtn && moveUpBtn && moveDownBtn &&
            removeOpBtn && runBtn);

    CanvasWidget* canvas = ws->canvas();
    PlaybackBar* playback = ws->playbackBar();
    QTableWidget* vertexEditor = ws->vertexEditorTable();
    QTableWidget* coordTable = ws->coordinateTraceTable();
    QListWidget* opList = ws->operationListWidget();
    QVERIFY(canvas && playback && vertexEditor && coordTable && opList);

    // Initial Triangle (1,1),(4,1),(2,3)
    QCOMPARE(vertexEditor->rowCount(), 3);
    QVERIFY(!removeVertexBtn->isEnabled());
    QVERIFY(ws->hasValidTrace());
    QCOMPARE(static_cast<int>(canvas->originalPolygon().size()), 3);
    QCOMPARE(static_cast<int>(canvas->transformedPolygon().size()), 3);

    // Rectangle preset -> 4 vertices; Add/Remove Vertex
    presetCombo->setCurrentIndex(1);
    QCOMPARE(vertexEditor->rowCount(), 4);
    QVERIFY(!ws->hasValidTrace());
    QVERIFY(removeVertexBtn->isEnabled());

    QTest::mouseClick(addVertexBtn, Qt::LeftButton);
    QCOMPARE(vertexEditor->rowCount(), 5);
    QTest::mouseClick(removeVertexBtn, Qt::LeftButton);
    QCOMPARE(vertexEditor->rowCount(), 4);

    // Back to Triangle
    presetCombo->setCurrentIndex(0);
    QCOMPARE(vertexEditor->rowCount(), 3);

    // All 5 types selectable & Rotation pivot controls present
    QCOMPARE(typeCombo->count(), 5);
    typeCombo->setCurrentIndex(1); // Scaling (default 2,2)
    QTest::mouseClick(addOpBtn, Qt::LeftButton);
    typeCombo->setCurrentIndex(0); // Translation (default 2,3)
    QTest::mouseClick(addOpBtn, Qt::LeftButton);
    QCOMPARE(opList->count(), 2);

    // Reorder up/down and remove test
    opList->setCurrentRow(1);
    QVERIFY(moveUpBtn->isEnabled());
    QTest::mouseClick(moveUpBtn, Qt::LeftButton);
    QCOMPARE(opList->currentRow(), 0);
    QVERIFY(moveDownBtn->isEnabled());
    QTest::mouseClick(moveDownBtn, Qt::LeftButton);
    QCOMPARE(opList->currentRow(), 1);

    // Add Rotation with pivot and remove it
    typeCombo->setCurrentIndex(2); // Rotation
    pivotXSpin->setValue(2.0);
    pivotYSpin->setValue(-1.0);
    QTest::mouseClick(addOpBtn, Qt::LeftButton);
    QCOMPARE(opList->count(), 3);
    opList->setCurrentRow(2);
    QTest::mouseClick(removeOpBtn, Qt::LeftButton);
    QCOMPARE(opList->count(), 2);

    // Run 2-op sequence: Scale(2,2) then Translate(2,3)
    QTest::mouseClick(runBtn, Qt::LeftButton);
    QVERIFY(ws->hasValidTrace());
    QCOMPARE(playback->stepCount(), 3);
    QCOMPARE(playback->currentStep(), 0);
    QCOMPARE(coordTable->rowCount(), 3);

    auto* btnNext = playback->findChild<QPushButton*>(QStringLiteral("btnNext"));
    auto* btnPrev = playback->findChild<QPushButton*>(QStringLiteral("btnPrevious"));
    auto* btnRestart = playback->findChild<QPushButton*>(QStringLiteral("btnRestart"));
    QVERIFY(btnNext && btnPrev && btnRestart);

    QTest::mouseClick(btnNext, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 1);
    // V0=(1,1) * Scale(2,2) = (2,2)
    QCOMPARE(coordTable->item(0, 2)->text(), QStringLiteral("(2, 2)"));
    QVERIFY(pointApproxEqual(canvas->transformedPolygon()[0], {2.0, 2.0}));

    QTest::mouseClick(btnNext, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 2);
    // (2,2) + Translate(2,3) = (4,5)
    QCOMPARE(coordTable->item(0, 2)->text(), QStringLiteral("(4, 5)"));
    QVERIFY(pointApproxEqual(canvas->transformedPolygon()[0], {4.0, 5.0}));

    QTest::mouseClick(btnPrev, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 1);
    QTest::mouseClick(btnRestart, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 0);
    QVERIFY(pointApproxEqual(canvas->transformedPolygon()[0], {1.0, 1.0}));

    // Editing vertex invalidates stale trace
    vertexEditor->item(0, 1)->setText(QStringLiteral("2"));
    QVERIFY(!ws->hasValidTrace());
    QCOMPARE(coordTable->rowCount(), 0);
}

void SmokeTest::pointClippingCases()
{
    const Rect2d win{-5.0, -5.0, 5.0, 5.0};

    // Inside
    const PointClipTrace inside = ClippingAlgorithms::clipPoint({1.5, -2.0}, win);
    QVERIFY(inside.isValid());
    QVERIFY(inside.accepted);
    QVERIFY(inside.xInside);
    QVERIFY(inside.yInside);

    // Strictly on boundary and corner (inclusive)
    const PointClipTrace onEdge = ClippingAlgorithms::clipPoint({-5.0, 2.0}, win);
    QVERIFY(onEdge.isValid());
    QVERIFY(onEdge.accepted);
    const PointClipTrace onCorner = ClippingAlgorithms::clipPoint({5.0, 5.0}, win);
    QVERIFY(onCorner.isValid());
    QVERIFY(onCorner.accepted);

    // Outside Left, Right, Top, Bottom
    QVERIFY(!ClippingAlgorithms::clipPoint({-5.1, 0.0}, win).accepted);
    QVERIFY(!ClippingAlgorithms::clipPoint({5.1, 0.0}, win).accepted);
    QVERIFY(!ClippingAlgorithms::clipPoint({0.0, 5.1}, win).accepted);
    QVERIFY(!ClippingAlgorithms::clipPoint({0.0, -5.1}, win).accepted);

    // Invalid window
    const Rect2d badWin{5.0, -5.0, 5.0, 5.0};
    const PointClipTrace badTrace = ClippingAlgorithms::clipPoint({0.0, 0.0}, badWin);
    QVERIFY(!badTrace.isValid());
    QVERIFY(!badTrace.accepted);
}

void SmokeTest::cohenSutherlandLineClipping()
{
    const Rect2d win{-5.0, -5.0, 5.0, 5.0};

    // Outcode bits: Top=8, Bottom=4, Right=2, Left=1
    // Exact boundaries and corners -> 0000 (inside)
    QCOMPARE(ClippingAlgorithms::computeOutcode({0.0, 0.0}, win), std::uint8_t(0b0000));
    QCOMPARE(ClippingAlgorithms::computeOutcode({-5.0, 0.0}, win), std::uint8_t(0b0000));
    QCOMPARE(ClippingAlgorithms::computeOutcode({5.0, 0.0}, win), std::uint8_t(0b0000));
    QCOMPARE(ClippingAlgorithms::computeOutcode({0.0, -5.0}, win), std::uint8_t(0b0000));
    QCOMPARE(ClippingAlgorithms::computeOutcode({0.0, 5.0}, win), std::uint8_t(0b0000));
    QCOMPARE(ClippingAlgorithms::computeOutcode({-5.0, -5.0}, win), std::uint8_t(0b0000));
    QCOMPARE(ClippingAlgorithms::computeOutcode({5.0, -5.0}, win), std::uint8_t(0b0000));
    QCOMPARE(ClippingAlgorithms::computeOutcode({5.0, 5.0}, win), std::uint8_t(0b0000));
    QCOMPARE(ClippingAlgorithms::computeOutcode({-5.0, 5.0}, win), std::uint8_t(0b0000));

    // Each individual outside bit and all four corners
    QCOMPARE(ClippingAlgorithms::computeOutcode({-6.0, 0.0}, win), std::uint8_t(0b0001)); // Left
    QCOMPARE(ClippingAlgorithms::computeOutcode({6.0, 0.0}, win), std::uint8_t(0b0010));  // Right
    QCOMPARE(ClippingAlgorithms::computeOutcode({0.0, -6.0}, win), std::uint8_t(0b0100)); // Bottom
    QCOMPARE(ClippingAlgorithms::computeOutcode({0.0, 6.0}, win), std::uint8_t(0b1000));  // Top
    QCOMPARE(ClippingAlgorithms::computeOutcode({-6.0, 6.0}, win), std::uint8_t(0b1001)); // Top-Left
    QCOMPARE(ClippingAlgorithms::computeOutcode({6.0, 6.0}, win), std::uint8_t(0b1010));  // Top-Right
    QCOMPARE(ClippingAlgorithms::computeOutcode({-6.0, -6.0}, win), std::uint8_t(0b0101));// Bottom-Left
    QCOMPARE(ClippingAlgorithms::computeOutcode({6.0, -6.0}, win), std::uint8_t(0b0110)); // Bottom-Right

    // Trivial accept
    const LineClipTrace acceptTrace = ClippingAlgorithms::clipLineCohenSutherland({-2.0, -1.0}, {3.0, 4.0}, win);
    QVERIFY(acceptTrace.isValid());
    QVERIFY(acceptTrace.accepted);
    QCOMPARE(acceptTrace.stepCount(), 2);
    QCOMPARE(acceptTrace.steps[0].decision, ClipDecision::Initial);
    QCOMPARE(acceptTrace.steps[1].decision, ClipDecision::TrivialAccept);
    QVERIFY(pointApproxEqual(*acceptTrace.clippedP1, {-2.0, -1.0}));
    QVERIFY(pointApproxEqual(*acceptTrace.clippedP2, {3.0, 4.0}));

    // Trivial reject (same side outside: Top-Left & Top)
    const LineClipTrace rejectTrace = ClippingAlgorithms::clipLineCohenSutherland({-7.0, 6.0}, {4.0, 8.0}, win);
    QVERIFY(rejectTrace.isValid());
    QVERIFY(!rejectTrace.accepted);
    QVERIFY(!rejectTrace.clippedP1.has_value());
    QCOMPARE(rejectTrace.steps.back().decision, ClipDecision::TrivialReject);

    // Representative segment (-8, -2) -> (7, 6) against [-5, -5] x [5, 5]
    // Verifies step-by-step sequence: Init -> Left (-5,-0.4) -> Top (5.125,5) -> Right (5, 74/15) -> Accept
    const LineClipTrace rep = ClippingAlgorithms::clipLineCohenSutherland({-8.0, -2.0}, {7.0, 6.0}, win);
    QVERIFY(rep.isValid());
    QVERIFY(rep.accepted);
    QVERIFY(!rep.terminatedByGuard);
    QCOMPARE(rep.stepCount(), 5);
    QCOMPARE(rep.steps[0].decision, ClipDecision::Initial);
    QCOMPARE(rep.steps[0].outcode1, std::uint8_t(0b0001));
    QCOMPARE(rep.steps[0].outcode2, std::uint8_t(0b1010));

    QCOMPARE(rep.steps[1].decision, ClipDecision::ClipEdge);
    QCOMPARE(rep.steps[1].activeBoundary, ClipBoundary::Left);
    QVERIFY(rep.steps[1].intersection.has_value());
    QVERIFY(pointApproxEqual(*rep.steps[1].intersection, {-5.0, -0.4}));
    QCOMPARE(rep.steps[1].outcode1, std::uint8_t(0b0000));
    QCOMPARE(rep.steps[1].outcode2, std::uint8_t(0b1010));

    QCOMPARE(rep.steps[2].decision, ClipDecision::ClipEdge);
    QCOMPARE(rep.steps[2].activeBoundary, ClipBoundary::Top);
    QVERIFY(rep.steps[2].intersection.has_value());
    QVERIFY(pointApproxEqual(*rep.steps[2].intersection, {5.125, 5.0}));
    QCOMPARE(rep.steps[2].outcode1, std::uint8_t(0b0000));
    QCOMPARE(rep.steps[2].outcode2, std::uint8_t(0b0010));

    QCOMPARE(rep.steps[3].decision, ClipDecision::ClipEdge);
    QCOMPARE(rep.steps[3].activeBoundary, ClipBoundary::Right);
    QVERIFY(rep.steps[3].intersection.has_value());
    QVERIFY(pointApproxEqual(*rep.steps[3].intersection, {5.0, 74.0 / 15.0}));
    QCOMPARE(rep.steps[3].outcode1, std::uint8_t(0b0000));
    QCOMPARE(rep.steps[3].outcode2, std::uint8_t(0b0000));

    QCOMPARE(rep.steps[4].decision, ClipDecision::TrivialAccept);
    QVERIFY(pointApproxEqual(*rep.clippedP1, {-5.0, -0.4}));
    QVERIFY(pointApproxEqual(*rep.clippedP2, {5.0, 74.0 / 15.0}));

    // Vertical and horizontal segments crossing window
    const LineClipTrace vert = ClippingAlgorithms::clipLineCohenSutherland({2.0, -8.0}, {2.0, 9.0}, win);
    QVERIFY(vert.accepted);
    QVERIFY(pointApproxEqual(*vert.clippedP1, {2.0, -5.0}));
    QVERIFY(pointApproxEqual(*vert.clippedP2, {2.0, 5.0}));

    const LineClipTrace horiz = ClippingAlgorithms::clipLineCohenSutherland({-9.0, -3.0}, {8.0, -3.0}, win);
    QVERIFY(horiz.accepted);
    QVERIFY(pointApproxEqual(*horiz.clippedP1, {-5.0, -3.0}));
    QVERIFY(pointApproxEqual(*horiz.clippedP2, {5.0, -3.0}));

    // Zero-length segments inside and outside
    const LineClipTrace zeroIn = ClippingAlgorithms::clipLineCohenSutherland({1.0, 1.0}, {1.0, 1.0}, win);
    QVERIFY(zeroIn.isValid());
    QVERIFY(zeroIn.accepted);
    QVERIFY(pointApproxEqual(*zeroIn.clippedP1, {1.0, 1.0}));
    QVERIFY(pointApproxEqual(*zeroIn.clippedP2, {1.0, 1.0}));

    const LineClipTrace zeroOut = ClippingAlgorithms::clipLineCohenSutherland({8.0, 8.0}, {8.0, 8.0}, win);
    QVERIFY(zeroOut.isValid());
    QVERIFY(!zeroOut.accepted);
    QVERIFY(!zeroOut.clippedP1.has_value());

    // Invalid window and non-finite endpoints
    const LineClipTrace invalidWin = ClippingAlgorithms::clipLineCohenSutherland({0.0, 0.0}, {1.0, 1.0}, {5.0, 0.0, -5.0, 5.0});
    QVERIFY(!invalidWin.isValid());
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();
    QVERIFY(!ClippingAlgorithms::clipLineCohenSutherland({nanVal, 0.0}, {1.0, 1.0}, win).isValid());
    QVERIFY(!ClippingAlgorithms::clipLineCohenSutherland({0.0, 0.0}, {infVal, 1.0}, win).isValid());
}

void SmokeTest::liangBarskyLineClippingAndParity()
{
    const Rect2d win{-5.0, -5.0, 5.0, 5.0};

    // Vertical & horizontal parallel outside (p = 0, q < 0 -> no division by zero, reject)
    const LineClipTrace vParallelOut = ClippingAlgorithms::clipLineLiangBarsky({6.0, -3.0}, {6.0, 4.0}, win);
    QVERIFY(vParallelOut.isValid());
    QVERIFY(!vParallelOut.accepted);
    QCOMPARE(vParallelOut.steps.back().decision, ClipDecision::RejectConstraint);
    QVERIFY(!vParallelOut.steps.back().r.has_value());

    const LineClipTrace hParallelOut = ClippingAlgorithms::clipLineLiangBarsky({-3.0, 6.0}, {4.0, 6.0}, win);
    QVERIFY(hParallelOut.isValid());
    QVERIFY(!hParallelOut.accepted);
    QCOMPARE(hParallelOut.steps.back().decision, ClipDecision::RejectConstraint);
    QVERIFY(!hParallelOut.steps.back().r.has_value());

    // Vertical & horizontal parallel inside window
    const LineClipTrace vParallelIn = ClippingAlgorithms::clipLineLiangBarsky({-5.0, -8.0}, {-5.0, 8.0}, win);
    QVERIFY(vParallelIn.isValid());
    QVERIFY(vParallelIn.accepted);
    QVERIFY(pointApproxEqual(*vParallelIn.clippedP1, {-5.0, -5.0}));
    QVERIFY(pointApproxEqual(*vParallelIn.clippedP2, {-5.0, 5.0}));

    const LineClipTrace hParallelIn = ClippingAlgorithms::clipLineLiangBarsky({-8.0, 5.0}, {8.0, 5.0}, win);
    QVERIFY(hParallelIn.isValid());
    QVERIFY(hParallelIn.accepted);
    QVERIFY(pointApproxEqual(*hParallelIn.clippedP1, {-5.0, 5.0}));
    QVERIFY(pointApproxEqual(*hParallelIn.clippedP2, {5.0, 5.0}));

    // Zero-length segments inside and outside
    const LineClipTrace lbZeroIn = ClippingAlgorithms::clipLineLiangBarsky({1.0, -2.0}, {1.0, -2.0}, win);
    QVERIFY(lbZeroIn.isValid());
    QVERIFY(lbZeroIn.accepted);
    QVERIFY(pointApproxEqual(*lbZeroIn.clippedP1, {1.0, -2.0}));
    QVERIFY(pointApproxEqual(*lbZeroIn.clippedP2, {1.0, -2.0}));

    const LineClipTrace lbZeroOut = ClippingAlgorithms::clipLineLiangBarsky({-7.0, 2.0}, {-7.0, 2.0}, win);
    QVERIFY(lbZeroOut.isValid());
    QVERIFY(!lbZeroOut.accepted);

    // Representative segment (-8, -2) -> (7, 6) on [-5, -5] x [5, 5]
    const LineClipTrace repLb = ClippingAlgorithms::clipLineLiangBarsky({-8.0, -2.0}, {7.0, 6.0}, win);
    QVERIFY(repLb.isValid());
    QVERIFY(repLb.accepted);
    QCOMPARE(repLb.stepCount(), 6);
    // Step 1: Left -> p=-15, q=-3, r=0.2, UpdateEnter
    QCOMPARE(repLb.steps[1].activeBoundary, ClipBoundary::Left);
    QCOMPARE(repLb.steps[1].decision, ClipDecision::UpdateEnter);
    QVERIFY(std::abs(repLb.steps[1].p - (-15.0)) < 1e-12);
    QVERIFY(std::abs(repLb.steps[1].q - (-3.0)) < 1e-12);
    QVERIFY(repLb.steps[1].r.has_value() && std::abs(*repLb.steps[1].r - 0.2) < 1e-12);
    QVERIFY(std::abs(repLb.steps[1].tEnter - 0.2) < 1e-12);
    // Step 2: Right -> p=15, q=13, r=13/15, UpdateLeave
    QCOMPARE(repLb.steps[2].activeBoundary, ClipBoundary::Right);
    QCOMPARE(repLb.steps[2].decision, ClipDecision::UpdateLeave);
    QVERIFY(std::abs(repLb.steps[2].p - 15.0) < 1e-12);
    QVERIFY(std::abs(repLb.steps[2].q - 13.0) < 1e-12);
    QVERIFY(repLb.steps[2].r.has_value() && std::abs(*repLb.steps[2].r - (13.0 / 15.0)) < 1e-12);
    QVERIFY(std::abs(repLb.steps[2].tLeave - (13.0 / 15.0)) < 1e-12);
    // Step 3: Bottom -> p=-8, q=3, r=-0.375, KeepConstraint (does not increase tEnter=0.2)
    QCOMPARE(repLb.steps[3].activeBoundary, ClipBoundary::Bottom);
    QCOMPARE(repLb.steps[3].decision, ClipDecision::KeepConstraint);
    QVERIFY(std::abs(repLb.steps[3].p - (-8.0)) < 1e-12);
    QVERIFY(std::abs(repLb.steps[3].q - 3.0) < 1e-12);
    QVERIFY(repLb.steps[3].r.has_value() && std::abs(*repLb.steps[3].r - (-0.375)) < 1e-12);
    QVERIFY(std::abs(repLb.steps[3].tEnter - 0.2) < 1e-12);
    // Step 4: Top -> p=8, q=7, r=0.875, KeepConstraint (does not decrease tLeave=13/15)
    QCOMPARE(repLb.steps[4].activeBoundary, ClipBoundary::Top);
    QCOMPARE(repLb.steps[4].decision, ClipDecision::KeepConstraint);
    QVERIFY(std::abs(repLb.steps[4].p - 8.0) < 1e-12);
    QVERIFY(std::abs(repLb.steps[4].q - 7.0) < 1e-12);
    QVERIFY(repLb.steps[4].r.has_value() && std::abs(*repLb.steps[4].r - 0.875) < 1e-12);
    QVERIFY(std::abs(repLb.steps[4].tLeave - (13.0 / 15.0)) < 1e-12);
    QVERIFY(pointApproxEqual(*repLb.clippedP1, {-5.0, -0.4}));
    QVERIFY(pointApproxEqual(*repLb.clippedP2, {5.0, 74.0 / 15.0}));

    // Corner single-point grazing contact (tEnter == tLeave): (3,7) -> (7,3) touches (5,5)
    const LineClipTrace cornerTouch = ClippingAlgorithms::clipLineLiangBarsky({3.0, 7.0}, {7.0, 3.0}, win);
    QVERIFY(cornerTouch.isValid());
    QVERIFY(cornerTouch.accepted);
    QVERIFY(pointApproxEqual(*cornerTouch.clippedP1, {5.0, 5.0}));
    QVERIFY(pointApproxEqual(*cornerTouch.clippedP2, {5.0, 5.0}));

    // Outside diagonal passing corner without intersecting window
    const LineClipTrace outsideDiag = ClippingAlgorithms::clipLineLiangBarsky({3.0, 8.0}, {8.0, 3.0}, win);
    QVERIFY(outsideDiag.isValid());
    QVERIFY(!outsideDiag.accepted);

    // Non-finite rejection
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    QVERIFY(!ClippingAlgorithms::clipLineLiangBarsky({nanVal, 0.0}, {1.0, 1.0}, win).isValid());
    QVERIFY(!ClippingAlgorithms::clipLineLiangBarsky({0.0, 0.0}, {1.0, nanVal}, win).isValid());

    // Tiny but nonzero segments regression test (near-parallel classification bug fix)
    const Rect2d unitTen{0.0, 0.0, 10.0, 10.0};
    const double tiny = 2.5e-13;
    const LineClipTrace csTinyH = ClippingAlgorithms::clipLineCohenSutherland({-tiny, 5.0}, {tiny, 5.0}, unitTen);
    const LineClipTrace lbTinyH = ClippingAlgorithms::clipLineLiangBarsky({-tiny, 5.0}, {tiny, 5.0}, unitTen);
    QVERIFY(csTinyH.isValid() && !csTinyH.terminatedByGuard && csTinyH.accepted);
    QVERIFY(lbTinyH.isValid() && !lbTinyH.terminatedByGuard && lbTinyH.accepted);
    QVERIFY(std::abs(csTinyH.clippedP1->x - 0.0) <= 1e-18 && std::abs(csTinyH.clippedP1->y - 5.0) <= 1e-18);
    QVERIFY(std::abs(csTinyH.clippedP2->x - tiny) <= 1e-18 && std::abs(csTinyH.clippedP2->y - 5.0) <= 1e-18);
    QVERIFY(std::abs(lbTinyH.clippedP1->x - 0.0) <= 1e-18 && std::abs(lbTinyH.clippedP1->y - 5.0) <= 1e-18);
    QVERIFY(std::abs(lbTinyH.clippedP2->x - tiny) <= 1e-18 && std::abs(lbTinyH.clippedP2->y - 5.0) <= 1e-18);

    const LineClipTrace csTinyV = ClippingAlgorithms::clipLineCohenSutherland({5.0, -tiny}, {5.0, tiny}, unitTen);
    const LineClipTrace lbTinyV = ClippingAlgorithms::clipLineLiangBarsky({5.0, -tiny}, {5.0, tiny}, unitTen);
    QVERIFY(csTinyV.isValid() && !csTinyV.terminatedByGuard && csTinyV.accepted);
    QVERIFY(lbTinyV.isValid() && !lbTinyV.terminatedByGuard && lbTinyV.accepted);
    QVERIFY(std::abs(csTinyV.clippedP1->x - 5.0) <= 1e-18 && std::abs(csTinyV.clippedP1->y - 0.0) <= 1e-18);
    QVERIFY(std::abs(csTinyV.clippedP2->x - 5.0) <= 1e-18 && std::abs(csTinyV.clippedP2->y - tiny) <= 1e-18);
    QVERIFY(std::abs(lbTinyV.clippedP1->x - 5.0) <= 1e-18 && std::abs(lbTinyV.clippedP1->y - 0.0) <= 1e-18);
    QVERIFY(std::abs(lbTinyV.clippedP2->x - 5.0) <= 1e-18 && std::abs(lbTinyV.clippedP2->y - tiny) <= 1e-18);

    // Parity against Cohen-Sutherland across mixed cases
    struct Segment { Point2d p1; Point2d p2; };
    const Segment segments[] = {
        {{-8.0, -2.0}, {7.0, 6.0}},
        {{-2.0, -1.0}, {3.0, 4.0}},
        {{-10.0, 0.0}, {0.0, 10.0}},
        {{-10.0, -10.0}, {10.0, 10.0}},
        {{-7.0, 6.0}, {7.0, 8.0}},
        {{2.0, -9.0}, {2.0, 9.0}},
    };

    for (const Segment& seg : segments) {
        const LineClipTrace cs = ClippingAlgorithms::clipLineCohenSutherland(seg.p1, seg.p2, win);
        const LineClipTrace lb = ClippingAlgorithms::clipLineLiangBarsky(seg.p1, seg.p2, win);
        QVERIFY(cs.isValid());
        QVERIFY(lb.isValid());
        QCOMPARE(lb.accepted, cs.accepted);
        if (cs.accepted) {
            QVERIFY(cs.clippedP1.has_value() && cs.clippedP2.has_value());
            QVERIFY(lb.clippedP1.has_value() && lb.clippedP2.has_value());
            QVERIFY(pointApproxEqual(*lb.clippedP1, *cs.clippedP1, 1e-6));
            QVERIFY(pointApproxEqual(*lb.clippedP2, *cs.clippedP2, 1e-6));
        }
    }
}

void SmokeTest::sutherlandHodgmanPolygonClipping()
{
    const Rect2d win{-5.0, -5.0, 5.0, 5.0};

    // Completely inside (order & boundary sequence preserved)
    const Polygon2d insideTri = {{-2.0, -1.0}, {3.0, -1.0}, {0.0, 4.0}};
    const PolygonClipTrace tIn = ClippingAlgorithms::clipPolygonSutherlandHodgman(insideTri, win);
    QVERIFY(tIn.isValid());
    QCOMPARE(tIn.stepCount(), 5);
    QCOMPARE(tIn.steps[1].boundary, ClipBoundary::Left);
    QCOMPARE(tIn.steps[2].boundary, ClipBoundary::Right);
    QCOMPARE(tIn.steps[3].boundary, ClipBoundary::Bottom);
    QCOMPARE(tIn.steps[4].boundary, ClipBoundary::Top);
    QCOMPARE(tIn.clippedPolygon.size(), insideTri.size());
    for (std::size_t i = 0; i < insideTri.size(); ++i) {
        QVERIFY(pointApproxEqual(tIn.clippedPolygon[i], insideTri[i]));
    }

    // Rect crossing Left & Right of [-2, -2] to [2, 2]: step-by-step & winding verification
    const Rect2d rectWin{-2.0, -2.0, 2.0, 2.0};
    const Polygon2d wideRect = {{-3.0, -1.0}, {3.0, -1.0}, {3.0, 1.0}, {-3.0, 1.0}};
    const PolygonClipTrace tWide = ClippingAlgorithms::clipPolygonSutherlandHodgman(wideRect, rectWin);
    QVERIFY(tWide.isValid());
    QCOMPARE(tWide.stepCount(), 5);
    QCOMPARE(tWide.steps[1].inputPolygon.size(), std::size_t(4));
    QCOMPARE(tWide.steps[1].outputPolygon.size(), std::size_t(4));
    QVERIFY(pointApproxEqual(tWide.steps[1].outputPolygon[0], {-2.0, -1.0}));
    QVERIFY(pointApproxEqual(tWide.steps[1].outputPolygon[1], {3.0, -1.0}));
    QVERIFY(pointApproxEqual(tWide.steps[1].outputPolygon[2], {3.0, 1.0}));
    QVERIFY(pointApproxEqual(tWide.steps[1].outputPolygon[3], {-2.0, 1.0}));
    QCOMPARE(tWide.clippedPolygon.size(), std::size_t(4));
    QVERIFY(pointApproxEqual(tWide.clippedPolygon[0], {-2.0, -1.0}));
    QVERIFY(pointApproxEqual(tWide.clippedPolygon[1], {2.0, -1.0}));
    QVERIFY(pointApproxEqual(tWide.clippedPolygon[2], {2.0, 1.0}));
    QVERIFY(pointApproxEqual(tWide.clippedPolygon[3], {-2.0, 1.0}));

    // Consecutive duplicates & repeated closing vertex + edge emitted consistency
    const Polygon2d noisyPoly = {
        {-3.0, -1.0}, {-3.0, -1.0}, {3.0, -1.0}, {3.0, 1.0}, {-3.0, 1.0}, {-3.0, -1.0}
    };
    const PolygonClipTrace tNoisy = ClippingAlgorithms::clipPolygonSutherlandHodgman(noisyPoly, rectWin);
    QVERIFY(tNoisy.isValid());
    QCOMPARE(tNoisy.originalPolygon.size(), std::size_t(4));
    QCOMPARE(tNoisy.clippedPolygon.size(), std::size_t(4));
    for (int s = 1; s < tNoisy.stepCount(); ++s) {
        const PolygonClipStep& step = tNoisy.steps[static_cast<std::size_t>(s)];
        std::size_t sumEmitted = 0;
        for (const PolygonClipEdgeStep& es : step.edgeSteps) {
            sumEmitted += es.emittedVertices.size();
        }
        QCOMPARE(sumEmitted, step.outputPolygon.size());
    }

    // Exact boundary polygon (vertices directly on window bounds)
    const Polygon2d boundaryQuad = {{-5.0, -5.0}, {5.0, -5.0}, {5.0, 5.0}, {-5.0, 5.0}};
    const PolygonClipTrace tBoundary = ClippingAlgorithms::clipPolygonSutherlandHodgman(boundaryQuad, win);
    QVERIFY(tBoundary.isValid());
    QCOMPARE(tBoundary.clippedPolygon.size(), std::size_t(4));

    // Completely outside -> empty clipped polygon
    const Polygon2d outsideTri = {{7.0, 1.0}, {10.0, 1.0}, {8.0, 4.0}};
    const PolygonClipTrace tOut = ClippingAlgorithms::clipPolygonSutherlandHodgman(outsideTri, win);
    QVERIFY(tOut.isValid());
    QVERIFY(tOut.clippedPolygon.empty());

    // Degenerate grazing onto right boundary (< 3 unique remaining vertices) -> empty clippedPolygon
    const Polygon2d grazingTri = {{5.0, -2.0}, {8.0, 0.0}, {5.0, 2.0}};
    const PolygonClipTrace tGraze = ClippingAlgorithms::clipPolygonSutherlandHodgman(grazingTri, win);
    QVERIFY(tGraze.isValid());
    QVERIFY(tGraze.clippedPolygon.empty());

    // Partial intersection: Left=-5 only
    const Polygon2d leftClip = {{-7.0, 0.0}, {0.0, -2.0}, {0.0, 2.0}};
    const PolygonClipTrace tLeft = ClippingAlgorithms::clipPolygonSutherlandHodgman(leftClip, win);
    QVERIFY(tLeft.isValid());
    QCOMPARE(tLeft.clippedPolygon.size(), std::size_t(4));
    for (const Point2d& pt : tLeft.clippedPolygon) {
        QVERIFY(win.contains({pt.x, pt.y}));
    }

    // Diamond crossing all 4 boundaries -> octagon (8 vertices) with no duplicates
    const Polygon2d diamond = {{0.0, 7.0}, {7.0, 0.0}, {0.0, -7.0}, {-7.0, 0.0}};
    const PolygonClipTrace tDiamond = ClippingAlgorithms::clipPolygonSutherlandHodgman(diamond, win);
    QVERIFY(tDiamond.isValid());
    QCOMPARE(tDiamond.clippedPolygon.size(), std::size_t(8));
    for (std::size_t i = 0; i < tDiamond.clippedPolygon.size(); ++i) {
        const Point2d& cur = tDiamond.clippedPolygon[i];
        const Point2d& next = tDiamond.clippedPolygon[(i + 1) % tDiamond.clippedPolygon.size()];
        QVERIFY(!pointApproxEqual(cur, next));
        QVERIFY(cur.x >= win.xmin - 1e-6 && cur.x <= win.xmax + 1e-6);
        QVERIFY(cur.y >= win.ymin - 1e-6 && cur.y <= win.ymax + 1e-6);
    }

    // Vertex touching corner exactly -> no duplicate corner emission
    const Polygon2d cornerPoly = {{-5.0, 0.0}, {0.0, -5.0}, {5.0, 5.0}};
    const PolygonClipTrace tCorner = ClippingAlgorithms::clipPolygonSutherlandHodgman(cornerPoly, win);
    QVERIFY(tCorner.isValid());
    QCOMPARE(tCorner.clippedPolygon.size(), std::size_t(3));

    // Invalid window, < 3 unique vertices, and non-finite input
    QVERIFY(!ClippingAlgorithms::clipPolygonSutherlandHodgman(insideTri, {5.0, -5.0, -5.0, 5.0}).isValid());
    QVERIFY(!ClippingAlgorithms::clipPolygonSutherlandHodgman({{0.0, 0.0}, {1.0, 1.0}}, win).isValid());
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    QVERIFY(!ClippingAlgorithms::clipPolygonSutherlandHodgman({{0.0, 0.0}, {nanVal, 1.0}, {2.0, 0.0}}, win).isValid());
}

void SmokeTest::windowToViewportMapping()
{
    // Mapping [0, 0]..[10, 10] -> [100, 50]..[300, 150]
    const Rect2d worldWin{0.0, 0.0, 10.0, 10.0};
    const Rect2d viewVp{100.0, 50.0, 300.0, 150.0};
    const Polygon2d asymQuad = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {5.0, 5.0}};

    const WindowViewportTrace mapTrace = ClippingAlgorithms::mapWindowToViewport(
        worldWin, viewVp, asymQuad, Point2d{5.0, 5.0});
    QVERIFY(mapTrace.isValid());
    QVERIFY(std::abs(mapTrace.sx - 20.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.sy - 10.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.tx - 100.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.ty - 50.0) < 1e-9);

    // Assert all 9 entries of homogeneous matrix M
    QVERIFY(std::abs(mapTrace.matrix.at(0, 0) - 20.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.matrix.at(0, 1) - 0.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.matrix.at(0, 2) - 100.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.matrix.at(1, 0) - 0.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.matrix.at(1, 1) - 10.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.matrix.at(1, 2) - 50.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.matrix.at(2, 0) - 0.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.matrix.at(2, 1) - 0.0) < 1e-9);
    QVERIFY(std::abs(mapTrace.matrix.at(2, 2) - 1.0) < 1e-9);

    // Mapped polygon order and vertex count
    QCOMPARE(mapTrace.viewportPolygon.size(), asymQuad.size());
    QVERIFY(pointApproxEqual(mapTrace.viewportPolygon[0], {100.0, 50.0}));
    QVERIFY(pointApproxEqual(mapTrace.viewportPolygon[1], {300.0, 50.0}));
    QVERIFY(pointApproxEqual(mapTrace.viewportPolygon[2], {300.0, 150.0}));
    QVERIFY(pointApproxEqual(mapTrace.viewportPolygon[3], {200.0, 100.0}));
    QVERIFY(mapTrace.hasPoint);
    QVERIFY(pointApproxEqual(mapTrace.viewportPoint, {200.0, 100.0}));

    // Existing non-zero-origin centered window example [-5, -5]..[5, 5] -> [7, -3]..[19, 3]
    const Rect2d win{-5.0, -5.0, 5.0, 5.0};
    const Rect2d vp{7.0, -3.0, 19.0, 3.0};
    const Polygon2d winPoly = {{-5.0, -5.0}, {5.0, 5.0}, {0.0, 0.0}};

    const WindowViewportTrace trace = ClippingAlgorithms::mapWindowToViewport(
        win, vp, winPoly, Point2d{0.0, 0.0});
    QVERIFY(trace.isValid());
    QVERIFY(std::abs(trace.sx - 1.2) < 1e-9);
    QVERIFY(std::abs(trace.sy - 0.6) < 1e-9);
    QVERIFY(std::abs(trace.tx - 13.0) < 1e-9);
    QVERIFY(std::abs(trace.ty - 0.0) < 1e-9);

    QCOMPARE(trace.viewportPolygon.size(), std::size_t(3));
    QVERIFY(pointApproxEqual(trace.viewportPolygon[0], {vp.xmin, vp.ymin}));
    QVERIFY(pointApproxEqual(trace.viewportPolygon[1], {vp.xmax, vp.ymax}));
    QVERIFY(pointApproxEqual(trace.viewportPolygon[2], {13.0, 0.0}));
    QVERIFY(trace.hasPoint);
    QVERIFY(pointApproxEqual(trace.viewportPoint, {13.0, 0.0}));

    // Reject invalid viewport, invalid world window, and non-finite inputs
    const WindowViewportTrace badVp = ClippingAlgorithms::mapWindowToViewport(
        win, {10.0, 0.0, 10.0, 5.0}, winPoly, std::nullopt);
    QVERIFY(!badVp.isValid());
    QVERIFY(!ClippingAlgorithms::mapWindowToViewport({5.0, 0.0, 5.0, 5.0}, vp, winPoly, std::nullopt).isValid());
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    QVERIFY(!ClippingAlgorithms::mapWindowToViewport(win, vp, winPoly, Point2d{nanVal, 0.0}).isValid());
    QVERIFY(!ClippingAlgorithms::mapWindowToViewport({nanVal, 0.0, 1.0, 1.0}, vp, {}, std::nullopt).isValid());
}

void SmokeTest::clippingWorkspaceIntegration()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* navClip = window.findChild<QPushButton*>(QStringLiteral("navBtnClipping"));
    QVERIFY(navClip != nullptr);
    QTest::mouseClick(navClip, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Clipping);

    auto* ws = window.findChild<ClippingWorkspace*>();
    QVERIFY(ws != nullptr);

    auto* modeCombo = ws->findChild<QComboBox*>(QStringLiteral("comboClipMode"));
    auto* algoCombo = ws->findChild<QComboBox*>(QStringLiteral("comboLineClipAlgo"));
    auto* runBtn = ws->findChild<QPushButton*>(QStringLiteral("btnRunClipping"));
    auto* playback = ws->playbackBar();
    auto* stepTable = ws->stepTable();
    auto* detailTable = ws->detailTable();
    QVERIFY(modeCombo && algoCombo && runBtn && playback && stepTable && detailTable);

    // Default Line mode with Cohen-Sutherland
    QVERIFY(ws->hasValidTrace());
    QCOMPARE(ws->currentMode(), ClippingWorkspace::Mode::Line);
    QCOMPARE(ws->currentLineAlgorithm(), ClipAlgorithm::CohenSutherland);
    QVERIFY(ws->lineTrace().stepCount() >= 3);
    QCOMPARE(playback->currentStep(), 0);
    QCOMPARE(stepTable->rowCount(), ws->lineTrace().stepCount());

    auto* btnNext = playback->findChild<QPushButton*>(QStringLiteral("btnNext"));
    QVERIFY(btnNext != nullptr);
    QTest::mouseClick(btnNext, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 1);
    QCOMPARE(stepTable->currentRow(), 1);

    // Switch to Liang-Barsky
    algoCombo->setCurrentIndex(1);
    QVERIFY(ws->hasValidTrace());
    QCOMPARE(ws->currentLineAlgorithm(), ClipAlgorithm::LiangBarsky);
    QVERIFY(ws->lineTrace().stepCount() >= 2);

    // Edit input -> invalidates trace cleanly
    auto* spinX1 = ws->findChild<QDoubleSpinBox*>(QStringLiteral("spinClipX1"));
    QVERIFY(spinX1 != nullptr);
    spinX1->setValue(-7.0);
    QVERIFY(!ws->hasValidTrace());
    QCOMPARE(stepTable->rowCount(), 0);

    // Run recalculates trace
    QTest::mouseClick(runBtn, Qt::LeftButton);
    QVERIFY(ws->hasValidTrace());

    // Polygon Clipping mode
    modeCombo->setCurrentIndex(static_cast<int>(ClippingWorkspace::Mode::Polygon));
    QVERIFY(ws->hasValidTrace());
    QCOMPARE(ws->polygonTrace().stepCount(), 5);
    QCOMPARE(stepTable->rowCount(), 5);
    QVERIFY(detailTable->isVisible());

    // Window-to-Viewport mode
    modeCombo->setCurrentIndex(static_cast<int>(ClippingWorkspace::Mode::WindowToViewport));
    QVERIFY(ws->hasValidTrace());
    QCOMPARE(playback->stepCount(), 2);
    QTest::mouseClick(btnNext, Qt::LeftButton);
    QCOMPARE(playback->currentStep(), 1);
    QVERIFY(ws->canvas()->viewportWindow().has_value());

    // Point Clipping mode
    modeCombo->setCurrentIndex(static_cast<int>(ClippingWorkspace::Mode::Point));
    QVERIFY(ws->hasValidTrace());
    QCOMPARE(stepTable->rowCount(), 3);
    QVERIFY(ws->pointTrace().accepted);
}

void SmokeTest::examplePresetsIntegration()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    // 1. Rasterization: Line, Circle, Ellipse
    auto* navRaster = window.findChild<QPushButton*>(QStringLiteral("navBtnRasterization"));
    QVERIFY(navRaster != nullptr);
    QTest::mouseClick(navRaster, Qt::LeftButton);
    auto* tabs = window.findChild<QTabWidget*>(QStringLiteral("rasterizationTabs"));
    QVERIFY(tabs != nullptr);

    // 1a. Line Drawing: Lecture Example (2, 1) -> (9, 5) for both DDA & Bresenham
    tabs->setCurrentIndex(0);
    auto* lineWs = qobject_cast<LineDrawingWorkspace*>(tabs->widget(0));
    QVERIFY(lineWs != nullptr);
    auto* lineAlgo = lineWs->findChild<QComboBox*>(QStringLiteral("comboAlgorithm"));
    auto* lineEx = lineWs->findChild<QComboBox*>(QStringLiteral("comboLineExample"));
    auto* x0 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinX0"));
    auto* y0 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinY0"));
    auto* x1 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinX1"));
    auto* y1 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinY1"));
    auto* lineRun = lineWs->findChild<QPushButton*>(QStringLiteral("btnRunAlgorithm"));
    QVERIFY(lineAlgo && lineEx && x0 && y0 && x1 && y1 && lineRun);
    QCOMPARE(lineEx->currentIndex(), 0);
    x0->setValue(0);
    QCOMPARE(lineEx->currentIndex(), 1); // Custom
    QVERIFY(!lineWs->hasValidTrace());

    // Select Lecture Example with DDA, verify no auto-run, then run DDA
    lineAlgo->setCurrentIndex(0); // DDA
    lineEx->setCurrentIndex(0); // Lecture Example
    QVERIFY(!lineWs->hasValidTrace());
    QCOMPARE(lineWs->selectedAlgorithm(), LineAlgorithm::DDA);
    QCOMPARE(x0->value(), 2);
    QCOMPARE(y0->value(), 1);
    QCOMPARE(x1->value(), 9);
    QCOMPARE(y1->value(), 5);
    QTest::mouseClick(lineRun, Qt::LeftButton);
    QVERIFY(lineWs->hasValidTrace());
    QCOMPARE(lineWs->currentTrace().algorithm, LineAlgorithm::DDA);
    QCOMPARE(lineWs->currentTrace().start, (Point2i{2, 1}));
    QCOMPARE(lineWs->currentTrace().end, (Point2i{9, 5}));

    // Switch to Bresenham; loaded Lecture Example parameters remain intact
    lineAlgo->setCurrentIndex(1); // Bresenham
    QVERIFY(!lineWs->hasValidTrace());
    QCOMPARE(lineEx->currentIndex(), 0);
    QCOMPARE(x0->value(), 2);
    QCOMPARE(y0->value(), 1);
    QCOMPARE(x1->value(), 9);
    QCOMPARE(y1->value(), 5);
    QTest::mouseClick(lineRun, Qt::LeftButton);
    QVERIFY(lineWs->hasValidTrace());
    QCOMPARE(lineWs->currentTrace().algorithm, LineAlgorithm::Bresenham);
    QCOMPARE(lineWs->currentTrace().start, (Point2i{2, 1}));
    QCOMPARE(lineWs->currentTrace().end, (Point2i{9, 5}));

    // 1b. Circle Drawing: Lecture (0,0,5), Standard (0,0,8), Off-Center (3,-2,5) across all 5 algos
    tabs->setCurrentIndex(1);
    auto* circleWs = qobject_cast<CircleDrawingWorkspace*>(tabs->widget(1));
    QVERIFY(circleWs != nullptr);
    auto* circleAlgo = circleWs->findChild<QComboBox*>(QStringLiteral("comboCircleAlgorithm"));
    auto* circleEx = circleWs->findChild<QComboBox*>(QStringLiteral("comboCircleExample"));
    auto* cXc = circleWs->findChild<QSpinBox*>(QStringLiteral("spinCircleXc"));
    auto* cYc = circleWs->findChild<QSpinBox*>(QStringLiteral("spinCircleYc"));
    auto* cR = circleWs->findChild<QSpinBox*>(QStringLiteral("spinCircleRadius"));
    auto* circleRun = circleWs->findChild<QPushButton*>(QStringLiteral("btnRunCircleAlgorithm"));
    QVERIFY(circleAlgo && circleEx && cXc && cYc && cR && circleRun);

    const struct { int idx; int xc; int yc; int r; } circleCases[] = {
        {0, 0, 0, 5},
        {2, 3, -2, 5},
        {1, 0, 0, 8}
    };
    for (const auto& c : circleCases) {
        circleEx->setCurrentIndex(c.idx);
        QVERIFY(!circleWs->hasValidTrace());
        QCOMPARE(cXc->value(), c.xc);
        QCOMPARE(cYc->value(), c.yc);
        QCOMPARE(cR->value(), c.r);
    }
    circleEx->setCurrentIndex(2); // Off-Center Circle (3, -2), r=5
    for (int a = 0; a < 5; ++a) {
        circleAlgo->setCurrentIndex(a);
        QVERIFY(!circleWs->hasValidTrace());
        QTest::mouseClick(circleRun, Qt::LeftButton);
        QVERIFY(circleWs->hasValidTrace());
        QCOMPARE(circleWs->currentTrace().center, (Point2i{3, -2}));
        QCOMPARE(circleWs->currentTrace().radius, 5);
    }

    // 1c. Ellipse Drawing: Lecture Midpoint (0,0,6,4) & Standard (0,0,8,5) across all 4 algos
    tabs->setCurrentIndex(2);
    auto* ellipseWs = qobject_cast<EllipseDrawingWorkspace*>(tabs->widget(2));
    QVERIFY(ellipseWs != nullptr);
    auto* ellAlgo = ellipseWs->findChild<QComboBox*>(QStringLiteral("comboEllipseAlgorithm"));
    auto* ellEx = ellipseWs->findChild<QComboBox*>(QStringLiteral("comboEllipseExample"));
    auto* eXc = ellipseWs->findChild<QSpinBox*>(QStringLiteral("spinEllipseXc"));
    auto* eYc = ellipseWs->findChild<QSpinBox*>(QStringLiteral("spinEllipseYc"));
    auto* eRx = ellipseWs->findChild<QSpinBox*>(QStringLiteral("spinEllipseRx"));
    auto* eRy = ellipseWs->findChild<QSpinBox*>(QStringLiteral("spinEllipseRy"));
    auto* ellRun = ellipseWs->findChild<QPushButton*>(QStringLiteral("btnRunEllipseAlgorithm"));
    QVERIFY(ellAlgo && ellEx && eXc && eYc && eRx && eRy && ellRun);

    ellEx->setCurrentIndex(0); // Lecture Midpoint Example (0,0,6,4)
    QVERIFY(!ellipseWs->hasValidTrace());
    QCOMPARE(eXc->value(), 0);
    QCOMPARE(eYc->value(), 0);
    QCOMPARE(eRx->value(), 6);
    QCOMPARE(eRy->value(), 4);
    for (int a = 0; a < 4; ++a) {
        ellAlgo->setCurrentIndex(a);
        QVERIFY(!ellipseWs->hasValidTrace());
        QTest::mouseClick(ellRun, Qt::LeftButton);
        QVERIFY(ellipseWs->hasValidTrace());
        QCOMPARE(ellipseWs->currentTrace().rx, 6);
        QCOMPARE(ellipseWs->currentTrace().ry, 4);
    }

    // 2. Transformations: all 8 presets replace queue cleanly and run accurately
    auto* navTrans = window.findChild<QPushButton*>(QStringLiteral("navBtnTransformations"));
    QVERIFY(navTrans != nullptr);
    QTest::mouseClick(navTrans, Qt::LeftButton);
    auto* transWs = window.findChild<TransformWorkspace*>(QStringLiteral("transformWorkspace"));
    QVERIFY(transWs != nullptr);
    auto* transEx = transWs->findChild<QComboBox*>(QStringLiteral("comboTransformExample"));
    auto* opList = transWs->operationListWidget();
    auto* transRun = transWs->findChild<QPushButton*>(QStringLiteral("btnRunTransform"));
    QVERIFY(transEx && opList && transRun);
    QCOMPARE(opList->count(), 0);

    const struct {
        int index;
        const char* expectedLabel;
        TransformType type;
        Matrix3x3 expectedMatrix;
    } singleTransformCases[] = {
        {0, "1. Translate (2, 3)", TransformType::Translation, makeTranslationMatrix(2.0, 3.0)},
        {1, "1. Scale (2, 1.50)", TransformType::Scaling, makeScalingMatrix(2.0, 1.5)},
        {2, "1. Rotate 90° @ (0, 0)", TransformType::Rotation, makeRotationMatrix(90.0)},
        {3, "1. Rotate 90° @ (2, -1)", TransformType::Rotation, makePivotRotationMatrix(90.0, {2.0, -1.0})},
        {4, "1. Reflect (X-axis)", TransformType::Reflection, makeReflectionMatrix(ReflectionAxis::XAxis)},
        {5, "1. Shear X (1)", TransformType::Shearing, makeHorizontalShearMatrix(1.0)},
        {6, "1. Shear Y (1)", TransformType::Shearing, makeVerticalShearMatrix(1.0)},
    };

    for (const auto& tc : singleTransformCases) {
        transEx->setCurrentIndex(tc.index);
        QVERIFY(!transWs->hasValidTrace());
        QCOMPARE(opList->count(), 1);
        QCOMPARE(opList->item(0)->text(), QString::fromUtf8(tc.expectedLabel));

        QTest::mouseClick(transRun, Qt::LeftButton);
        QVERIFY(transWs->hasValidTrace());
        QCOMPARE(transWs->currentTrace().stepCount(), 2);
        const TransformStep& step = transWs->currentTrace().steps[1];
        QVERIFY(step.operation.has_value());
        QCOMPARE(step.operation->type, tc.type);
        QVERIFY(matrixApproxEqual(step.appliedMatrix, tc.expectedMatrix));

        if (tc.index == 0) {
            QVERIFY(approxEqual(step.operation->tx, 2.0) && approxEqual(step.operation->ty, 3.0));
        } else if (tc.index == 1) {
            QVERIFY(approxEqual(step.operation->sx, 2.0) && approxEqual(step.operation->sy, 1.5));
        } else if (tc.index == 2) {
            QVERIFY(approxEqual(step.operation->angleDegrees, 90.0));
            QVERIFY(pointApproxEqual(step.operation->pivot, {0.0, 0.0}));
        } else if (tc.index == 3) {
            QVERIFY(approxEqual(step.operation->angleDegrees, 90.0));
            QVERIFY(pointApproxEqual(step.operation->pivot, {2.0, -1.0}));
        } else if (tc.index == 4) {
            QCOMPARE(step.operation->reflectionAxis, ReflectionAxis::XAxis);
        } else if (tc.index == 5) {
            QCOMPARE(step.operation->shearAxis, ShearAxis::Horizontal);
            QVERIFY(approxEqual(step.operation->shearFactor, 1.0));
        } else if (tc.index == 6) {
            QCOMPARE(step.operation->shearAxis, ShearAxis::Vertical);
            QVERIFY(approxEqual(step.operation->shearFactor, 1.0));
        }
    }

    // Composite Transformation: 3 distinct operations replacing previous queue
    transEx->setCurrentIndex(7);
    QVERIFY(!transWs->hasValidTrace());
    QCOMPARE(opList->count(), 3);
    QCOMPARE(opList->item(0)->text(), QStringLiteral("1. Scale (1.50, 2)"));
    QCOMPARE(opList->item(1)->text(), QStringLiteral("2. Rotate 90° @ (0, 0)"));
    QCOMPARE(opList->item(2)->text(), QStringLiteral("3. Translate (3, -1)"));
    // Switching away and back does not append duplicates
    transEx->setCurrentIndex(0);
    QCOMPARE(opList->count(), 1);
    transEx->setCurrentIndex(7);
    QCOMPARE(opList->count(), 3);
    QTest::mouseClick(transRun, Qt::LeftButton);
    QVERIFY(transWs->hasValidTrace());
    QCOMPARE(transWs->currentTrace().stepCount(), 4);
    const Matrix3x3 expectedComposite = multiplyMatrices(
        makeTranslationMatrix(3.0, -1.0),
        multiplyMatrices(makeRotationMatrix(90.0), makeScalingMatrix(1.5, 2.0)));
    QVERIFY(matrixApproxEqual(transWs->currentTrace().steps.back().compositeMatrix, expectedComposite));

    // 3. Clipping: Point Clipping & Line Clipping examples
    auto* navClip = window.findChild<QPushButton*>(QStringLiteral("navBtnClipping"));
    QVERIFY(navClip != nullptr);
    QTest::mouseClick(navClip, Qt::LeftButton);
    auto* clipWs = window.findChild<ClippingWorkspace*>();
    QVERIFY(clipWs != nullptr);
    auto* ptEx = clipWs->findChild<QComboBox*>(QStringLiteral("comboPointClipExample"));
    auto* lnEx = clipWs->findChild<QComboBox*>(QStringLiteral("comboLineClipExample"));
    auto* clipLineAlgo = clipWs->findChild<QComboBox*>(QStringLiteral("comboLineClipAlgo"));
    auto* clipRun = clipWs->findChild<QPushButton*>(QStringLiteral("btnRunClipping"));
    QVERIFY(ptEx && lnEx && clipLineAlgo && clipRun);

    // Line presets on both Cohen-Sutherland & Liang-Barsky
    const bool lineAccepted[] = {true, true, false};
    const int lineOrder[] = {1, 2, 0}; // Trivial Accept, Trivial Reject, Crossing Segment
    for (int algoIdx = 0; algoIdx < 2; ++algoIdx) {
        clipLineAlgo->setCurrentIndex(algoIdx);
        for (int exIdx : lineOrder) {
            lnEx->setCurrentIndex(exIdx);
            QVERIFY(!clipWs->hasValidTrace());
            QTest::mouseClick(clipRun, Qt::LeftButton);
            QVERIFY(clipWs->hasValidTrace());
            QCOMPARE(clipWs->lineTrace().accepted, lineAccepted[exIdx]);
        }
    }

    // Point presets: Outside, Boundary, Inside (starting from Inside on mode switch)
    clipWs->setMode(static_cast<int>(ClippingWorkspace::Mode::Point));
    const bool ptAccepted[] = {true, false, true};
    const int ptOrder[] = {1, 2, 0};
    for (int exIdx : ptOrder) {
        ptEx->setCurrentIndex(exIdx);
        QVERIFY(!clipWs->hasValidTrace());
        QTest::mouseClick(clipRun, Qt::LeftButton);
        QVERIFY(clipWs->hasValidTrace());
        QCOMPARE(clipWs->pointTrace().accepted, ptAccepted[exIdx]);
    }
}

void SmokeTest::explanationsAndStepNumbering()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    // 1. Line Drawing: 1-based step label matches PlaybackBar + DDA formula & Bresenham integer rule
    auto* navRaster = window.findChild<QPushButton*>(QStringLiteral("navBtnRasterization"));
    QVERIFY(navRaster != nullptr);
    QTest::mouseClick(navRaster, Qt::LeftButton);
    auto* tabs = window.findChild<QTabWidget*>(QStringLiteral("rasterizationTabs"));
    QVERIFY(tabs != nullptr);

    auto* lineWs = qobject_cast<LineDrawingWorkspace*>(tabs->widget(0));
    QVERIFY(lineWs != nullptr);
    auto* lineStepLbl = lineWs->findChild<QLabel*>(QStringLiteral("lblStepValue"));
    auto* linePbLbl = lineWs->playbackBar()->findChild<QLabel*>(QStringLiteral("lblStepCounter"));
    auto* lineExp = lineWs->findChild<QLabel*>(QStringLiteral("lblStepExplanation"));
    QVERIFY(lineStepLbl && linePbLbl && lineExp);
    QCOMPARE(lineStepLbl->text(), QStringLiteral("Step 1 / 8"));
    QCOMPARE(linePbLbl->text(), QStringLiteral("Step 1 / 8"));
    QCOMPARE(lineWs->stepTable()->item(0, 0)->text(), QStringLiteral("1"));
    QCOMPARE(lineWs->stepTable()->item(7, 0)->text(), QStringLiteral("8"));
    QVERIFY(lineExp->text().contains(QStringLiteral("steps = max(|dx|, |dy|)")));

    lineWs->playbackBar()->nextStep();
    QCOMPARE(lineStepLbl->text(), QStringLiteral("Step 2 / 8"));
    QCOMPARE(linePbLbl->text(), QStringLiteral("Step 2 / 8"));
    QCOMPARE(lineWs->stepTable()->currentRow(), 1);

    // 2. Circle Drawing: Midpoint p0=1-r, Bresenham d0=3-2r distinction, Incremental Polar recurrence
    tabs->setCurrentIndex(1);
    auto* circleWs = qobject_cast<CircleDrawingWorkspace*>(tabs->widget(1));
    QVERIFY(circleWs != nullptr);
    auto* circleAlgo = circleWs->findChild<QComboBox*>(QStringLiteral("comboCircleAlgorithm"));
    auto* circleRun = circleWs->findChild<QPushButton*>(QStringLiteral("btnRunCircleAlgorithm"));
    auto* circleExp = circleWs->findChild<QLabel*>(QStringLiteral("lblStepExplanation"));
    QVERIFY(circleAlgo && circleRun && circleExp);
    QCOMPARE(circleWs->stepTable()->item(0, 0)->text(), QStringLiteral("1"));
    QVERIFY(circleExp->text().contains(QStringLiteral("p0 = 1 - r")));

    circleAlgo->setCurrentIndex(4); // Bresenham
    QTest::mouseClick(circleRun, Qt::LeftButton);
    QVERIFY(circleExp->text().contains(QStringLiteral("d0 = 3 - 2r")));

    circleAlgo->setCurrentIndex(2); // Incremental Polar
    QTest::mouseClick(circleRun, Qt::LeftButton);
    QVERIFY(circleExp->text().contains(QStringLiteral("cos(Δθ)")));

    // 3. Ellipse Drawing: Midpoint Lecture (6, 4) Region 1, transition, Region 2 & 1-based numbering
    tabs->setCurrentIndex(2);
    auto* ellWs = qobject_cast<EllipseDrawingWorkspace*>(tabs->widget(2));
    QVERIFY(ellWs != nullptr);
    auto* ellEx = ellWs->findChild<QComboBox*>(QStringLiteral("comboEllipseExample"));
    auto* ellRun = ellWs->findChild<QPushButton*>(QStringLiteral("btnRunEllipseAlgorithm"));
    auto* ellExp = ellWs->findChild<QLabel*>(QStringLiteral("lblStepExplanation"));
    QVERIFY(ellEx && ellRun && ellExp);
    ellEx->setCurrentIndex(0); // Lecture Midpoint Example (rx=6, ry=4)
    QTest::mouseClick(ellRun, Qt::LeftButton);
    QCOMPARE(ellWs->stepTable()->item(0, 0)->text(), QStringLiteral("1"));
    QVERIFY(ellExp->text().contains(QStringLiteral("p1_0 = ry^2 - rx^2*ry + 0.25*rx^2 = -119")));
    ellWs->stepTable()->selectRow(4); // Last Region 1 step -> transition note
    QApplication::processEvents();
    QVERIFY(ellExp->text().contains(QStringLiteral("2*ry^2*x >= 2*rx^2*y")));
    QVERIFY(ellExp->text().contains(QStringLiteral("-56")));
    ellWs->stepTable()->selectRow(5); // First Region 2 step
    QApplication::processEvents();
    QVERIFY(ellExp->text().contains(QStringLiteral("Entered Region 2")));

    // 4. Transformations: Reflection axis naming + Composite notation + 1-based steps
    auto* navTrans = window.findChild<QPushButton*>(QStringLiteral("navBtnTransformations"));
    QVERIFY(navTrans != nullptr);
    QTest::mouseClick(navTrans, Qt::LeftButton);
    auto* transWs = window.findChild<TransformWorkspace*>(QStringLiteral("transformWorkspace"));
    QVERIFY(transWs != nullptr);
    auto* transEx = transWs->findChild<QComboBox*>(QStringLiteral("comboTransformExample"));
    auto* transRun = transWs->findChild<QPushButton*>(QStringLiteral("btnRunTransform"));
    auto* transExp = transWs->findChild<QLabel*>(QStringLiteral("lblStepExplanation"));
    auto* transStepLbl = transWs->findChild<QLabel*>(QStringLiteral("lblTransformStepValue"));
    QVERIFY(transEx && transRun && transExp && transStepLbl);

    transEx->setCurrentIndex(4); // Reflection
    QTest::mouseClick(transRun, Qt::LeftButton);
    QCOMPARE(transStepLbl->text(), QStringLiteral("Step 1 / 2"));
    transWs->playbackBar()->nextStep();
    QCOMPARE(transStepLbl->text(), QStringLiteral("Step 2 / 2"));
    QVERIFY(transExp->text().contains(QStringLiteral("X-axis")));
    QVERIFY(transExp->text().contains(QStringLiteral("M_X")));

    // 5. Clipping & Viewing: Cohen-Sutherland endpoint, Liang-Barsky distinct cases,
    //    Sutherland-Hodgman boundary format, Point X ∧ Y, and Window-to-Viewport "World Window"
    auto* navClip = window.findChild<QPushButton*>(QStringLiteral("navBtnClipping"));
    QVERIFY(navClip != nullptr);
    QTest::mouseClick(navClip, Qt::LeftButton);
    auto* clipWs = window.findChild<ClippingWorkspace*>();
    QVERIFY(clipWs != nullptr);
    auto* clipWinCard = clipWs->findChild<QFrame*>(QStringLiteral("clipWindowCard"));
    QVERIFY(clipWinCard != nullptr);
    auto* clipWinHeading = clipWinCard->findChild<QLabel*>(QStringLiteral("panelHeading"));
    auto* clipExp = clipWs->findChild<QLabel*>(QStringLiteral("lblStepExplanation"));
    auto* clipAlgo = clipWs->findChild<QComboBox*>(QStringLiteral("comboLineClipAlgo"));
    auto* clipRun = clipWs->findChild<QPushButton*>(QStringLiteral("btnRunClipping"));
    QVERIFY(clipWinHeading && clipExp && clipAlgo && clipRun);

    QCOMPARE(clipWinHeading->text(), QStringLiteral("Clipping Window"));
    QCOMPARE(clipWs->stepTable()->item(0, 0)->text(), QStringLiteral("1"));
    clipWs->playbackBar()->nextStep();
    QVERIFY(clipExp->text().contains(QStringLiteral("replaced endpoint P1")));

    // Liang-Barsky parallel outside rejection vs tEnter > tLeave rejection
    clipAlgo->setCurrentIndex(1); // Liang-Barsky
    auto* x1 = clipWs->findChild<QDoubleSpinBox*>(QStringLiteral("spinClipX1"));
    auto* y1 = clipWs->findChild<QDoubleSpinBox*>(QStringLiteral("spinClipY1"));
    auto* x2 = clipWs->findChild<QDoubleSpinBox*>(QStringLiteral("spinClipX2"));
    auto* y2 = clipWs->findChild<QDoubleSpinBox*>(QStringLiteral("spinClipY2"));
    QVERIFY(x1 && y1 && x2 && y2);
    x1->setValue(-7.0); y1->setValue(0.0); x2->setValue(-7.0); y2->setValue(4.0);
    QTest::mouseClick(clipRun, Qt::LeftButton);
    clipWs->playbackBar()->setCurrentStep(clipWs->stepTable()->rowCount() - 1);
    QVERIFY(clipExp->text().contains(QStringLiteral("parallel")));
    QVERIFY(clipExp->text().contains(QStringLiteral("< 0")));

    // tEnter > tLeave rejection (diagonal passing strictly outside top-left corner)
    x1->setValue(-8.0); y1->setValue(3.0); x2->setValue(-2.0); y2->setValue(9.0);
    QTest::mouseClick(clipRun, Qt::LeftButton);
    clipWs->playbackBar()->setCurrentStep(clipWs->stepTable()->rowCount() - 1);
    QVERIFY(clipExp->text().contains(QStringLiteral("entering parameter exceeds leaving parameter")));

    // Polygon Clipping: Step 2 — Left boundary (x = -5)
    clipWs->setMode(static_cast<int>(ClippingWorkspace::Mode::Polygon));
    QCOMPARE(clipWinHeading->text(), QStringLiteral("Clipping Window"));
    QCOMPARE(clipWs->stepTable()->item(0, 0)->text(), QStringLiteral("1"));
    clipWs->playbackBar()->nextStep();
    QVERIFY(clipExp->text().contains(QStringLiteral("Step 2 — Left boundary (x = -5)")));

    // Point Clipping: X ∧ Y
    clipWs->setMode(static_cast<int>(ClippingWorkspace::Mode::Point));
    QCOMPARE(clipWinHeading->text(), QStringLiteral("Clipping Window"));
    QCOMPARE(clipWs->stepTable()->item(2, 1)->text(), QStringLiteral("X ∧ Y"));

    // Window-to-Viewport: World Window title + coefficient derivation + 1-based rows
    clipWs->setMode(static_cast<int>(ClippingWorkspace::Mode::WindowToViewport));
    QCOMPARE(clipWinHeading->text(), QStringLiteral("World Window"));
    QCOMPARE(clipWs->stepTable()->item(0, 0)->text(), QStringLiteral("1"));
    QCOMPARE(clipWs->stepTable()->item(1, 0)->text(), QStringLiteral("2"));
    clipWs->playbackBar()->nextStep();
    QVERIFY(clipExp->text().contains(QStringLiteral("tx = xv_min - sx*xw_min")));
}

void SmokeTest::clippingTableSelectionSync()
{
    MainWindow window;
    window.resize(1468, 972);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* navClip = window.findChild<QPushButton*>(QStringLiteral("navBtnClipping"));
    QVERIFY(navClip != nullptr);
    QTest::mouseClick(navClip, Qt::LeftButton);

    auto* clipWs = window.findChild<ClippingWorkspace*>();
    QVERIFY(clipWs != nullptr);
    QTableWidget* table = clipWs->stepTable();
    PlaybackBar* playback = clipWs->playbackBar();
    CanvasWidget* canvas = clipWs->canvas();
    auto* clipExp = clipWs->findChild<QLabel*>(QStringLiteral("lblStepExplanation"));
    auto* pbCounter = playback->findChild<QLabel*>(QStringLiteral("lblStepCounter"));
    auto* clipAlgo = clipWs->findChild<QComboBox*>(QStringLiteral("comboLineClipAlgo"));
    QVERIFY(table && playback && canvas && clipExp && pbCounter && clipAlgo);

    auto clickRow = [table](int row) {
        const QModelIndex idx = table->model()->index(row, 0);
        const QPoint center = table->visualRect(idx).center();
        QTest::mouseClick(table->viewport(), Qt::LeftButton, Qt::NoModifier, center);
    };

    // 1. Cohen-Sutherland: mouse selection (no duplicate stepChanged!) + keyboard Down/Up + Canvas sync
    QCOMPARE(clipWs->currentMode(), ClippingWorkspace::Mode::Line);
    QCOMPARE(clipWs->currentLineAlgorithm(), ClipAlgorithm::CohenSutherland);
    QCOMPARE(table->rowCount(), 4);
    QCOMPARE(playback->currentStep(), 0);
    QCOMPARE(table->currentRow(), 0);

    QSignalSpy csSpy(playback, &PlaybackBar::stepChanged);
    clickRow(2);
    QCOMPARE(csSpy.count(), 1);
    QCOMPARE(playback->currentStep(), 2);
    QCOMPARE(table->currentRow(), 2);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 3 / 4"));
    QVERIFY(clipExp->text().startsWith(QStringLiteral("Step 3:")));
    QVERIFY(canvas->highlightPoint().has_value());
    QVERIFY(pointApproxEqual(*canvas->highlightPoint(), *clipWs->lineTrace().steps[2].intersection));

    table->setFocus();
    QTest::keyClick(table, Qt::Key_Down);
    QCOMPARE(csSpy.count(), 2);
    QCOMPARE(playback->currentStep(), 3);
    QCOMPARE(table->currentRow(), 3);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 4 / 4"));
    QVERIFY(clipExp->text().startsWith(QStringLiteral("Step 4:")));

    QTest::keyClick(table, Qt::Key_Up);
    QCOMPARE(csSpy.count(), 3);
    QCOMPARE(playback->currentStep(), 2);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 3 / 4"));

    QTest::keyClick(table, Qt::Key_Up);
    QCOMPARE(csSpy.count(), 4);
    QCOMPARE(playback->currentStep(), 1);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 2 / 4"));
    QVERIFY(clipExp->text().contains(QStringLiteral("replaced endpoint P1")));

    // 2. Liang-Barsky: mouse click and keyboard navigation
    clipAlgo->setCurrentIndex(1);
    QCOMPARE(table->rowCount(), 6);
    QSignalSpy lbSpy(playback, &PlaybackBar::stepChanged);
    clickRow(2);
    QCOMPARE(lbSpy.count(), 1);
    QCOMPARE(playback->currentStep(), 2);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 3 / 6"));
    QVERIFY(clipExp->text().startsWith(QStringLiteral("Step 3 (Right")));

    table->setFocus();
    QTest::keyClick(table, Qt::Key_Down);
    QCOMPARE(lbSpy.count(), 2);
    QCOMPARE(playback->currentStep(), 3);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 4 / 6"));
    QVERIFY(clipExp->text().startsWith(QStringLiteral("Step 4 (Bottom")));

    // 3. Polygon Clipping: mouse selection + keyboard Down/Up + Canvas output polygon sync
    clipWs->setMode(static_cast<int>(ClippingWorkspace::Mode::Polygon));
    QCOMPARE(table->rowCount(), 5);
    QSignalSpy polySpy(playback, &PlaybackBar::stepChanged);
    clickRow(1);
    QCOMPARE(polySpy.count(), 1);
    QCOMPARE(playback->currentStep(), 1);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 2 / 5"));
    QVERIFY(clipExp->text().startsWith(QStringLiteral("Step 2 — Left boundary")));
    QCOMPARE(canvas->transformedPolygon().size(), clipWs->polygonTrace().steps[1].outputPolygon.size());

    table->setFocus();
    QTest::keyClick(table, Qt::Key_Down);
    QCOMPARE(polySpy.count(), 2);
    QCOMPARE(playback->currentStep(), 2);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 3 / 5"));
    QVERIFY(clipExp->text().startsWith(QStringLiteral("Step 3 — Right boundary")));
    QCOMPARE(canvas->transformedPolygon().size(), clipWs->polygonTrace().steps[2].outputPolygon.size());

    // 4. PlaybackBar Next followed immediately by Key_Down keeps keyboard cursor synchronized
    playback->restart();
    playback->nextStep();
    QCOMPARE(playback->currentStep(), 1);
    QCOMPARE(table->currentRow(), 1);
    table->setFocus();
    QTest::keyClick(table, Qt::Key_Down);
    QCOMPARE(playback->currentStep(), 2);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 3 / 5"));

    // 5. Window-to-Viewport: keyboard Down advances from Step 1 to Step 2
    clipWs->setMode(static_cast<int>(ClippingWorkspace::Mode::WindowToViewport));
    QCOMPARE(table->rowCount(), 2);
    table->setFocus();
    QTest::keyClick(table, Qt::Key_Down);
    QCOMPARE(playback->currentStep(), 1);
    QCOMPARE(pbCounter->text(), QStringLiteral("Step 2 / 2"));
}

void SmokeTest::learningAnalysisPageIntegration()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* navLearn = window.findChild<QPushButton*>(QStringLiteral("navBtnLearningAnalysis"));
    auto* headerTitle = window.findChild<QLabel*>(QStringLiteral("headerTitle"));
    QVERIFY(navLearn && headerTitle);
    QTest::mouseClick(navLearn, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::LearningAnalysis);
    QCOMPARE(headerTitle->text(), QStringLiteral("Learning & Analysis"));

    auto* learningPage = window.findChild<LearningPage*>(QStringLiteral("learningPage"));
    QVERIFY(learningPage != nullptr);
    QVERIFY(window.findChild<QFrame*>(QStringLiteral("placeholderCard")) == nullptr);

    QTabWidget* tabs = learningPage->tabs();
    QVERIFY(tabs != nullptr);
    QCOMPARE(tabs->count(), 3);
    QCOMPARE(tabs->tabText(0), QStringLiteral("Quick Start"));
    QCOMPARE(tabs->tabText(1), QStringLiteral("Algorithm Reference"));
    QCOMPARE(tabs->tabText(2), QStringLiteral("About"));

    auto collectTabText = [](QWidget* tabRoot) {
        QStringList parts;
        const auto labels = tabRoot->findChildren<QLabel*>();
        for (const QLabel* lbl : labels) {
            parts << lbl->text();
        }
        return parts.join(QLatin1Char('\n'));
    };

    // Tab 0: Quick Start
    tabs->setCurrentIndex(0);
    auto* quickRoot = learningPage->findChild<QWidget*>(QStringLiteral("learningQuickStartTab"));
    QVERIFY(quickRoot != nullptr);
    const QString quickText = collectTabText(quickRoot);
    QVERIFY(quickText.contains(QStringLiteral("Rasterization Lab")));
    QVERIFY(quickText.contains(QStringLiteral("Transformations Lab")));
    QVERIFY(quickText.contains(QStringLiteral("Clipping Lab")));
    QVERIFY(quickText.contains(QStringLiteral("does not run the algorithm automatically")));
    QVERIFY(quickText.contains(QStringLiteral("Run Algorithm")));
    QVERIFY(quickText.contains(QStringLiteral("Restart")));
    QVERIFY(quickText.contains(QStringLiteral("Previous")));
    QVERIFY(quickText.contains(QStringLiteral("Play")));
    QVERIFY(quickText.contains(QStringLiteral("Next")));
    QVERIFY(quickText.contains(QStringLiteral("Speed control")));
    QVERIFY(quickText.contains(QStringLiteral("Step 2 / 8")));

    // Tab 1: Algorithm Reference
    tabs->setCurrentIndex(1);
    auto* refRoot = learningPage->findChild<QWidget*>(QStringLiteral("learningReferenceTab"));
    QVERIFY(refRoot != nullptr);
    const QString refText = collectTabText(refRoot);
    const char* requiredTerms[] = {
        "DDA",
        "Bresenham",
        "Direct Cartesian",
        "Polar",
        "Incremental Polar",
        "Midpoint",
        "Translation",
        "Scaling",
        "Rotation",
        "Arbitrary-Pivot Rotation",
        "Reflection",
        "Shearing",
        "Composite Transformations",
        "M_total = Mn × ... × M2 × M1",
        "Point Clipping",
        "Cohen–Sutherland",
        "Liang–Barsky",
        "Sutherland–Hodgman",
        "Window-to-Viewport Mapping"
    };
    for (const char* term : requiredTerms) {
        QVERIFY2(refText.contains(QString::fromUtf8(term)), term);
    }

    // Tab 2: About
    tabs->setCurrentIndex(2);
    auto* appNameLbl = learningPage->findChild<QLabel*>(QStringLiteral("lblAboutAppName"));
    auto* subtitleLbl = learningPage->findChild<QLabel*>(QStringLiteral("lblAboutSubtitle"));
    auto* versionLbl = learningPage->findChild<QLabel*>(QStringLiteral("lblAboutVersion"));
    auto* cppLbl = learningPage->findChild<QLabel*>(QStringLiteral("lblAboutCpp"));
    auto* qtLbl = learningPage->findChild<QLabel*>(QStringLiteral("lblAboutQt"));
    auto* buildLbl = learningPage->findChild<QLabel*>(QStringLiteral("lblAboutBuild"));
    QVERIFY(appNameLbl && subtitleLbl && versionLbl && cppLbl && qtLbl && buildLbl);
    QCOMPARE(appNameLbl->text(), QStringLiteral("GRAPHICS LAB"));
    QCOMPARE(subtitleLbl->text(), QStringLiteral("Interactive Computer Graphics Laboratory"));
    QCOMPARE(versionLbl->text(), QStringLiteral("0.1.0"));
    QCOMPARE(cppLbl->text(), QStringLiteral("C++17"));
    QCOMPARE(qtLbl->text(), QStringLiteral("Qt 6 Widgets"));
    QCOMPARE(buildLbl->text(), QStringLiteral("CMake"));

    // Back to Dashboard & verify other workspaces remain accessible
    auto* backBtn = learningPage->findChild<QPushButton*>(QStringLiteral("secondaryActionButton"));
    QVERIFY(backBtn != nullptr);
    QTest::mouseClick(backBtn, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Dashboard);

    auto* navRaster = window.findChild<QPushButton*>(QStringLiteral("navBtnRasterization"));
    QVERIFY(navRaster != nullptr);
    QTest::mouseClick(navRaster, Qt::LeftButton);
    QCOMPARE(window.currentPage(), MainWindow::PageId::Rasterization);
}

void SmokeTest::localizationStartupAndPersistence()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString iniPath = tempDir.filePath(QStringLiteral("test_settings.ini"));

    // 1. No saved preference -> defaults to English LTR
    {
        Localization loc(iniPath);
        QCOMPARE(loc.savedLanguage(), QStringLiteral("en"));
        QVERIFY(loc.initializeFromSettings());
        QCOMPARE(loc.currentLanguage(), QStringLiteral("en"));
        QCOMPARE(QApplication::layoutDirection(), Qt::LeftToRight);
    }

    // 2. Unknown saved value -> falls back safely to English LTR
    {
        QSettings s(iniPath, QSettings::IniFormat);
        s.setValue(Localization::kSettingsKey, QStringLiteral("zz_ZZ"));
        s.sync();

        Localization loc(iniPath);
        QCOMPARE(loc.savedLanguage(), QStringLiteral("en"));
        QVERIFY(loc.initializeFromSettings());
        QCOMPARE(loc.currentLanguage(), QStringLiteral("en"));
        QCOMPARE(QApplication::layoutDirection(), Qt::LeftToRight);
    }

    // 3. Selecting Persian and English through MainWindow UI persists ui/language
    {
        Localization loc(iniPath);
        QVERIFY(loc.initializeFromSettings());
        MainWindow window(&loc);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        auto* langCombo = window.findChild<QComboBox*>(QStringLiteral("comboLanguage"));
        QVERIFY(langCombo != nullptr);
        QCOMPARE(langCombo->currentData().toString(), QStringLiteral("en"));

        const int faIndex = langCombo->findData(QStringLiteral("fa_IR"));
        QVERIFY(faIndex >= 0);
        langCombo->setCurrentIndex(faIndex);
        QApplication::processEvents();

        QCOMPARE(loc.currentLanguage(), QStringLiteral("fa_IR"));
        QSettings verifyPersisted(iniPath, QSettings::IniFormat);
        QCOMPARE(verifyPersisted.value(Localization::kSettingsKey).toString(), QStringLiteral("fa_IR"));
    }

    // 4. Restoring saved fa_IR before MainWindow construction
    {
        Localization loc(iniPath);
        QCOMPARE(loc.savedLanguage(), QStringLiteral("fa_IR"));
        QVERIFY(loc.initializeFromSettings());
        QCOMPARE(loc.currentLanguage(), QStringLiteral("fa_IR"));
        QCOMPARE(QApplication::layoutDirection(), Qt::RightToLeft);

        MainWindow window(&loc);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QVERIFY(window.isRightToLeft());
        auto* langCombo = window.findChild<QComboBox*>(QStringLiteral("comboLanguage"));
        auto* headerTitle = window.findChild<QLabel*>(QStringLiteral("headerTitle"));
        QVERIFY(langCombo && headerTitle);
        QCOMPARE(langCombo->currentData().toString(), QStringLiteral("fa_IR"));
        QCOMPARE(headerTitle->text(), QStringLiteral("داشبورد"));

        // Switch back to English via UI and verify persistence
        const int enIndex = langCombo->findData(QStringLiteral("en"));
        QVERIFY(enIndex >= 0);
        langCombo->setCurrentIndex(enIndex);
        QApplication::processEvents();

        QCOMPARE(loc.currentLanguage(), QStringLiteral("en"));
        QVERIFY(!window.isRightToLeft());
        QCOMPARE(headerTitle->text(), QStringLiteral("Dashboard"));

        QSettings verifyEnglish(iniPath, QSettings::IniFormat);
        QCOMPARE(verifyEnglish.value(Localization::kSettingsKey).toString(), QStringLiteral("en"));
    }

    // 5. Fallback when Persian .qm resource cannot be loaded (and does not overwrite saved en)
    {
        Localization badLoc(iniPath);
        QVERIFY(badLoc.initializeFromSettings());
        badLoc.setTranslationResourcePath(QStringLiteral(":/i18n/missing_fa_IR.qm"));
        QVERIFY(!badLoc.setLanguage(QStringLiteral("fa_IR")));
        QCOMPARE(badLoc.currentLanguage(), QStringLiteral("en"));
        QCOMPARE(QApplication::layoutDirection(), Qt::LeftToRight);

        QSettings verifyFallback(iniPath, QSettings::IniFormat);
        QCOMPARE(verifyFallback.value(Localization::kSettingsKey).toString(), QStringLiteral("en"));
    }
}

void SmokeTest::localizationRuntimeSwitchingAndRealTranslation()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString iniPath = tempDir.filePath(QStringLiteral("switch_settings.ini"));

    Localization loc(iniPath);
    QVERIFY(loc.initializeFromSettings());

    MainWindow window(&loc);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* langCombo = window.findChild<QComboBox*>(QStringLiteral("comboLanguage"));
    auto* langLabel = window.findChild<QLabel*>(QStringLiteral("sidebarLanguageLabel"));
    auto* headerTitle = window.findChild<QLabel*>(QStringLiteral("headerTitle"));
    auto* navLearn = window.findChild<QPushButton*>(QStringLiteral("navBtnLearningAnalysis"));
    auto* navDash = window.findChild<QPushButton*>(QStringLiteral("navBtnDashboard"));
    auto* learningPage = window.findChild<LearningPage*>(QStringLiteral("learningPage"));
    QVERIFY(langCombo && langLabel && headerTitle && navLearn && navDash && learningPage);

    QCOMPARE(langLabel->text(), QStringLiteral("Language:"));
    QCOMPARE(headerTitle->text(), QStringLiteral("Dashboard"));
    QCOMPARE(navLearn->text(), QStringLiteral("Learning && Analysis"));
    QCOMPARE(learningPage->tabs()->tabText(0), QStringLiteral("Quick Start"));

    // Switch to Persian via UI selector
    langCombo->setCurrentIndex(langCombo->findData(QStringLiteral("fa_IR")));
    QApplication::processEvents();

    QVERIFY(window.isRightToLeft());
    QCOMPARE(window.currentPage(), MainWindow::PageId::Dashboard);
    QCOMPARE(langCombo->currentData().toString(), QStringLiteral("fa_IR"));
    QCOMPARE(langLabel->text(), QStringLiteral("زبان:"));
    QCOMPARE(langCombo->itemText(1), QStringLiteral("فارسی"));
    QCOMPARE(headerTitle->text(), QStringLiteral("داشبورد"));
    QCOMPARE(navDash->text(), QStringLiteral("داشبورد"));
    QCOMPARE(navLearn->text(), QStringLiteral("آموزش و تحلیل"));
    QCOMPARE(learningPage->tabs()->tabText(0), QStringLiteral("شروع سریع"));
    QCOMPARE(learningPage->tabs()->tabText(1), QStringLiteral("مرجع الگوریتم‌ها"));
    QCOMPARE(learningPage->tabs()->tabText(2), QStringLiteral("درباره"));

    // Switch back to English via UI selector
    langCombo->setCurrentIndex(langCombo->findData(QStringLiteral("en")));
    QApplication::processEvents();

    QVERIFY(!window.isRightToLeft());
    QCOMPARE(langCombo->currentData().toString(), QStringLiteral("en"));
    QCOMPARE(langLabel->text(), QStringLiteral("Language:"));
    QCOMPARE(headerTitle->text(), QStringLiteral("Dashboard"));
    QCOMPARE(navLearn->text(), QStringLiteral("Learning && Analysis"));
    QCOMPARE(learningPage->tabs()->tabText(0), QStringLiteral("Quick Start"));
}

void SmokeTest::localizationStatePreservationAndDirections()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString iniPath = tempDir.filePath(QStringLiteral("state_settings.ini"));

    Localization loc(iniPath);
    QVERIFY(loc.initializeFromSettings());

    MainWindow window(&loc);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* langCombo = window.findChild<QComboBox*>(QStringLiteral("comboLanguage"));
    auto* rasterTabs = window.findChild<QTabWidget*>(QStringLiteral("rasterizationTabs"));
    auto* lineWs = window.findChild<LineDrawingWorkspace*>(QStringLiteral("lineDrawingWorkspace"));
    auto* circleWs = window.findChild<CircleDrawingWorkspace*>(QStringLiteral("circleDrawingWorkspace"));
    auto* ellipseWs = window.findChild<EllipseDrawingWorkspace*>(QStringLiteral("ellipseDrawingWorkspace"));
    auto* transformWs = window.findChild<TransformWorkspace*>(QStringLiteral("transformWorkspace"));
    auto* clippingWs = window.findChild<ClippingWorkspace*>(QStringLiteral("clippingWorkspace"));
    auto* learningPage = window.findChild<LearningPage*>(QStringLiteral("learningPage"));
    QVERIFY(langCombo && rasterTabs && lineWs && circleWs && ellipseWs && transformWs && clippingWs && learningPage);

    // 1. Configure LineDrawingWorkspace
    auto* lineAlgo = lineWs->findChild<QComboBox*>(QStringLiteral("comboAlgorithm"));
    auto* lineX0 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinX0"));
    auto* lineY0 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinY0"));
    auto* lineX1 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinX1"));
    auto* lineY1 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinY1"));
    QVERIFY(lineAlgo && lineX0 && lineY0 && lineX1 && lineY1);
    lineAlgo->setCurrentIndex(1); // Bresenham
    lineX0->setValue(-3);
    lineY0->setValue(4);
    lineX1->setValue(2);
    lineY1->setValue(-1);
    lineWs->runAlgorithm();
    lineWs->playbackBar()->setCurrentStep(3);
    QVERIFY(lineWs->hasValidTrace());
    QCOMPARE(lineWs->currentStep(), 3);

    // 2. Configure CircleDrawingWorkspace
    auto* circleAlgo = circleWs->findChild<QComboBox*>(QStringLiteral("comboCircleAlgorithm"));
    auto* circleXc = circleWs->findChild<QSpinBox*>(QStringLiteral("spinCircleXc"));
    auto* circleR = circleWs->findChild<QSpinBox*>(QStringLiteral("spinCircleRadius"));
    auto* circleDTheta = circleWs->findChild<QDoubleSpinBox*>(QStringLiteral("spinCircleDeltaTheta"));
    QVERIFY(circleAlgo && circleXc && circleR && circleDTheta);
    circleAlgo->setCurrentIndex(1); // Polar
    circleXc->setValue(2);
    circleR->setValue(6);
    circleDTheta->setValue(15.0);
    circleWs->runAlgorithm();
    circleWs->playbackBar()->setCurrentStep(4);
    QVERIFY(circleWs->hasValidTrace());
    QCOMPARE(circleWs->currentStep(), 4);

    // 3. Configure EllipseDrawingWorkspace
    auto* ellAlgo = ellipseWs->findChild<QComboBox*>(QStringLiteral("comboEllipseAlgorithm"));
    auto* ellRx = ellipseWs->findChild<QSpinBox*>(QStringLiteral("spinEllipseRx"));
    auto* ellRy = ellipseWs->findChild<QSpinBox*>(QStringLiteral("spinEllipseRy"));
    QVERIFY(ellAlgo && ellRx && ellRy);
    ellAlgo->setCurrentIndex(3); // Midpoint
    ellRx->setValue(6);
    ellRy->setValue(4);
    ellipseWs->runAlgorithm();
    ellipseWs->playbackBar()->setCurrentStep(2);
    QVERIFY(ellipseWs->hasValidTrace());
    QCOMPARE(ellipseWs->currentStep(), 2);

    // 4. Configure TransformWorkspace with multi-op queue & active playback
    auto* transExample = transformWs->findChild<QComboBox*>(QStringLiteral("comboTransformExample"));
    QVERIFY(transExample != nullptr);
    transExample->setCurrentIndex(7); // Composite Transformation (3 ops -> 4 steps)
    transformWs->runSequence();
    transformWs->operationListWidget()->setCurrentRow(1);
    transformWs->playbackBar()->setCurrentStep(1);
    QVERIFY(transformWs->hasValidTrace());
    QCOMPARE(transformWs->operationListWidget()->count(), 3);
    QCOMPARE(transformWs->operationListWidget()->currentRow(), 1);
    QCOMPARE(transformWs->currentStep(), 1);

    // 5. Configure ClippingWorkspace
    clippingWs->setMode(static_cast<int>(ClippingWorkspace::Mode::Polygon));
    clippingWs->runClipping();
    clippingWs->playbackBar()->setCurrentStep(2);
    QVERIFY(clippingWs->hasValidTrace());
    QCOMPARE(clippingWs->currentStep(), 2);
    QCOMPARE(clippingWs->stepTable()->currentRow(), 2);

    // 6. Set active tabs and navigation page
    learningPage->tabs()->setCurrentIndex(1);
    rasterTabs->setCurrentIndex(2);
    window.navigateTo(MainWindow::PageId::Transformations);

    // Start active playback on TransformWorkspace to verify timer survives switch
    transformWs->playbackBar()->play();
    QVERIFY(transformWs->playbackBar()->isPlaying());
    auto* transformPlayBtn = transformWs->playbackBar()->findChild<QPushButton*>(QStringLiteral("btnPlayPause"));
    QVERIFY(transformPlayBtn != nullptr);
    QCOMPARE(transformPlayBtn->text(), QStringLiteral("Pause"));

    // Switch English -> Persian
    langCombo->setCurrentIndex(langCombo->findData(QStringLiteral("fa_IR")));
    QApplication::processEvents();

    // Verify active playback survived & translated to Persian
    QVERIFY(transformWs->playbackBar()->isPlaying());
    QCOMPARE(transformPlayBtn->text(), QStringLiteral("توقف"));
    QVERIFY(transformWs->currentStep() >= 1);
    transformWs->playbackBar()->pause();
    const int pausedTransformStep = transformWs->currentStep();

    // Verify navigation and tabs preserved
    QCOMPARE(window.currentPage(), MainWindow::PageId::Transformations);
    QCOMPARE(rasterTabs->currentIndex(), 2);
    QCOMPARE(learningPage->tabs()->currentIndex(), 1);

    // Verify RTL/LTR mathematical invariants under Persian
    QCOMPARE(lineWs->canvas()->layoutDirection(), Qt::LeftToRight);
    QVERIFY(lineWs->canvas()->worldToScreen(Point2d{1.0, 0.0}).x() >
            lineWs->canvas()->worldToScreen(Point2d{0.0, 0.0}).x());
    QVERIFY(lineWs->canvas()->worldToScreen(Point2d{0.0, 1.0}).y() <
            lineWs->canvas()->worldToScreen(Point2d{0.0, 0.0}).y());

    const auto transformMatrices = transformWs->findChildren<QFrame*>(QStringLiteral("matrixPanel"));
    QCOMPARE(transformMatrices.size(), 2);
    for (QFrame* panel : transformMatrices) {
        const auto cells = panel->findChildren<QLabel*>(QStringLiteral("matrixCellLabel"));
        QCOMPARE(cells.size(), 9);
        const int xCol0 = cells[0]->mapToGlobal(QPoint(0, 0)).x();
        const int xCol2 = cells[2]->mapToGlobal(QPoint(0, 0)).x();
        QVERIFY(xCol2 > xCol0);
    }

    QCOMPARE(circleDTheta->locale().decimalPoint(), QChar('.'));
    QVERIFY(learningPage->tabs()->cornerWidget(Qt::TopRightCorner) != nullptr);
    QVERIFY(learningPage->tabs()->cornerWidget(Qt::TopLeftCorner) == nullptr);

    // Verify LearningPage physical return button placement in Persian RTL
    window.navigateTo(MainWindow::PageId::LearningAnalysis);
    QApplication::processEvents();
    auto* backBtn = learningPage->findChild<QPushButton*>(QStringLiteral("secondaryActionButton"));
    QTabBar* learnTabBar = learningPage->tabs()->tabBar();
    QVERIFY(backBtn != nullptr && learnTabBar != nullptr);
    QVERIFY(backBtn->isVisible());
    const int rtlBackRight = backBtn->mapToGlobal(QPoint(backBtn->width(), 0)).x();
    const int rtlTabsLeft = learnTabBar->mapToGlobal(QPoint(0, 0)).x();
    QVERIFY(rtlBackRight <= rtlTabsLeft);
    window.navigateTo(MainWindow::PageId::Transformations);
    QApplication::processEvents();

    // Verify all workspace states survived English -> Persian
    QCOMPARE(lineWs->selectedAlgorithm(), LineAlgorithm::Bresenham);
    QCOMPARE(lineX0->value(), -3);
    QCOMPARE(lineY0->value(), 4);
    QCOMPARE(lineX1->value(), 2);
    QCOMPARE(lineY1->value(), -1);
    QVERIFY(lineWs->hasValidTrace());
    QCOMPARE(lineWs->currentStep(), 3);
    QCOMPARE(lineWs->stepTable()->currentRow(), 3);

    QCOMPARE(circleWs->selectedAlgorithm(), CircleAlgorithm::Polar);
    QCOMPARE(circleXc->value(), 2);
    QCOMPARE(circleR->value(), 6);
    QCOMPARE(circleDTheta->value(), 15.0);
    QVERIFY(circleWs->hasValidTrace());
    QCOMPARE(circleWs->currentStep(), 4);

    QCOMPARE(ellipseWs->selectedAlgorithm(), EllipseAlgorithm::Midpoint);
    QCOMPARE(ellRx->value(), 6);
    QCOMPARE(ellRy->value(), 4);
    QVERIFY(ellipseWs->hasValidTrace());
    QCOMPARE(ellipseWs->currentStep(), 2);

    QCOMPARE(transformWs->operationListWidget()->count(), 3);
    QCOMPARE(transformWs->operationListWidget()->currentRow(), 1);
    QVERIFY(transformWs->hasValidTrace());
    QCOMPARE(transformWs->currentStep(), pausedTransformStep);

    QCOMPARE(clippingWs->currentMode(), ClippingWorkspace::Mode::Polygon);
    QVERIFY(clippingWs->hasValidTrace());
    QCOMPARE(clippingWs->currentStep(), 2);
    QCOMPARE(clippingWs->stepTable()->currentRow(), 2);

    // Switch back Persian -> English
    langCombo->setCurrentIndex(langCombo->findData(QStringLiteral("en")));
    QApplication::processEvents();

    QVERIFY(!window.isRightToLeft());
    QVERIFY(learningPage->tabs()->cornerWidget(Qt::TopRightCorner) != nullptr);
    window.navigateTo(MainWindow::PageId::LearningAnalysis);
    QApplication::processEvents();
    const int ltrBackLeft = backBtn->mapToGlobal(QPoint(0, 0)).x();
    const int ltrTabsRight = learnTabBar->mapToGlobal(QPoint(learnTabBar->width(), 0)).x();
    QVERIFY(ltrBackLeft >= ltrTabsRight);
    window.navigateTo(MainWindow::PageId::Transformations);
    QApplication::processEvents();
    QCOMPARE(window.currentPage(), MainWindow::PageId::Transformations);
    QCOMPARE(lineWs->currentStep(), 3);
    QCOMPARE(circleWs->currentStep(), 4);
    QCOMPARE(ellipseWs->currentStep(), 2);
    QCOMPARE(transformWs->operationListWidget()->currentRow(), 1);
    QCOMPARE(transformWs->currentStep(), pausedTransformStep);
    QCOMPARE(clippingWs->currentStep(), 2);

    // Verify ClippingWorkspace Window-to-Viewport matrix panel stays LTR when visible in Persian
    window.navigateTo(MainWindow::PageId::Clipping);
    clippingWs->setMode(static_cast<int>(ClippingWorkspace::Mode::WindowToViewport));
    langCombo->setCurrentIndex(langCombo->findData(QStringLiteral("fa_IR")));
    QApplication::processEvents();

    auto* clipMatrixPanel = clippingWs->findChild<QFrame*>(QStringLiteral("matrixPanel"));
    QVERIFY(clipMatrixPanel != nullptr);
    QVERIFY(clipMatrixPanel->isVisible());
    const auto clipCells = clipMatrixPanel->findChildren<QLabel*>(QStringLiteral("matrixCellLabel"));
    QCOMPARE(clipCells.size(), 9);
    QVERIFY(clipCells[2]->mapToGlobal(QPoint(0, 0)).x() >
            clipCells[0]->mapToGlobal(QPoint(0, 0)).x());

    // Restore English for any subsequent tests
    langCombo->setCurrentIndex(langCombo->findData(QStringLiteral("en")));
    QApplication::processEvents();
}

void SmokeTest::localizationTranslationCompletenessAndBidi()
{
    QVERIFY(QFile::exists(Localization::kDefaultResourcePath));

    // 1. Verify ltrIsolate spans and zero nested markers
    const QString negIso = Localization::ltrIsolate(QStringLiteral("-5"));
    QVERIFY(negIso.startsWith(QChar(0x2066)));
    QVERIFY(negIso.endsWith(QChar(0x2069)));
    QCOMPARE(negIso.mid(1, negIso.size() - 2), QStringLiteral("-5"));

    const QString coordIso = Localization::ltrIsolate(QStringLiteral("(-3, 4)"));
    QCOMPARE(coordIso, QString(QChar(0x2066)) + QStringLiteral("(-3, 4)") + QString(QChar(0x2069)));

    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString iniPath = tempDir.filePath(QStringLiteral("wp863_bidi.ini"));

    Localization loc(iniPath);
    QVERIFY(loc.initializeFromSettings());
    MainWindow window(&loc);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto* langCombo = window.findChild<QComboBox*>(QStringLiteral("comboLanguage"));
    auto* lineWs = window.findChild<LineDrawingWorkspace*>(QStringLiteral("lineDrawingWorkspace"));
    auto* circleWs = window.findChild<CircleDrawingWorkspace*>(QStringLiteral("circleDrawingWorkspace"));
    auto* ellipseWs = window.findChild<EllipseDrawingWorkspace*>(QStringLiteral("ellipseDrawingWorkspace"));
    auto* transformWs = window.findChild<TransformWorkspace*>(QStringLiteral("transformWorkspace"));
    auto* clippingWs = window.findChild<ClippingWorkspace*>(QStringLiteral("clippingWorkspace"));
    auto* learningPage = window.findChild<LearningPage*>(QStringLiteral("learningPage"));
    QVERIFY(langCombo && lineWs && circleWs && ellipseWs && transformWs && clippingWs && learningPage);

    // Prepare traces with negative values across workspaces in English first
    auto* lineAlgo = lineWs->findChild<QComboBox*>(QStringLiteral("comboAlgorithm"));
    auto* lineX0 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinX0"));
    auto* lineY0 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinY0"));
    auto* lineX1 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinX1"));
    auto* lineY1 = lineWs->findChild<QSpinBox*>(QStringLiteral("spinY1"));
    QVERIFY(lineAlgo && lineX0 && lineY0 && lineX1 && lineY1);
    lineAlgo->setCurrentIndex(1); // Bresenham
    lineX0->setValue(-3);
    lineY0->setValue(4);
    lineX1->setValue(2);
    lineY1->setValue(-1);
    lineWs->runAlgorithm();

    auto* transExample = transformWs->findChild<QComboBox*>(QStringLiteral("comboTransformExample"));
    QVERIFY(transExample != nullptr);
    transExample->setCurrentIndex(7); // Composite (3 ops, includes (3, -1))
    transformWs->runSequence();
    QCOMPARE(transformWs->operationListWidget()->item(0)->text(), QStringLiteral("1. Scale (1.50, 2)"));

    clippingWs->setMode(static_cast<int>(ClippingWorkspace::Mode::Line));
    clippingWs->runClipping();

    // Switch to Persian via UI
    langCombo->setCurrentIndex(langCombo->findData(QStringLiteral("fa_IR")));
    QApplication::processEvents();
    QVERIFY(window.isRightToLeft());

    // 2. Verify cross-context Persian catalog completeness
    QVERIFY(window.windowTitle() != QStringLiteral("GRAPHICS LAB — Interactive Computer Graphics Laboratory"));
    auto* dashOpenRaster = window.findChild<QPushButton*>(QStringLiteral("cardBtnRasterization"));
    QVERIFY(dashOpenRaster != nullptr);
    QCOMPARE(dashOpenRaster->text(), QStringLiteral("ورود به شطرنجی‌سازی"));
    QCOMPARE(QCoreApplication::translate("CanvasWidget", "Window"), QStringLiteral("پنجره"));
    QCOMPARE(QCoreApplication::translate("CanvasWidget", "Viewport"), QStringLiteral("نمای دید"));
    auto* runCircleBtn = circleWs->findChild<QPushButton*>(QStringLiteral("btnRunCircleAlgorithm"));
    auto* runTransformBtn = transformWs->findChild<QPushButton*>(QStringLiteral("btnRunTransform"));
    auto* runClipBtn = clippingWs->findChild<QPushButton*>(QStringLiteral("btnRunClipping"));
    auto* restartBtn = lineWs->playbackBar()->findChild<QPushButton*>(QStringLiteral("btnRestart"));
    auto* ellCol1 = ellipseWs->stepTable()->horizontalHeaderItem(1);
    QVERIFY(runCircleBtn && runTransformBtn && runClipBtn && restartBtn && ellCol1);

    QCOMPARE(lineAlgo->itemText(1), QStringLiteral("برزنهام"));
    QCOMPARE(runCircleBtn->text(), QStringLiteral("اجرای الگوریتم"));
    QCOMPARE(ellCol1->text(), QStringLiteral("ناحیه"));
    QCOMPARE(runTransformBtn->text(), QStringLiteral("اجرای توالی"));
    QCOMPARE(runClipBtn->text(), QStringLiteral("اجرای برش"));
    QCOMPARE(restartBtn->text(), QStringLiteral("شروع مجدد"));
    auto* aboutAppStd = learningPage->findChild<QLabel*>(QStringLiteral("lblAboutCpp"));
    QVERIFY(aboutAppStd != nullptr);
    QCOMPARE(aboutAppStd->text(), QStringLiteral("C++17"));

    // 3. Verify bidi isolation and zero nested markers in tables & operation labels
    auto hasBalancedSingleDepthBidi = [](const QString& text) {
        int depth = 0;
        for (QChar ch : text) {
            if (ch == QChar(0x2066)) {
                ++depth;
                if (depth > 1) {
                    return false;
                }
            } else if (ch == QChar(0x2069)) {
                --depth;
                if (depth < 0) {
                    return false;
                }
            }
        }
        return depth == 0 && text.contains(QChar(0x2066));
    };

    auto* linePixItem = lineWs->stepTable()->item(0, 1);
    QVERIFY(linePixItem != nullptr);
    const QString linePixCell = linePixItem->text();
    QVERIFY(hasBalancedSingleDepthBidi(linePixCell));
    QVERIFY(linePixCell.contains(QStringLiteral("(-3, 4)")));

    auto* opItem2 = transformWs->operationListWidget()->item(2);
    QVERIFY(opItem2 != nullptr);
    const QString opText = opItem2->text();
    QVERIFY(hasBalancedSingleDepthBidi(opText));
    QVERIFY(opText.contains(QStringLiteral("3.")));
    QVERIFY(opText.contains(QStringLiteral("انتقال")));
    QVERIFY(opText.contains(QStringLiteral("(3, -1)")));

    auto* clipSegItem = clippingWs->stepTable()->item(0, 5);
    QVERIFY(clipSegItem != nullptr);
    const QString clipSegCell = clipSegItem->text();
    QVERIFY(hasBalancedSingleDepthBidi(clipSegCell));
    QVERIFY(clipSegCell.contains(QStringLiteral("->")));

    // Editable vertex tables remain LTR with C locale
    auto* transVertexTable = transformWs->findChild<QTableWidget*>(QStringLiteral("vertexEditorTable"));
    auto* clipVertexTable = clippingWs->findChild<QTableWidget*>(QStringLiteral("vertexEditorTable"));
    QVERIFY(transVertexTable && clipVertexTable);
    QCOMPARE(transVertexTable->layoutDirection(), Qt::LeftToRight);
    QCOMPARE(clipVertexTable->layoutDirection(), Qt::LeftToRight);
    QCOMPARE(transVertexTable->locale().decimalPoint(), QChar('.'));

    // 4. Switch back to English and verify plain un-isolated English strings return
    langCombo->setCurrentIndex(langCombo->findData(QStringLiteral("en")));
    QApplication::processEvents();
    QVERIFY(!window.isRightToLeft());
    QCOMPARE(transformWs->operationListWidget()->item(0)->text(), QStringLiteral("1. Scale (1.50, 2)"));
    QCOMPARE(lineWs->stepTable()->item(0, 1)->text(), QStringLiteral("(-3, 4)"));
    QVERIFY(!lineWs->stepTable()->item(0, 1)->text().contains(QChar(0x2066)));
}

QTEST_MAIN(SmokeTest)
#include "tst_smoke.moc"
