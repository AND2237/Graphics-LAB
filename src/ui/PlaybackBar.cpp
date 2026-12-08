#include "ui/PlaybackBar.h"

#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>

#include <algorithm>

PlaybackBar::PlaybackBar(QWidget* parent)
    : QWidget(parent)
    , m_timer(new QTimer(this))
{
    setObjectName(QStringLiteral("playbackBar"));

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(8);

    auto* transportRow = new QHBoxLayout();
    transportRow->setContentsMargins(0, 0, 0, 0);
    transportRow->setSpacing(8);

    m_restartButton = new QPushButton(tr("Restart"), this);
    m_restartButton->setObjectName(QStringLiteral("btnRestart"));
    m_restartButton->setCursor(Qt::PointingHandCursor);

    m_previousButton = new QPushButton(tr("Previous"), this);
    m_previousButton->setObjectName(QStringLiteral("btnPrevious"));
    m_previousButton->setCursor(Qt::PointingHandCursor);

    m_playPauseButton = new QPushButton(tr("Play"), this);
    m_playPauseButton->setObjectName(QStringLiteral("btnPlayPause"));
    m_playPauseButton->setCursor(Qt::PointingHandCursor);

    m_nextButton = new QPushButton(tr("Next"), this);
    m_nextButton->setObjectName(QStringLiteral("btnNext"));
    m_nextButton->setCursor(Qt::PointingHandCursor);

    transportRow->addWidget(m_restartButton, 1);
    transportRow->addWidget(m_previousButton, 1);
    transportRow->addWidget(m_playPauseButton, 1);
    transportRow->addWidget(m_nextButton, 1);

    auto* metaRow = new QHBoxLayout();
    metaRow->setContentsMargins(0, 0, 0, 0);
    metaRow->setSpacing(8);

    m_speedLabel = new QLabel(tr("Speed:"), this);
    m_speedLabel->setObjectName(QStringLiteral("playbackSpeedLabel"));

    m_speedCombo = new QComboBox(this);
    m_speedCombo->setObjectName(QStringLiteral("comboSpeed"));
    m_speedCombo->addItem(tr("1x"), 800);
    m_speedCombo->addItem(tr("2x"), 400);
    m_speedCombo->addItem(tr("4x"), 200);
    m_speedCombo->setCurrentIndex(0);

    m_stepLabel = new QLabel(this);
    m_stepLabel->setObjectName(QStringLiteral("lblStepCounter"));

    metaRow->addWidget(m_speedLabel);
    metaRow->addWidget(m_speedCombo);
    metaRow->addStretch(1);
    metaRow->addWidget(m_stepLabel);

    rootLayout->addLayout(transportRow);
    rootLayout->addLayout(metaRow);

    m_timer->setInterval(intervalMs());

    connect(m_restartButton, &QPushButton::clicked, this, &PlaybackBar::restart);
    connect(m_previousButton, &QPushButton::clicked, this, &PlaybackBar::previousStep);
    connect(m_playPauseButton, &QPushButton::clicked, this, &PlaybackBar::togglePlayPause);
    connect(m_nextButton, &QPushButton::clicked, this, &PlaybackBar::nextStep);
    connect(m_speedCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &PlaybackBar::onSpeedChanged);
    connect(m_timer, &QTimer::timeout, this, &PlaybackBar::onTimerTick);

    updateControls();
}

void PlaybackBar::setStepCount(int count)
{
    pause();

    if (count <= 0) {
        m_stepCount = 0;
        m_currentStep = -1;
        updateControls();
        return;
    }

    m_stepCount = count;
    m_currentStep = 0;
    updateControls();
    emit stepChanged(m_currentStep);
}

int PlaybackBar::stepCount() const
{
    return m_stepCount;
}

void PlaybackBar::setCurrentStep(int index)
{
    if (m_stepCount <= 0) {
        return;
    }

    if (m_playing) {
        pause();
    }

    const int clamped = std::clamp(index, 0, m_stepCount - 1);
    setStepInternal(clamped);
}

