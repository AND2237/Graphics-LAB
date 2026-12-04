#include "ui/workspaces/DashboardPage.h"

#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

DashboardPage::DashboardPage(QWidget* parent)
    : QWidget(parent)
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setObjectName(QStringLiteral("contentScrollArea"));

    auto* container = new QWidget(scrollArea);
    container->setObjectName(QStringLiteral("dashboardContainer"));

    auto* mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(28, 24, 28, 28);
    mainLayout->setSpacing(22);

    // Hero / Introduction card
    auto* heroCard = new QFrame(container);
    heroCard->setObjectName(QStringLiteral("heroCard"));
    auto* heroLayout = new QVBoxLayout(heroCard);
    heroLayout->setContentsMargins(24, 22, 24, 22);
    heroLayout->setSpacing(8);

    auto* badgeLabel = new QLabel(tr("COMPUTER GRAPHICS WORKSPACE"), heroCard);
    badgeLabel->setObjectName(QStringLiteral("heroBadge"));

    auto* titleLabel = new QLabel(tr("GRAPHICS LAB"), heroCard);
    titleLabel->setObjectName(QStringLiteral("heroTitle"));

    auto* subtitleLabel = new QLabel(tr("Interactive Computer Graphics Laboratory"), heroCard);
    subtitleLabel->setObjectName(QStringLiteral("heroSubtitle"));

    auto* introLabel = new QLabel(
        tr("An educational desktop environment for exploring fundamental computer graphics "
           "algorithms with editable inputs, synchronized mathematical traces, and "
           "step-by-step visual inspection."),
        heroCard);
    introLabel->setObjectName(QStringLiteral("heroDescription"));
    introLabel->setWordWrap(true);

    heroLayout->addWidget(badgeLabel);
    heroLayout->addWidget(titleLabel);
    heroLayout->addWidget(subtitleLabel);
    heroLayout->addSpacing(4);
    heroLayout->addWidget(introLabel);
    mainLayout->addWidget(heroCard);

    // Laboratories section heading
    auto* labsHeading = new QLabel(tr("Core Laboratories"), container);
    labsHeading->setObjectName(QStringLiteral("sectionHeading"));
    mainLayout->addWidget(labsHeading);

    // Three laboratory cards
    auto* cardsGrid = new QGridLayout();
    cardsGrid->setContentsMargins(0, 0, 0, 0);
    cardsGrid->setHorizontalSpacing(16);
    cardsGrid->setVerticalSpacing(16);

    QPushButton* rasterButton = nullptr;
    QWidget* rasterCard = createLabCard(
        tr("MODULE 01"),
        tr("Rasterization"),
        tr("Scan-conversion algorithms for lines, circles, and ellipses, connecting "
           "incremental decision parameters to discrete pixel coordinates."),
        tr("Open Rasterization Lab"),
        QStringLiteral("cardBtnRasterization"),
        &rasterButton);

    QPushButton* transformButton = nullptr;
    QWidget* transformCard = createLabCard(
        tr("MODULE 02"),
        tr("Transformations"),
        tr("2D homogeneous 3x3 matrix operations, composite transformation ordering, "
           "and rotation about arbitrary pivot points."),
        tr("Open Transformations Lab"),
        QStringLiteral("cardBtnTransformations"),
        &transformButton);

    QPushButton* clippingButton = nullptr;
    QWidget* clippingCard = createLabCard(
        tr("MODULE 03"),
        tr("Clipping"),
        tr("Point, line, and polygon clipping algorithms alongside analytical "
           "window-to-viewport coordinate mapping."),
        tr("Open Clipping Lab"),
        QStringLiteral("cardBtnClipping"),
        &clippingButton);

    connect(rasterButton, &QPushButton::clicked, this, &DashboardPage::rasterizationRequested);
    connect(transformButton, &QPushButton::clicked, this, &DashboardPage::transformationsRequested);
    connect(clippingButton, &QPushButton::clicked, this, &DashboardPage::clippingRequested);

    rasterCard->setProperty("targetAction", 0);
    transformCard->setProperty("targetAction", 1);
    clippingCard->setProperty("targetAction", 2);
    rasterCard->setCursor(Qt::PointingHandCursor);
    transformCard->setCursor(Qt::PointingHandCursor);
    clippingCard->setCursor(Qt::PointingHandCursor);
    rasterCard->installEventFilter(this);
    transformCard->installEventFilter(this);
    clippingCard->installEventFilter(this);

    cardsGrid->addWidget(rasterCard, 0, 0);
    cardsGrid->addWidget(transformCard, 0, 1);
    cardsGrid->addWidget(clippingCard, 0, 2);
    cardsGrid->setColumnStretch(0, 1);
    cardsGrid->setColumnStretch(1, 1);
    cardsGrid->setColumnStretch(2, 1);
    mainLayout->addLayout(cardsGrid);

    // Educational purpose card
    auto* purposeCard = new QFrame(container);
    purposeCard->setObjectName(QStringLiteral("infoCard"));
    auto* purposeLayout = new QVBoxLayout(purposeCard);
    purposeLayout->setContentsMargins(22, 18, 22, 18);
    purposeLayout->setSpacing(8);

    auto* purposeTitle = new QLabel(tr("Educational Purpose"), purposeCard);
    purposeTitle->setObjectName(QStringLiteral("cardTitle"));

    auto* purposeBody = new QLabel(
        tr("GRAPHICS LAB focuses on explainable execution rather than black-box drawing. "
           "Each laboratory links mathematical formulas, decision variables, coordinate "
           "updates, and rendered output in one unified workspace."),
        purposeCard);
    purposeBody->setObjectName(QStringLiteral("cardDescription"));
    purposeBody->setWordWrap(true);

    purposeLayout->addWidget(purposeTitle);
    purposeLayout->addWidget(purposeBody);
    mainLayout->addWidget(purposeCard);

    mainLayout->addStretch(1);

    scrollArea->setWidget(container);
    rootLayout->addWidget(scrollArea);
}

QWidget* DashboardPage::createLabCard(const QString& tag,
                                      const QString& title,
                                      const QString& description,
                                      const QString& actionText,
                                      const QString& buttonObjectName,
                                      QPushButton** outButton)
{
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("labCard"));
    card->setMinimumWidth(200);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(10);

    auto* tagLabel = new QLabel(tag, card);
    tagLabel->setObjectName(QStringLiteral("cardTag"));

    auto* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName(QStringLiteral("cardTitle"));

    auto* descLabel = new QLabel(description, card);
    descLabel->setObjectName(QStringLiteral("cardDescription"));
    descLabel->setWordWrap(true);

    auto* actionButton = new QPushButton(actionText, card);
    actionButton->setObjectName(buttonObjectName);
    actionButton->setProperty("cardAction", true);
    actionButton->setCursor(Qt::PointingHandCursor);

    layout->addWidget(tagLabel);
    layout->addWidget(titleLabel);
    layout->addWidget(descLabel);
    layout->addStretch(1);
    layout->addSpacing(4);
    layout->addWidget(actionButton);

    if (outButton) {
        *outButton = actionButton;
    }

    return card;
}

bool DashboardPage::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::MouseButtonRelease) {
        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        auto* card = qobject_cast<QWidget*>(watched);
        if (card && mouseEvent->button() == Qt::LeftButton && card->rect().contains(mouseEvent->pos())) {
            switch (card->property("targetAction").toInt()) {
            case 0:
                emit rasterizationRequested();
                return true;
            case 1:
                emit transformationsRequested();
                return true;
            case 2:
                emit clippingRequested();
                return true;
            default:
                break;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}
