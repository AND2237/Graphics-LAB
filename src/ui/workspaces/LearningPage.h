#pragma once

#include <QWidget>

class QFrame;
class QTabWidget;
class QVBoxLayout;

class LearningPage : public QWidget {
    Q_OBJECT

public:
    explicit LearningPage(QWidget* parent = nullptr);

    QTabWidget* tabs() const;

signals:
    void backToDashboardRequested();

private:
    QWidget* createQuickStartTab(QWidget* parent);
    QWidget* createAlgorithmReferenceTab(QWidget* parent);
    QWidget* createAboutTab(QWidget* parent);

    QFrame* createSectionCard(const QString& tag,
                              const QString& title,
                              QWidget* parent,
                              QVBoxLayout** outLayout);
    void addConceptRow(QVBoxLayout* layout,
                       const QString& name,
                       const QString& description,
                       QWidget* parent);

    QTabWidget* m_tabs = nullptr;
};
