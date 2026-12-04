#pragma once

#include <QHash>
#include <QMainWindow>

class QButtonGroup;
class QLabel;
class QPushButton;
class QStackedWidget;
class DashboardPage;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    enum class PageId {
        Dashboard = 0,
        Rasterization,
        Transformations,
        Clipping,
        LearningAnalysis
    };

    explicit MainWindow(QWidget* parent = nullptr);

    PageId currentPage() const;
    void navigateTo(PageId page);

protected:
    void changeEvent(QEvent* event) override;

private:
    struct PageMeta {
        QString navTitle;
        QString headerTitle;
        QString headerSubtitle;
    };

    void setupUi();
    void applyStyleSheet();
    QWidget* createSidebar();
    QWidget* createHeader();
    void registerPage(PageId id, QWidget* page, const PageMeta& meta, const QString& objectName);

    QButtonGroup* m_navGroup = nullptr;
    QStackedWidget* m_stackedWidget = nullptr;
    QLabel* m_headerTitleLabel = nullptr;
    QLabel* m_headerSubtitleLabel = nullptr;
    DashboardPage* m_dashboardPage = nullptr;

    QHash<int, PageMeta> m_pageMeta;
    QHash<int, QPushButton*> m_navButtons;
    PageId m_currentPage = PageId::Dashboard;
};
