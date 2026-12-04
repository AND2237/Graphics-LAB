#pragma once

#include <QStringList>
#include <QWidget>

class PlaceholderPage : public QWidget {
    Q_OBJECT

public:
    explicit PlaceholderPage(const QString& moduleTitle,
                             const QString& moduleSummary,
                             const QStringList& plannedTopics,
                             QWidget* parent = nullptr);

signals:
    void backToDashboardRequested();
};
