#include "ui/workspaces/PlaceholderPage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

PlaceholderPage::PlaceholderPage(const QString& moduleTitle,
                                 const QString& moduleSummary,
                                 const QStringList& plannedTopics,
                                 QWidget* parent)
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
    container->setObjectName(QStringLiteral("placeholderContainer"));

    auto* outerLayout = new QVBoxLayout(container);
    outerLayout->setContentsMargins(28, 28, 28, 28);
    outerLayout->setSpacing(16);

    auto* card = new QFrame(container);
    card->setObjectName(QStringLiteral("placeholderCard"));
    card->setMaximumWidth(720);

    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(26, 24, 26, 24);
    cardLayout->setSpacing(12);

    auto* statusBadge = new QLabel(tr("IMPLEMENTATION IN PROGRESS"), card);
    statusBadge->setObjectName(QStringLiteral("statusBadge"));
    statusBadge->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

    auto* titleLabel = new QLabel(moduleTitle, card);
    titleLabel->setObjectName(QStringLiteral("placeholderTitle"));

    auto* summaryLabel = new QLabel(moduleSummary, card);
    summaryLabel->setObjectName(QStringLiteral("placeholderSummary"));
    summaryLabel->setWordWrap(true);

    auto* noticeBox = new QFrame(card);
    noticeBox->setObjectName(QStringLiteral("noticeBox"));
    auto* noticeLayout = new QVBoxLayout(noticeBox);
    noticeLayout->setContentsMargins(14, 12, 14, 12);
    noticeLayout->setSpacing(4);

    auto* noticeLabel = new QLabel(
        tr("This module is scheduled for an upcoming work package. "
           "Algorithm engines, step traces, and interactive canvas controls "
           "are not active in this application foundation."),
        noticeBox);
    noticeLabel->setObjectName(QStringLiteral("noticeText"));
    noticeLabel->setWordWrap(true);
    noticeLayout->addWidget(noticeLabel);

    cardLayout->addWidget(statusBadge);
    cardLayout->addWidget(titleLabel);
    cardLayout->addWidget(summaryLabel);
    cardLayout->addSpacing(4);
    cardLayout->addWidget(noticeBox);

    if (!plannedTopics.isEmpty()) {
        cardLayout->addSpacing(4);
        auto* scopeHeading = new QLabel(tr("Planned Module Scope"), card);
        scopeHeading->setObjectName(QStringLiteral("scopeHeading"));
        cardLayout->addWidget(scopeHeading);

        for (const QString& topic : plannedTopics) {
            auto* topicLabel = new QLabel(QStringLiteral("• ") + topic, card);
            topicLabel->setObjectName(QStringLiteral("scopeItem"));
            topicLabel->setWordWrap(true);
            cardLayout->addWidget(topicLabel);
        }
    }

    cardLayout->addSpacing(8);

    auto* footerLayout = new QHBoxLayout();
    footerLayout->setContentsMargins(0, 0, 0, 0);
    auto* backButton = new QPushButton(tr("Return to Dashboard"), card);
    backButton->setObjectName(QStringLiteral("secondaryActionButton"));
    backButton->setCursor(Qt::PointingHandCursor);
    connect(backButton, &QPushButton::clicked, this, &PlaceholderPage::backToDashboardRequested);
    footerLayout->addWidget(backButton);
    footerLayout->addStretch(1);

    cardLayout->addLayout(footerLayout);

    outerLayout->addWidget(card);
    outerLayout->addStretch(1);

    scrollArea->setWidget(container);
    rootLayout->addWidget(scrollArea);
}
