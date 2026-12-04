#pragma once

#include <QWidget>

class QPushButton;

class DashboardPage : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPage(QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void rasterizationRequested();
    void transformationsRequested();
    void clippingRequested();

private:
    QWidget* createLabCard(const QString& tag,
                           const QString& title,
                           const QString& description,
                           const QString& actionText,
                           const QString& buttonObjectName,
                           QPushButton** outButton);
};
