#include "app/MainWindow.h"

#include "app/Localization.h"
#include "ui/workspaces/CircleDrawingWorkspace.h"
#include "ui/workspaces/ClippingWorkspace.h"
#include "ui/workspaces/DashboardPage.h"
#include "ui/workspaces/EllipseDrawingWorkspace.h"
#include "ui/workspaces/LearningPage.h"
#include "ui/workspaces/LineDrawingWorkspace.h"
#include "ui/workspaces/TransformWorkspace.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    init(nullptr);
}

MainWindow::MainWindow(Localization* localization, QWidget* parent)
    : QMainWindow(parent)
{
    init(localization);
}

void MainWindow::init(Localization* localization)
{
    m_localization = localization ? localization : new Localization(false, this);

    setWindowTitle(tr("GRAPHICS LAB — Interactive Computer Graphics Laboratory"));
    resize(1160, 740);
    setMinimumSize(900, 580);

    setupUi();
    applyStyleSheet();
    syncLanguageSelector();
    navigateTo(PageId::Dashboard);
}

MainWindow::PageId MainWindow::currentPage() const
{
    return m_currentPage;
}

Localization* MainWindow::localization() const
{
    return m_localization;
}

void MainWindow::navigateTo(PageId page)
{
    const int id = static_cast<int>(page);
    if (!m_pageMeta.contains(id)) {
        return;
    }

    m_currentPage = page;
    m_stackedWidget->setCurrentIndex(id);

    if (QPushButton* btn = m_navButtons.value(id, nullptr)) {
        btn->setChecked(true);
    }

    const PageMeta& meta = m_pageMeta[id];
    m_headerTitleLabel->setText(meta.headerTitle);
    m_headerSubtitleLabel->setText(meta.headerSubtitle);
}

void MainWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);
    if (!event) {
        return;
    }
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    } else if (event->type() == QEvent::LayoutDirectionChange) {
        applyStyleSheet();
    }
}

void MainWindow::onLanguageSelectionChanged(int index)
{
    if (!m_localization || !m_languageCombo || index < 0) {
        return;
    }
    const QString code = m_languageCombo->itemData(index).toString();
    m_localization->setLanguage(code);
    syncLanguageSelector();
}

void MainWindow::syncLanguageSelector()
{
    if (!m_languageCombo || !m_localization) {
        return;
    }
    const int idx = m_languageCombo->findData(m_localization->currentLanguage());
    if (idx >= 0 && m_languageCombo->currentIndex() != idx) {
        const QSignalBlocker blocker(m_languageCombo);
        m_languageCombo->setCurrentIndex(idx);
    }
}

void MainWindow::rebuildPageMeta()
{
    m_pageMeta.insert(
        static_cast<int>(PageId::Dashboard),
        {tr("Dashboard"),
         tr("Dashboard"),
         tr("Overview of available computer graphics laboratories")});

    m_pageMeta.insert(
        static_cast<int>(PageId::Rasterization),
        {tr("Rasterization Lab"),
         tr("Rasterization Lab"),
         tr("Line, circle, and ellipse scan-conversion workspaces")});

    m_pageMeta.insert(
        static_cast<int>(PageId::Transformations),
        {tr("Transformations Lab"),
         tr("Transformations Lab"),
         tr("2D homogeneous matrix transformations workspace")});

    m_pageMeta.insert(
        static_cast<int>(PageId::Clipping),
        {tr("Clipping Lab"),
         tr("Clipping Lab"),
         tr("Line/polygon clipping and viewing pipeline workspace")});

    m_pageMeta.insert(
        static_cast<int>(PageId::LearningAnalysis),
        {tr("Learning & Analysis"),
         tr("Learning & Analysis"),
         tr("Quick start guide, algorithm reference, and application notes")});
}

