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
    mainLayout->setContentsMargins(22, 20, 22, 24);
    mainLayout->setSpacing(18);

    // Hero / Introduction card
    auto* heroCard = new QFrame(container);
    heroCard->setObjectName(QStringLiteral("heroCard"));
    auto* heroLayout = new QVBoxLayout(heroCard);
    heroLayout->setContentsMargins(24, 22, 24, 22);
    heroLayout->setSpacing(8);

    m_badgeLabel = new QLabel(heroCard);
    m_badgeLabel->setObjectName(QStringLiteral("heroBadge"));

    m_titleLabel = new QLabel(heroCard);
    m_titleLabel->setObjectName(QStringLiteral("heroTitle"));

    m_subtitleLabel = new QLabel(heroCard);
    m_subtitleLabel->setObjectName(QStringLiteral("heroSubtitle"));

    m_introLabel = new QLabel(heroCard);
    m_introLabel->setObjectName(QStringLiteral("heroDescription"));
    m_introLabel->setWordWrap(true);

    heroLayout->addWidget(m_badgeLabel);
    heroLayout->addWidget(m_titleLabel);
    heroLayout->addWidget(m_subtitleLabel);
    heroLayout->addSpacing(4);
    heroLayout->addWidget(m_introLabel);
    mainLayout->addWidget(heroCard);

    // Laboratories section heading
    m_labsHeading = new QLabel(container);
    m_labsHeading->setObjectName(QStringLiteral("sectionHeading"));
    mainLayout->addWidget(m_labsHeading);

    // Three laboratory cards
    auto* cardsGrid = new QGridLayout();
    cardsGrid->setContentsMargins(0, 0, 0, 0);
    cardsGrid->setHorizontalSpacing(12);
    cardsGrid->setVerticalSpacing(12);

    QWidget* rasterCard = createLabCard(QStringLiteral("cardBtnRasterization"), &m_rasterCard);
    QWidget* transformCard = createLabCard(QStringLiteral("cardBtnTransformations"), &m_transformCard);
    QWidget* clippingCard = createLabCard(QStringLiteral("cardBtnClipping"), &m_clippingCard);

    connect(m_rasterCard.button, &QPushButton::clicked, this, &DashboardPage::rasterizationRequested);
    connect(m_transformCard.button, &QPushButton::clicked, this, &DashboardPage::transformationsRequested);
    connect(m_clippingCard.button, &QPushButton::clicked, this, &DashboardPage::clippingRequested);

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

    m_purposeTitle = new QLabel(purposeCard);
    m_purposeTitle->setObjectName(QStringLiteral("cardTitle"));

    m_purposeBody = new QLabel(purposeCard);
    m_purposeBody->setObjectName(QStringLiteral("cardDescription"));
    m_purposeBody->setWordWrap(true);

    purposeLayout->addWidget(m_purposeTitle);
    purposeLayout->addWidget(m_purposeBody);
    mainLayout->addWidget(purposeCard);

    mainLayout->addStretch(1);

    scrollArea->setWidget(container);
    rootLayout->addWidget(scrollArea);

    retranslateUi();
}

QWidget* DashboardPage::createLabCard(const QString& buttonObjectName, LabCardRefs* outRefs)
{
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("labCard"));
    card->setMinimumWidth(176);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 16, 14, 16);
    layout->setSpacing(10);

    auto* tagLabel = new QLabel(card);
    tagLabel->setObjectName(QStringLiteral("cardTag"));

    auto* titleLabel = new QLabel(card);
    titleLabel->setObjectName(QStringLiteral("cardTitle"));

    auto* descLabel = new QLabel(card);
    descLabel->setObjectName(QStringLiteral("cardDescription"));
    descLabel->setWordWrap(true);

    auto* actionButton = new QPushButton(card);
    actionButton->setObjectName(buttonObjectName);
    actionButton->setProperty("cardAction", true);
    actionButton->setCursor(Qt::PointingHandCursor);

    layout->addWidget(tagLabel);
    layout->addWidget(titleLabel);
    layout->addWidget(descLabel);
    layout->addStretch(1);
    layout->addSpacing(4);
    layout->addWidget(actionButton);

    if (outRefs) {
        outRefs->tag = tagLabel;
        outRefs->title = titleLabel;
        outRefs->description = descLabel;
        outRefs->button = actionButton;
    }

    return card;
}

void DashboardPage::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (!event) {
        return;
    }
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    } else if (event->type() == QEvent::LayoutDirectionChange) {
        if (m_titleLabel) {
            m_titleLabel->setAlignment((isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
        }
    }
}

void DashboardPage::retranslateUi()
{
    if (m_titleLabel) {
        m_titleLabel->setAlignment((isRightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
    }
    m_badgeLabel->setText(tr("COMPUTER GRAPHICS WORKSPACE"));
    m_titleLabel->setText(tr("GRAPHICS LAB"));
    m_subtitleLabel->setText(tr("Interactive Computer Graphics Laboratory"));
    m_introLabel->setText(tr(
        "An educational desktop environment for exploring fundamental computer graphics "
        "algorithms with editable inputs, synchronized mathematical traces, and "
        "step-by-step visual inspection."));
    m_labsHeading->setText(tr("Core Laboratories"));

    m_rasterCard.tag->setText(tr("MODULE 01"));
    m_rasterCard.title->setText(tr("Rasterization"));
    m_rasterCard.description->setText(tr(
        "Scan-conversion algorithms for lines, circles, and ellipses, connecting "
        "incremental decision parameters to discrete pixel coordinates."));
    m_rasterCard.button->setText(tr("Open Rasterization Lab"));

    m_transformCard.tag->setText(tr("MODULE 02"));
    m_transformCard.title->setText(tr("Transformations"));
    m_transformCard.description->setText(tr(
        "2D homogeneous 3x3 matrix operations, composite transformation ordering, "
        "and rotation about arbitrary pivot points."));
    m_transformCard.button->setText(tr("Open Transformations Lab"));

    m_clippingCard.tag->setText(tr("MODULE 03"));
    m_clippingCard.title->setText(tr("Clipping"));
    m_clippingCard.description->setText(tr(
        "Point, line, and polygon clipping algorithms alongside analytical "
        "window-to-viewport coordinate mapping."));
    m_clippingCard.button->setText(tr("Open Clipping Lab"));

    m_purposeTitle->setText(tr("Educational Purpose"));
    m_purposeBody->setText(tr(
        "GRAPHICS LAB focuses on explainable execution rather than black-box drawing. "
        "Each laboratory links mathematical formulas, decision variables, coordinate "
        "updates, and rendered output in one unified workspace."));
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