int PlaybackBar::currentStep() const
{
    return m_currentStep;
}

bool PlaybackBar::isPlaying() const
{
    return m_playing;
}

int PlaybackBar::intervalMs() const
{
    return m_speedCombo->currentData().toInt();
}

void PlaybackBar::setSpeedIndex(int index)
{
    if (index >= 0 && index < m_speedCombo->count()) {
        m_speedCombo->setCurrentIndex(index);
    }
}

int PlaybackBar::speedIndex() const
{
    return m_speedCombo->currentIndex();
}

void PlaybackBar::restart()
{
    pause();
    if (m_stepCount <= 0) {
        return;
    }
    setStepInternal(0);
}

void PlaybackBar::previousStep()
{
    if (m_playing) {
        pause();
    }
    if (m_stepCount <= 0 || m_currentStep <= 0) {
        return;
    }
    setStepInternal(m_currentStep - 1);
}

void PlaybackBar::nextStep()
{
    if (m_playing) {
        pause();
    }
    if (m_stepCount <= 0 || m_currentStep >= m_stepCount - 1) {
        return;
    }
    setStepInternal(m_currentStep + 1);
}

void PlaybackBar::play()
{
    if (m_playing || m_stepCount <= 1 || m_currentStep >= m_stepCount - 1) {
        return;
    }

    m_playing = true;
    m_timer->setInterval(intervalMs());
    m_timer->start();
    updateControls();
    emit playbackStateChanged(true);
}

void PlaybackBar::pause()
{
    const bool wasPlaying = m_playing;
    m_timer->stop();
    m_playing = false;
    updateControls();
    if (wasPlaying) {
        emit playbackStateChanged(false);
    }
}

void PlaybackBar::togglePlayPause()
{
    if (m_playing) {
        pause();
    } else {
        play();
    }
}

void PlaybackBar::onTimerTick()
{
    if (!m_playing || m_stepCount <= 0) {
        pause();
        return;
    }

    if (m_currentStep < m_stepCount - 1) {
        setStepInternal(m_currentStep + 1);
    }

    if (m_currentStep >= m_stepCount - 1) {
        pause();
    }
}

void PlaybackBar::onSpeedChanged(int /*index*/)
{
    m_timer->setInterval(intervalMs());
}

void PlaybackBar::setStepInternal(int index)
{
    if (index == m_currentStep) {
        updateControls();
        return;
    }

    m_currentStep = index;
    updateControls();
    emit stepChanged(m_currentStep);
}

void PlaybackBar::updateControls()
{
    const bool hasSteps = (m_stepCount > 0);
    const bool multiStep = (m_stepCount > 1);
    const bool canBack = hasSteps && (m_currentStep > 0);
    const bool canForward = hasSteps && (m_currentStep < m_stepCount - 1);

    m_restartButton->setEnabled(multiStep && (canBack || m_playing));
    m_previousButton->setEnabled(canBack);
    m_nextButton->setEnabled(canForward);
    m_playPauseButton->setEnabled(multiStep && (m_playing || canForward));
    m_playPauseButton->setText(m_playing ? tr("Pause") : tr("Play"));
    m_speedCombo->setEnabled(multiStep);

    if (hasSteps) {
        m_stepLabel->setText(tr("Step %1 / %2").arg(m_currentStep + 1).arg(m_stepCount));
    } else {
        m_stepLabel->setText(tr("No steps"));
    }
}

void PlaybackBar::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void PlaybackBar::retranslateUi()
{
    m_restartButton->setText(tr("Restart"));
    m_previousButton->setText(tr("Previous"));
    m_nextButton->setText(tr("Next"));
    if (m_speedLabel) {
        m_speedLabel->setText(tr("Speed:"));
    }
    if (m_speedCombo && m_speedCombo->count() >= 3) {
        const QSignalBlocker blocker(m_speedCombo);
        m_speedCombo->setItemText(0, tr("1x"));
        m_speedCombo->setItemText(1, tr("2x"));
        m_speedCombo->setItemText(2, tr("4x"));
    }
    updateControls();
}