void MainWindow::retranslateUi()
{
    setWindowTitle(tr("GRAPHICS LAB — Interactive Computer Graphics Laboratory"));

    if (m_brandTitleLabel) {
        m_brandTitleLabel->setText(tr("GRAPHICS LAB"));
    }
    if (m_brandSubtitleLabel) {
        m_brandSubtitleLabel->setText(tr("Interactive Computer Graphics Laboratory"));
    }
    if (m_navHeadingLabel) {
        m_navHeadingLabel->setText(tr("NAVIGATION"));
    }
    if (m_languageLabel) {
        m_languageLabel->setText(tr("Language:"));
    }
    if (m_languageCombo) {
        const QSignalBlocker blocker(m_languageCombo);
        if (m_languageCombo->count() >= 2) {
            m_languageCombo->setItemText(0, tr("English"));
            m_languageCombo->setItemText(1, tr("Persian (فارسی)"));
        }
    }
    syncLanguageSelector();

    if (m_versionLabel) {
        m_versionLabel->setText(tr("Foundation Build • v0.1"));
    }
    if (m_headerBadgeLabel) {
        m_headerBadgeLabel->setText(tr("GRAPHICS LAB"));
    }

    rebuildPageMeta();

    for (auto it = m_navButtons.begin(); it != m_navButtons.end(); ++it) {
        const PageMeta meta = m_pageMeta.value(it.key());
        QString buttonText = meta.navTitle;
        buttonText.replace(QLatin1Char('&'), QStringLiteral("&&"));
        if (it.value()) {
            it.value()->setText(buttonText);
        }
    }

    if (m_rasterTabs && m_rasterTabs->count() >= 3) {
        m_rasterTabs->setTabText(0, tr("Line Drawing"));
        m_rasterTabs->setTabText(1, tr("Circle Drawing"));
        m_rasterTabs->setTabText(2, tr("Ellipse Drawing"));
    }

    const PageMeta currentMeta = m_pageMeta.value(static_cast<int>(m_currentPage));
    if (m_headerTitleLabel) {
        m_headerTitleLabel->setText(currentMeta.headerTitle);
    }
    if (m_headerSubtitleLabel) {
        m_headerSubtitleLabel->setText(currentMeta.headerSubtitle);
    }
}

void MainWindow::setupUi()
{
    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralRoot"));
    setCentralWidget(central);

    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    QWidget* sidebar = createSidebar();
    rootLayout->addWidget(sidebar);

    auto* rightPane = new QWidget(central);
    rightPane->setObjectName(QStringLiteral("contentPane"));
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    rightLayout->addWidget(createHeader());

    m_stackedWidget = new QStackedWidget(rightPane);
    m_stackedWidget->setObjectName(QStringLiteral("mainStackedWidget"));
    rightLayout->addWidget(m_stackedWidget, 1);

    rootLayout->addWidget(rightPane, 1);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);

    rebuildPageMeta();

    m_dashboardPage = new DashboardPage(m_stackedWidget);
    connect(m_dashboardPage, &DashboardPage::rasterizationRequested, this, [this]() {
        navigateTo(PageId::Rasterization);
    });
    connect(m_dashboardPage, &DashboardPage::transformationsRequested, this, [this]() {
        navigateTo(PageId::Transformations);
    });
    connect(m_dashboardPage, &DashboardPage::clippingRequested, this, [this]() {
        navigateTo(PageId::Clipping);
    });

    registerPage(
        PageId::Dashboard,
        m_dashboardPage,
        m_pageMeta.value(static_cast<int>(PageId::Dashboard)),
        QStringLiteral("navBtnDashboard"));

    auto* rasterContainer = new QWidget(m_stackedWidget);
    rasterContainer->setObjectName(QStringLiteral("rasterizationContainer"));
    auto* rasterLayout = new QVBoxLayout(rasterContainer);
    rasterLayout->setContentsMargins(0, 8, 0, 0);
    rasterLayout->setSpacing(0);

    m_rasterTabs = new QTabWidget(rasterContainer);
    m_rasterTabs->setObjectName(QStringLiteral("rasterizationTabs"));
    m_rasterTabs->addTab(new LineDrawingWorkspace(m_rasterTabs), tr("Line Drawing"));
    m_rasterTabs->addTab(new CircleDrawingWorkspace(m_rasterTabs), tr("Circle Drawing"));
    m_rasterTabs->addTab(new EllipseDrawingWorkspace(m_rasterTabs), tr("Ellipse Drawing"));
    rasterLayout->addWidget(m_rasterTabs);

    registerPage(
        PageId::Rasterization,
        rasterContainer,
        m_pageMeta.value(static_cast<int>(PageId::Rasterization)),
        QStringLiteral("navBtnRasterization"));

    auto* transformPage = new TransformWorkspace(m_stackedWidget);
    registerPage(
        PageId::Transformations,
        transformPage,
        m_pageMeta.value(static_cast<int>(PageId::Transformations)),
        QStringLiteral("navBtnTransformations"));

    auto* clippingPage = new ClippingWorkspace(m_stackedWidget);
    registerPage(
        PageId::Clipping,
        clippingPage,
        m_pageMeta.value(static_cast<int>(PageId::Clipping)),
        QStringLiteral("navBtnClipping"));

    auto* learningPage = new LearningPage(m_stackedWidget);
    connect(learningPage, &LearningPage::backToDashboardRequested, this, [this]() {
        navigateTo(PageId::Dashboard);
    });
    registerPage(
        PageId::LearningAnalysis,
        learningPage,
        m_pageMeta.value(static_cast<int>(PageId::LearningAnalysis)),
        QStringLiteral("navBtnLearningAnalysis"));

    auto* sidebarLayout = qobject_cast<QVBoxLayout*>(sidebar->layout());
    if (sidebarLayout) {
        sidebarLayout->addStretch(1);

        auto* langRow = new QHBoxLayout();
        langRow->setContentsMargins(2, 4, 2, 4);
        langRow->setSpacing(6);

        m_languageLabel = new QLabel(tr("Language:"), sidebar);
        m_languageLabel->setObjectName(QStringLiteral("sidebarLanguageLabel"));

        m_languageCombo = new QComboBox(sidebar);
        m_languageCombo->setObjectName(QStringLiteral("comboLanguage"));
        m_languageCombo->addItem(tr("English"), Localization::kLanguageEnglish);
        m_languageCombo->addItem(tr("Persian (فارسی)"), Localization::kLanguagePersian);
        m_languageCombo->setCursor(Qt::PointingHandCursor);

        connect(m_languageCombo, qOverload<int>(&QComboBox::currentIndexChanged),
                this, &MainWindow::onLanguageSelectionChanged);

        langRow->addWidget(m_languageLabel);
        langRow->addWidget(m_languageCombo, 1);
        sidebarLayout->addLayout(langRow);

        auto* footerSep = new QFrame(sidebar);
        footerSep->setObjectName(QStringLiteral("sidebarSeparator"));
        footerSep->setFrameShape(QFrame::HLine);
        sidebarLayout->addWidget(footerSep);

        m_versionLabel = new QLabel(tr("Foundation Build • v0.1"), sidebar);
        m_versionLabel->setObjectName(QStringLiteral("sidebarFooterLabel"));
        sidebarLayout->addWidget(m_versionLabel);
    }
}

