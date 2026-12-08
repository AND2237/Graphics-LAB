#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QTimer;

class PlaybackBar : public QWidget {
    Q_OBJECT

public:
    explicit PlaybackBar(QWidget* parent = nullptr);

    void setStepCount(int count);
    int stepCount() const;

    void setCurrentStep(int index);
    int currentStep() const;

    bool isPlaying() const;
    int intervalMs() const;
    void setSpeedIndex(int index);
    int speedIndex() const;

public slots:
    void restart();
    void previousStep();
    void nextStep();
    void play();
    void pause();
    void togglePlayPause();

signals:
    void stepChanged(int index);
    void playbackStateChanged(bool playing);

private slots:
    void onTimerTick();
    void onSpeedChanged(int index);

private:
    void updateControls();
    void setStepInternal(int index);

    QPushButton* m_restartButton = nullptr;
    QPushButton* m_previousButton = nullptr;
    QPushButton* m_playPauseButton = nullptr;
    QPushButton* m_nextButton = nullptr;
    QLabel* m_speedLabel = nullptr;
    QComboBox* m_speedCombo = nullptr;
    QLabel* m_stepLabel = nullptr;
    QTimer* m_timer = nullptr;

    int m_stepCount = 0;
    int m_currentStep = -1;
    bool m_playing = false;

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslateUi();
};
