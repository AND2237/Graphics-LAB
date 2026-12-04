#include "app/MainWindow.h"

#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QtTest/QtTest>

class SmokeTest : public QObject {
    Q_OBJECT

private slots:
    void windowLaunchesWithDashboard();
    void sidebarNavigationSwitchesAllPages();
    void dashboardCardsNavigateToLabs();
    void windowResizeAndRtlSupport();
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

QTEST_MAIN(SmokeTest)
#include "tst_smoke.moc"