QWidget* MainWindow::createSidebar()
{
    auto* sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(216);

    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(14, 18, 14, 16);
    layout->setSpacing(6);

    m_brandTitleLabel = new QLabel(tr("GRAPHICS LAB"), sidebar);
    m_brandTitleLabel->setObjectName(QStringLiteral("brandTitle"));

    m_brandSubtitleLabel = new QLabel(tr("Interactive Computer Graphics Laboratory"), sidebar);
    m_brandSubtitleLabel->setObjectName(QStringLiteral("brandSubtitle"));
    m_brandSubtitleLabel->setWordWrap(true);

    layout->addWidget(m_brandTitleLabel);
    layout->addWidget(m_brandSubtitleLabel);
    layout->addSpacing(10);

    auto* topSep = new QFrame(sidebar);
    topSep->setObjectName(QStringLiteral("sidebarSeparator"));
    topSep->setFrameShape(QFrame::HLine);
    layout->addWidget(topSep);
    layout->addSpacing(8);

    m_navHeadingLabel = new QLabel(tr("NAVIGATION"), sidebar);
    m_navHeadingLabel->setObjectName(QStringLiteral("sidebarSectionLabel"));
    layout->addWidget(m_navHeadingLabel);
    layout->addSpacing(2);

    return sidebar;
}

