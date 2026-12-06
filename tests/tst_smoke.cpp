#include "app/MainWindow.h"
#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"
#include "core/raster/CircleAlgorithms.h"
#include "core/raster/EllipseAlgorithms.h"
#include "core/raster/LineAlgorithms.h"
#include "core/transform/TransformationAlgorithms.h"
#include "ui/CanvasWidget.h"
#include "ui/PlaybackBar.h"
#include "ui/workspaces/CircleDrawingWorkspace.h"
#include "ui/workspaces/EllipseDrawingWorkspace.h"
#include "ui/workspaces/LineDrawingWorkspace.h"
#include "ui/workspaces/TransformWorkspace.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableWidget>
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

QTEST_MAIN(SmokeTest)
#include "tst_smoke.moc"
