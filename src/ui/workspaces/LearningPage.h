#pragma once

#include <QWidget>

#include <array>
#include <vector>

class QFrame;
class QLabel;
class QPushButton;
class QTabWidget;
class QVBoxLayout;

class LearningPage : public QWidget {
    Q_OBJECT

public:
    explicit LearningPage(QWidget* parent = nullptr);

    QTabWidget* tabs() const;

signals:
    void backToDashboardRequested();

protected:
    void changeEvent(QEvent* event) override;

private:
    struct SectionCardRefs {
        QLabel* tag = nullptr;
        QLabel* title = nullptr;
    };

    struct ConceptRowRefs {
        QLabel* title = nullptr;
        QLabel* body = nullptr;
    };

    QWidget* createQuickStartTab(QWidget* parent);
    QWidget* createAlgorithmReferenceTab(QWidget* parent);
    QWidget* createAboutTab(QWidget* parent);

    QFrame* createSectionCard(QWidget* parent, QVBoxLayout** outLayout, SectionCardRefs* outRefs);
    void addConceptRow(QVBoxLayout* layout, QWidget* parent, ConceptRowRefs* outRefs);
    void retranslateUi();
    void updateCornerWidgetPosition();

    QTabWidget* m_tabs = nullptr;
    QWidget* m_cornerWidget = nullptr;
    QPushButton* m_backButton = nullptr;

    SectionCardRefs m_qsIntroCard;
    QLabel* m_qsIntroDesc = nullptr;
    SectionCardRefs m_qsStepsCard;
    std::array<ConceptRowRefs, 6> m_qsSteps;

    SectionCardRefs m_refRasterCard;
    std::array<ConceptRowRefs, 7> m_refRasterRows;
    SectionCardRefs m_refTransformCard;
    std::array<ConceptRowRefs, 3> m_refTransformRows;
    SectionCardRefs m_refClippingCard;
    std::array<ConceptRowRefs, 5> m_refClippingRows;
    SectionCardRefs m_refFoundationsCard;
    std::array<ConceptRowRefs, 5> m_refFoundationsRows;

    SectionCardRefs m_aboutIdentityCard;
    QLabel* m_aboutSubtitleLabel = nullptr;
    QLabel* m_aboutPurposeLabel = nullptr;
    SectionCardRefs m_aboutTechCard;
    std::array<QLabel*, 5> m_aboutKeyLabels{};
    std::array<QLabel*, 5> m_aboutValLabels{};
};