QWidget* MainWindow::createHeader()
{
    auto* header = new QFrame(this);
    header->setObjectName(QStringLiteral("appHeader"));
    header->setMinimumHeight(68);

    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(28, 12, 28, 12);
    layout->setSpacing(12);

    auto* titleGroup = new QVBoxLayout();
    titleGroup->setContentsMargins(0, 0, 0, 0);
    titleGroup->setSpacing(2);

    m_headerTitleLabel = new QLabel(header);
    m_headerTitleLabel->setObjectName(QStringLiteral("headerTitle"));

    m_headerSubtitleLabel = new QLabel(header);
    m_headerSubtitleLabel->setObjectName(QStringLiteral("headerSubtitle"));

    titleGroup->addWidget(m_headerTitleLabel);
    titleGroup->addWidget(m_headerSubtitleLabel);

    m_headerBadgeLabel = new QLabel(tr("GRAPHICS LAB"), header);
    m_headerBadgeLabel->setObjectName(QStringLiteral("headerBadge"));

    layout->addLayout(titleGroup, 1);
    layout->addWidget(m_headerBadgeLabel, 0, Qt::AlignVCenter);

    return header;
}

void MainWindow::registerPage(PageId id,
                              QWidget* page,
                              const PageMeta& meta,
                              const QString& objectName)
{
    const int index = m_stackedWidget->addWidget(page);
    Q_ASSERT(index == static_cast<int>(id));

    m_pageMeta.insert(index, meta);

    auto* sidebar = findChild<QFrame*>(QStringLiteral("sidebar"));
    auto* sidebarLayout = sidebar ? qobject_cast<QVBoxLayout*>(sidebar->layout()) : nullptr;

    QString buttonText = meta.navTitle;
    buttonText.replace(QLatin1Char('&'), QStringLiteral("&&"));
    auto* button = new QPushButton(buttonText, sidebar);
    button->setObjectName(objectName);
    button->setProperty("navButton", true);
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);

    m_navGroup->addButton(button, index);
    m_navButtons.insert(index, button);

    if (sidebarLayout) {
        sidebarLayout->addWidget(button);
    }

    connect(button, &QPushButton::clicked, this, [this, id]() {
        navigateTo(id);
    });
}

