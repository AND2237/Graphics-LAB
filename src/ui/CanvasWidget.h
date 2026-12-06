#pragma once

#include "core/GeometryTypes.h"

#include <QPointF>
#include <QWidget>

#include <optional>
#include <utility>
#include <vector>

class CanvasWidget : public QWidget {
    Q_OBJECT

public:
    explicit CanvasWidget(QWidget* parent = nullptr);

    void setWorldBounds(const Rect2d& bounds);
    Rect2d worldBounds() const;

    void setPlottedPixels(const std::vector<Point2i>& pixels);
    void clearPlottedPixels();
    const std::vector<Point2i>& plottedPixels() const;

    void setCurrentPixel(const Point2i& pixel);
    void clearCurrentPixel();
    std::optional<Point2i> currentPixel() const;

    void setCurrentPixels(const std::vector<Point2i>& pixels);
    void clearCurrentPixels();
    const std::vector<Point2i>& currentPixels() const;

    void setReferenceLine(const Point2d& start, const Point2d& end);
    void setReferenceCircle(const Point2d& center, double radius);
    void setReferenceEllipse(const Point2d& center, double rx, double ry);
    void clearReferenceGeometry();
    bool hasReferenceLine() const;
    bool hasReferenceCircle() const;
    bool hasReferenceEllipse() const;

    void setOriginalPolygon(const Polygon2d& polygon);
    void setTransformedPolygon(const Polygon2d& polygon);
    void clearPolygons();
    const Polygon2d& originalPolygon() const;
    const Polygon2d& transformedPolygon() const;

    QPointF worldToScreen(const Point2d& world) const;
    double cellSize() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    QSize sizeHint() const override;

private:
    struct ViewportMetrics {
        double cellSize = 1.0;
        double gridLeft = 0.0;
        double gridTop = 0.0;
        double gridWidth = 0.0;
        double gridHeight = 0.0;
        double gridBottom = 0.0;
    };

    struct ReferenceCircle {
        Point2d center;
        double radius = 0.0;
    };

    struct ReferenceEllipse {
        Point2d center;
        double rx = 0.0;
        double ry = 0.0;
    };

    ViewportMetrics computeMetrics() const;
    QRectF pixelCellRect(const Point2i& pixel, const ViewportMetrics& metrics) const;

    Rect2d m_worldBounds{-10.0, -10.0, 10.0, 10.0};
    std::vector<Point2i> m_plottedPixels;
    std::vector<Point2i> m_currentPixels;
    std::optional<std::pair<Point2d, Point2d>> m_referenceLine;
    std::optional<ReferenceCircle> m_referenceCircle;
    std::optional<ReferenceEllipse> m_referenceEllipse;
    Polygon2d m_originalPolygon;
    Polygon2d m_transformedPolygon;
};
