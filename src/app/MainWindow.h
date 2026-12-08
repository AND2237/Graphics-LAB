#pragma once

#include <QHash>
#include <QMainWindow>

class QButtonGroup;
class QComboBox;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTabWidget;
class DashboardPage;
class Localization;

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
    explicit MainWindow(Localization* localization, QWidget* parent = nullptr);

    PageId currentPage() const;
    void navigateTo(PageId page);
    Localization* localization() const;

protected:
    void changeEvent(QEvent* event) override;

private slots:
    void onLanguageSelectionChanged(int index);

private:
    struct PageMeta {
        QString navTitle;
        QString headerTitle;
        QString headerSubtitle;
    };

    void init(Localization* localization);
    void setupUi();
    void applyStyleSheet();
    void rebuildPageMeta();
    void retranslateUi();
    void syncLanguageSelector();
    QWidget* createSidebar();
    QWidget* createHeader();
    void registerPage(PageId id, QWidget* page, const PageMeta& meta, const QString& objectName);

    Localization* m_localization = nullptr;

    QButtonGroup* m_navGroup = nullptr;
    QStackedWidget* m_stackedWidget = nullptr;
    QTabWidget* m_rasterTabs = nullptr;
    QLabel* m_brandTitleLabel = nullptr;
    QLabel* m_brandSubtitleLabel = nullptr;
    QLabel* m_navHeadingLabel = nullptr;
    QLabel* m_languageLabel = nullptr;
    QComboBox* m_languageCombo = nullptr;
    QLabel* m_versionLabel = nullptr;
    QLabel* m_headerTitleLabel = nullptr;
    QLabel* m_headerSubtitleLabel = nullptr;
    QLabel* m_headerBadgeLabel = nullptr;
    DashboardPage* m_dashboardPage = nullptr;

    QHash<int, PageMeta> m_pageMeta;
    QHash<int, QPushButton*> m_navButtons;
    PageId m_currentPage = PageId::Dashboard;
};