void MainWindow::applyStyleSheet()
{
    const bool rtl = isRightToLeft();
    const QString navAlign = rtl ? QStringLiteral("right") : QStringLiteral("left");
    const QString brandLetterSpacing = rtl ? QStringLiteral("0px") : QStringLiteral("0.6px");
    const QString sectionLetterSpacing = rtl ? QStringLiteral("0px") : QStringLiteral("0.8px");
    const QString cardTagLetterSpacing = rtl ? QStringLiteral("0px") : QStringLiteral("0.7px");
    const QString tabSpacingMargin = rtl ? QStringLiteral("margin-left: 4px;") : QStringLiteral("margin-right: 4px;");
    const QString css = QStringLiteral(R"(
        QWidget#centralRoot,
        QWidget#contentPane,
        QWidget#dashboardContainer,
        QWidget#placeholderContainer,
        QScrollArea#contentScrollArea {
            background-color: #F4F6F9;
            color: #1A2433;
            font-family: "Segoe UI", sans-serif;
        }

        QFrame#sidebar {
            background-color: #0F2338;
            border: none;
        }

        QLabel#brandTitle {
            color: #FFFFFF;
            font-size: 16px;
            font-weight: 700;
            letter-spacing: %2;
        }

        QLabel#brandSubtitle {
            color: #9FB3C8;
            font-size: 11px;
        }

        QFrame#sidebarSeparator {
            background-color: #213A54;
            max-height: 1px;
            border: none;
        }

        QLabel#sidebarSectionLabel {
            color: #7D97B2;
            font-size: 10px;
            font-weight: 700;
            letter-spacing: %3;
            padding: 2px 6px;
        }

        QPushButton[navButton="true"] {
            background-color: transparent;
            color: #D6E1EC;
            border: none;
            border-radius: 6px;
            padding: 10px 12px;
            text-align: %1;
            font-size: 13px;
            font-weight: 500;
        })").arg(navAlign, brandLetterSpacing, sectionLetterSpacing)
        + QStringLiteral(R"(

        QPushButton[navButton="true"]:hover {
            background-color: #1A334D;
            color: #FFFFFF;
        }

        QPushButton[navButton="true"]:checked {
            background-color: #1A6B7C;
            color: #FFFFFF;
            font-weight: 600;
        }

        QLabel#sidebarLanguageLabel {
            color: #9FB3C8;
            font-size: 11px;
            font-weight: 600;
        }

        QComboBox#comboLanguage {
            background-color: #1A334D;
            color: #FFFFFF;
            border: 1px solid #2C4A68;
            border-radius: 5px;
            padding: 4px 8px;
            font-size: 11px;
        }

        QComboBox#comboLanguage:hover {
            border-color: #4A7A96;
        }

        QComboBox#comboLanguage QAbstractItemView {
            background-color: #0F2338;
            color: #FFFFFF;
            selection-background-color: #1A6B7C;
            selection-color: #FFFFFF;
            border: 1px solid #2C4A68;
        }

        QLabel#sidebarFooterLabel {
            color: #7D97B2;
            font-size: 11px;
            padding-top: 6px;
        }

        QFrame#appHeader {
            background-color: #FFFFFF;
            border-bottom: 1px solid #DCE3EC;
        }

        QLabel#headerTitle {
            color: #0F2338;
            font-size: 18px;
            font-weight: 700;
        }

        QLabel#headerSubtitle {
            color: #5A6B7F;
            font-size: 12px;
        }

        QLabel#headerBadge {
            background-color: #EAF2F5;
            color: #1A6B7C;
            border: 1px solid #C6DCE2;
            border-radius: 4px;
            padding: 4px 10px;
            font-size: 11px;
            font-weight: 700;
        }

        QFrame#heroCard {
            background-color: #FFFFFF;
            border: 1px solid #DCE3EC;
            border-radius: 8px;
        }

        QLabel#heroBadge {
            color: #1A6B7C;
            font-size: 11px;
            font-weight: 700;
            letter-spacing: %1;
        })").arg(sectionLetterSpacing)
        + QStringLiteral(R"(

        QLabel#heroTitle {
            color: #0F2338;
            font-size: 24px;
            font-weight: 700;
        }

        QLabel#heroSubtitle {
            color: #36506B;
            font-size: 14px;
            font-weight: 600;
        }

        QLabel#heroDescription {
            color: #4A5B6E;
            font-size: 13px;
        }

        QLabel#sectionHeading {
            color: #1A2433;
            font-size: 15px;
            font-weight: 700;
        }

        QFrame#labCard,
        QFrame#infoCard,
        QFrame#placeholderCard,
        QFrame#learningSectionCard {
            background-color: #FFFFFF;
            border: 1px solid #DCE3EC;
            border-radius: 8px;
        }

        QFrame#learningItemRow {
            background-color: #F8FAFC;
            border: 1px solid #E2E8F0;
            border-radius: 6px;
        }

        QLabel#learningItemTitle {
            color: #0F2338;
            font-size: 13px;
            font-weight: 700;
        }

        QLabel#learningItemBody {
            color: #4A5B6E;
            font-size: 12px;
        }

        QLabel#lblAboutSubtitle {
            color: #1A6B7C;
            font-size: 13px;
            font-weight: 600;
        }

        QLabel#cardTag {
            color: #1A6B7C;
            font-size: 10px;
            font-weight: 700;
            letter-spacing: %1;
        })").arg(cardTagLetterSpacing)
        + QStringLiteral(R"(

        QLabel#cardTitle {
            color: #0F2338;
            font-size: 16px;
            font-weight: 700;
        }

        QLabel#cardDescription {
            color: #4A5B6E;
            font-size: 13px;
        }

        QPushButton[cardAction="true"] {
            background-color: #0F2338;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 8px 10px;
            font-size: 12px;
            font-weight: 600;
        }

        QPushButton[cardAction="true"]:hover {
            background-color: #1A6B7C;
        }

        QPushButton[cardAction="true"]:pressed {
            background-color: #145360;
        }

        QLabel#statusBadge {
            background-color: #FEF3C7;
            color: #92400E;
            border: 1px solid #F5D08A;
            border-radius: 4px;
            padding: 4px 10px;
            font-size: 11px;
            font-weight: 700;
        }

        QLabel#placeholderTitle {
            color: #0F2338;
            font-size: 20px;
            font-weight: 700;
        }

        QLabel#placeholderSummary {
            color: #4A5B6E;
            font-size: 13px;
        }

        QFrame#noticeBox {
            background-color: #F8FAFC;
            border: 1px solid #DCE3EC;
            border-radius: 6px;
        }

        QLabel#noticeText {
            color: #364759;
            font-size: 13px;
        }

        QLabel#scopeHeading {
            color: #1A2433;
            font-size: 13px;
            font-weight: 700;
        }

        QLabel#scopeItem {
            color: #4A5B6E;
            font-size: 13px;
        }

        QPushButton#secondaryActionButton {
            background-color: #EAF2F5;
            color: #0F2338;
            border: 1px solid #C6DCE2;
            border-radius: 6px;
            padding: 8px 16px;
            font-size: 12px;
            font-weight: 600;
        }

        QPushButton#secondaryActionButton:hover {
            background-color: #DCEAF0;
        }

        QWidget#canvasTraceDemoPage,
        QWidget#rasterizationContainer,
        QWidget#lineDrawingWorkspace,
        QWidget#circleDrawingWorkspace,
        QWidget#ellipseDrawingWorkspace,
        QWidget#rasterScrollContainer,
        QWidget#transformWorkspace,
        QWidget#transformLeftContainer,
        QWidget#transformRightContainer,
        QWidget#learningPage,
        QWidget#learningQuickStartTab,
        QWidget#learningReferenceTab,
        QWidget#learningAboutTab,
        QScrollArea#transformLeftScroll,
        QScrollArea#transformRightScroll,
        QScrollArea#rasterScrollArea,
        QScrollArea#learningQuickStartScroll,
        QScrollArea#learningReferenceScroll,
        QScrollArea#learningAboutScroll {
            background-color: #F4F6F9;
        }

        QScrollArea#rasterScrollArea > QWidget#qt_scrollarea_viewport,
        QScrollArea#transformRightScroll > QWidget#qt_scrollarea_viewport,
        QScrollArea#learningQuickStartScroll > QWidget#qt_scrollarea_viewport,
        QScrollArea#learningReferenceScroll > QWidget#qt_scrollarea_viewport,
        QScrollArea#learningAboutScroll > QWidget#qt_scrollarea_viewport {
            background-color: #F4F6F9;
            border: none;
        }

        QTabWidget#rasterizationTabs::pane,
        QTabWidget#learningTabs::pane {
            border: none;
            background-color: #F4F6F9;
        }

        QTabWidget#rasterizationTabs > QTabBar {
            margin-left: 20px;
            margin-right: 20px;
        }

        QTabWidget#learningTabs > QTabBar {
            margin-left: 4px;
            margin-right: 4px;
        }

        QTabWidget#rasterizationTabs QTabBar::tab,
        QTabWidget#learningTabs QTabBar::tab {
            background-color: #E7EEF4;
            color: #364759;
            border: 1px solid #CFD9E3;
            border-bottom: none;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            padding: 8px 18px;
            %1
            font-size: 12px;
            font-weight: 600;
        }

        QTabWidget#rasterizationTabs QTabBar::tab:selected,
        QTabWidget#learningTabs QTabBar::tab:selected {
            background-color: #FFFFFF;
            color: #0F2338;
            border-color: #DCE3EC;
        }

        QTabWidget#rasterizationTabs QTabBar::tab:hover:!selected,
        QTabWidget#learningTabs QTabBar::tab:hover:!selected {
            background-color: #DCE7F0;
        }

        QFrame#demoBannerCard,
        QFrame#lineControlCard,
        QFrame#circleControlCard,
        QFrame#ellipseControlCard,
        QFrame#shapeEditorCard,
        QFrame#opBuilderCard,
        QFrame#transformDetailsCard,
        QFrame#vertexTraceCard,
        QFrame#clipModeCard,
        QFrame#clipWindowCard,
        QFrame#clipInputCard,
        QFrame#clipInfoCard,
        QFrame#clipTableCard,
        QFrame#demoCanvasCard,
        QFrame#stepInfoCard,
        QFrame#stepTableCard {
            background-color: #FFFFFF;
            border: 1px solid #DCE3EC;
            border-radius: 8px;
        }

        QLabel#inputFieldLabel {
            color: #364759;
            font-size: 12px;
            font-weight: 600;
        }

        QLabel#clipValidationLabel {
            color: #B91C1C;
            font-size: 11px;
            font-weight: 600;
        }

        QWidget#clippingWorkspace QScrollArea#clipLeftScroll,
        QWidget#clippingWorkspace QScrollArea#clipLeftScroll > QWidget#qt_scrollarea_viewport,
        QWidget#clippingWorkspace QWidget#clipLeftContainer,
        QWidget#clippingWorkspace QScrollArea#clipRightScroll,
        QWidget#clippingWorkspace QScrollArea#clipRightScroll > QWidget#qt_scrollarea_viewport,
        QWidget#clippingWorkspace QWidget#clipRightContainer {
            background-color: #F4F7FA;
            border: none;
        }

        QWidget#lineDrawingWorkspace QComboBox,
        QWidget#lineDrawingWorkspace QSpinBox,
        QWidget#circleDrawingWorkspace QComboBox,
        QWidget#circleDrawingWorkspace QSpinBox,
        QWidget#circleDrawingWorkspace QDoubleSpinBox,
        QWidget#ellipseDrawingWorkspace QComboBox,
        QWidget#ellipseDrawingWorkspace QSpinBox,
        QWidget#ellipseDrawingWorkspace QDoubleSpinBox,
        QWidget#transformWorkspace QComboBox,
        QWidget#transformWorkspace QDoubleSpinBox,
        QWidget#clippingWorkspace QComboBox,
        QWidget#clippingWorkspace QDoubleSpinBox {
            background-color: #FFFFFF;
            color: #0F2338;
            border: 1px solid #CBD5E1;
            border-radius: 5px;
            padding: 3px 4px;
            font-size: 11px;
        }

        QWidget#lineDrawingWorkspace QComboBox QAbstractItemView,
        QWidget#circleDrawingWorkspace QComboBox QAbstractItemView,
        QWidget#ellipseDrawingWorkspace QComboBox QAbstractItemView,
        QWidget#transformWorkspace QComboBox QAbstractItemView,
        QWidget#clippingWorkspace QComboBox QAbstractItemView {
            background-color: #FFFFFF;
            color: #0F2338;
            selection-background-color: #D7ECEF;
            selection-color: #0F2338;
        }

        QWidget#transformWorkspace QPushButton#btnAddVertex,
        QWidget#transformWorkspace QPushButton#btnRemoveVertex,
        QWidget#transformWorkspace QPushButton#btnAddOperation,
        QWidget#transformWorkspace QPushButton#btnMoveOpUp,
        QWidget#transformWorkspace QPushButton#btnMoveOpDown,
        QWidget#transformWorkspace QPushButton#btnRemoveOp,
        QWidget#clippingWorkspace QPushButton#btnClipAddVertex,
        QWidget#clippingWorkspace QPushButton#btnClipRemoveVertex {
            background-color: #EAF2F5;
            color: #0F2338;
            border: 1px solid #C6DCE2;
            border-radius: 5px;
            padding: 5px 8px;
            font-size: 11px;
            font-weight: 600;
        }

        QWidget#transformWorkspace QPushButton:hover:enabled,
        QWidget#clippingWorkspace QPushButton:hover:enabled {
            background-color: #D7E8EE;
        }

        QWidget#transformWorkspace QPushButton:disabled,
        QWidget#clippingWorkspace QPushButton:disabled {
            background-color: #F1F5F9;
            color: #94A3B8;
            border-color: #E2E8F0;
        }

        QLabel#orderHintLabel {
            color: #5A6B7F;
            font-size: 11px;
        }

        QListWidget#operationListWidget {
            background-color: #F8FAFC;
            color: #0F2338;
            border: 1px solid #DCE3EC;
            border-radius: 6px;
            font-size: 11px;
            padding: 2px;
        }

        QListWidget#operationListWidget::item {
            padding: 4px 6px;
            border-radius: 4px;
        }

        QListWidget#operationListWidget::item:selected {
            background-color: #D7ECEF;
            color: #0F2338;
            font-weight: 600;
        }

        QFrame#matrixPanel {
            background-color: #F8FAFC;
            border: 1px solid #DCE3EC;
            border-radius: 6px;
        }

        QLabel#matrixTitleLabel {
            color: #1A6B7C;
            font-size: 11px;
            font-weight: 700;
        }

        QLabel#matrixCellLabel {
            color: #0F2338;
            font-family: "Consolas", "Courier New", monospace;
            font-size: 11px;
            font-weight: 600;
        }

        QTableWidget#vertexEditorTable {
            background-color: #FFFFFF;
            color: #1A2433;
            border: 1px solid #DCE3EC;
            border-radius: 6px;
            gridline-color: #E2E8F0;
            font-size: 11px;
            selection-background-color: #D7ECEF;
            selection-color: #0F2338;
        }

        QTableWidget#vertexEditorTable QHeaderView::section {
            background-color: #F1F5F9;
            color: #0F2338;
            border: none;
            border-bottom: 1px solid #DCE3EC;
            padding: 4px;
            font-size: 11px;
            font-weight: 700;
        }

        QPushButton#btnRunAlgorithm,
        QPushButton#btnRunClipping,
        QPushButton[runAction="true"] {
            background-color: #1A6B7C;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 7px 14px;
            font-size: 12px;
            font-weight: 600;
        }

        QPushButton#btnRunAlgorithm:hover,
        QPushButton#btnRunClipping:hover,
        QPushButton[runAction="true"]:hover {
            background-color: #145360;
        }

        QLabel#lblTraceSummary {
            color: #36506B;
            font-size: 12px;
            font-weight: 600;
        }

        QLabel#lblStepExplanation {
            color: #364759;
            font-size: 12px;
            background-color: #F8FAFC;
            border: 1px solid #E2E8F0;
            border-radius: 6px;
            padding: 8px 10px;
        }

        QLabel#demoTitle {
            color: #0F2338;
            font-size: 16px;
            font-weight: 700;
        }

        QLabel#demoSubtitle,
        QLabel#legendText {
            color: #4A5B6E;
            font-size: 12px;
        }

        QLabel#panelHeading {
            color: #0F2338;
            font-size: 14px;
            font-weight: 700;
        }

        QLabel#infoKeyLabel {
            color: #5A6B7F;
            font-size: 12px;
            font-weight: 600;
        }

        QLabel[infoValue="true"] {
            color: #0F2338;
            font-size: 12px;
            font-weight: 700;
        }

        QFrame#cardDivider {
            background-color: #E2E8F0;
            max-height: 1px;
            border: none;
        }

        QWidget#playbackBar QPushButton {
            background-color: #EAF2F5;
            color: #0F2338;
            border: 1px solid #C6DCE2;
            border-radius: 5px;
            padding: 6px 7px;
            font-size: 12px;
            font-weight: 600;
        }

        QWidget#playbackBar QPushButton:hover:enabled {
            background-color: #D7E8EE;
        }

        QWidget#playbackBar QPushButton:disabled {
            background-color: #F1F5F9;
            color: #94A3B8;
            border-color: #E2E8F0;
        }

        QWidget#playbackBar QPushButton#btnPlayPause:enabled {
            background-color: #0F2338;
            color: #FFFFFF;
            border-color: #0F2338;
        }

        QWidget#playbackBar QPushButton#btnPlayPause:hover:enabled {
            background-color: #1A6B7C;
            border-color: #1A6B7C;
        }

        QWidget#playbackBar QComboBox#comboSpeed {
            background-color: #FFFFFF;
            color: #0F2338;
            border: 1px solid #CBD5E1;
            border-radius: 5px;
            padding: 4px 10px;
            min-width: 56px;
            font-size: 12px;
        }

        QWidget#playbackBar QComboBox#comboSpeed QAbstractItemView {
            background-color: #FFFFFF;
            color: #0F2338;
            selection-background-color: #D7ECEF;
            selection-color: #0F2338;
        }

        QWidget#playbackBar QLabel#playbackSpeedLabel,
        QWidget#playbackBar QLabel#lblStepCounter {
            color: #4A5B6E;
            font-size: 12px;
            font-weight: 600;
        }

        QTableWidget#stepTable,
        QTableWidget#clipDetailTable {
            background-color: #FFFFFF;
            alternate-background-color: #F8FAFC;
            color: #1A2433;
            border: 1px solid #DCE3EC;
            border-radius: 6px;
            gridline-color: #E2E8F0;
            font-size: 12px;
            selection-background-color: #D7ECEF;
            selection-color: #0F2338;
        }

        QTableWidget#stepTable::item,
        QTableWidget#clipDetailTable::item {
            color: #1A2433;
            padding: 4px;
        }

        QTableWidget#stepTable::item:selected,
        QTableWidget#clipDetailTable::item:selected {
            background-color: #D7ECEF;
            color: #0F2338;
            font-weight: 700;
        }

        QTableWidget#stepTable QHeaderView::section,
        QTableWidget#clipDetailTable QHeaderView::section {
            background-color: #F1F5F9;
            color: #0F2338;
            border: none;
            border-bottom: 1px solid #DCE3EC;
            padding: 6px 4px;
            font-size: 11px;
            font-weight: 700;
        }
    )").arg(tabSpacingMargin);
    setStyleSheet(css);
}
