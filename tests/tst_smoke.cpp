#include "app/MainWindow.h"
#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"
#include "core/raster/LineAlgorithms.h"
#include "ui/CanvasWidget.h"
#include "ui/PlaybackBar.h"
#include "ui/workspaces/LineDrawingWorkspace.h"

#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QtTest/QtTest>

#include <algorithm>
#include <cmath>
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

QTEST_MAIN(SmokeTest)
#include "tst_smoke.moc"
