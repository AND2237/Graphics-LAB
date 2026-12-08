#pragma once

#include <QWidget>

class QLabel;
class QPushButton;

class DashboardPage : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPage(QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void changeEvent(QEvent* event) override;

signals:
    void rasterizationRequested();
    void transformationsRequested();
    void clippingRequested();

private:
    struct LabCardRefs {
        QLabel* tag = nullptr;
        QLabel* title = nullptr;
        QLabel* description = nullptr;
        QPushButton* button = nullptr;
    };

    QWidget* createLabCard(const QString& buttonObjectName, LabCardRefs* outRefs);
    void retranslateUi();

    QLabel* m_badgeLabel = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_subtitleLabel = nullptr;
    QLabel* m_introLabel = nullptr;
    QLabel* m_labsHeading = nullptr;
    LabCardRefs m_rasterCard;
    LabCardRefs m_transformCard;
    LabCardRefs m_clippingCard;
    QLabel* m_purposeTitle = nullptr;
    QLabel* m_purposeBody = nullptr;
};
