#include "ui/CanvasWidget.h"

#include <QEvent>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QPainter>
#include <QPaintEvent>
#include <QVector>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
double computeCanvasPadding(int width, int height)
{
    return std::clamp(std::min(width, height) * 0.10, 36.0, 42.0);
}

double rectIntersectionArea(const QRectF& a, const QRectF& b)
{
    const QRectF inter = a.intersected(b);
    if (inter.isEmpty()) {
        return 0.0;
    }
    return inter.width() * inter.height();
}

QRectF placeBoxBadge(const QRectF& boxRect,
                     double pillWidth,
                     double pillHeight,
                     double widgetWidth,
                     double widgetHeight,
                     double gridTop,
                     const QVector<QRectF>& avoidRects)
{
    auto makeClamped = [&](double x, double y) {
        const double cx = std::clamp(x, 2.0, std::max(2.0, widgetWidth - pillWidth - 2.0));
        const double cy = std::clamp(y, 2.0, std::max(2.0, widgetHeight - pillHeight - 2.0));
        return QRectF(cx, cy, pillWidth, pillHeight);
    };

    QVector<QRectF> candidates;
    if (boxRect.top() > gridTop + pillHeight + 3.0) {
        candidates.append(makeClamped(boxRect.left() + 2.0, boxRect.top() - pillHeight - 2.0));
        candidates.append(makeClamped(boxRect.right() - pillWidth - 2.0, boxRect.top() - pillHeight - 2.0));
    }
    candidates.append(makeClamped(boxRect.left() + 2.0, boxRect.bottom() + 2.0));
    candidates.append(makeClamped(boxRect.right() - pillWidth - 2.0, boxRect.bottom() + 2.0));
    candidates.append(makeClamped(boxRect.left() + 4.0, boxRect.top() + 3.0));
    candidates.append(makeClamped(boxRect.right() - pillWidth - 4.0, boxRect.top() + 3.0));
    candidates.append(makeClamped(boxRect.left() + 4.0, boxRect.bottom() - pillHeight - 3.0));
    candidates.append(makeClamped(boxRect.right() - pillWidth - 4.0, boxRect.bottom() - pillHeight - 3.0));

    QRectF best = candidates.front();
    double bestPenalty = std::numeric_limits<double>::infinity();
    for (const QRectF& cand : candidates) {
        double penalty = 0.0;
        for (const QRectF& avoid : avoidRects) {
            penalty += rectIntersectionArea(cand.adjusted(-2.0, -2.0, 2.0, 2.0), avoid);
        }
        if (penalty <= 0.0) {
            return cand;
        }
        if (penalty < bestPenalty) {
            bestPenalty = penalty;
            best = cand;
        }
    }
    return best;
}
}

CanvasWidget::CanvasWidget(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("canvasWidget"));
    setLayoutDirection(Qt::LeftToRight);
    setMinimumSize(210, 210);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void CanvasWidget::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::LanguageChange) {
        update();
    }
}

void CanvasWidget::setWorldBounds(const Rect2d& bounds)
{
    if (!bounds.isValid()) {
        return;
    }
    m_worldBounds = bounds;
    update();
}

Rect2d CanvasWidget::worldBounds() const
{
    return m_worldBounds;
}

void CanvasWidget::setPlottedPixels(const std::vector<Point2i>& pixels)
{
    m_plottedPixels = pixels;
    update();
}

void CanvasWidget::clearPlottedPixels()
{
    m_plottedPixels.clear();
    update();
}

const std::vector<Point2i>& CanvasWidget::plottedPixels() const
{
    return m_plottedPixels;
}

void CanvasWidget::setCurrentPixel(const Point2i& pixel)
{
    m_currentPixels = {pixel};
    update();
}

void CanvasWidget::clearCurrentPixel()
{
    clearCurrentPixels();
}

std::optional<Point2i> CanvasWidget::currentPixel() const
{
    if (m_currentPixels.empty()) {
        return std::nullopt;
    }
    return m_currentPixels.front();
}

void CanvasWidget::setCurrentPixels(const std::vector<Point2i>& pixels)
{
    m_currentPixels = pixels;
    update();
}

void CanvasWidget::clearCurrentPixels()
{
    m_currentPixels.clear();
    update();
}

const std::vector<Point2i>& CanvasWidget::currentPixels() const
{
    return m_currentPixels;
}

void CanvasWidget::setReferenceLine(const Point2d& start, const Point2d& end)
{
    m_referenceLine = std::make_pair(start, end);
    update();
}

void CanvasWidget::setReferenceCircle(const Point2d& center, double radius)
{
    if (radius <= 0.0) {
        m_referenceCircle.reset();
    } else {
        m_referenceCircle = ReferenceCircle{center, radius};
    }
    update();
}

void CanvasWidget::setReferenceEllipse(const Point2d& center, double rx, double ry)
{
    if (rx < 0.0 || ry < 0.0 || (rx == 0.0 && ry == 0.0)) {
        m_referenceEllipse.reset();
    } else {
        m_referenceEllipse = ReferenceEllipse{center, rx, ry};
    }
    update();
}

void CanvasWidget::clearReferenceGeometry()
{
    m_referenceLine.reset();
    m_referenceCircle.reset();
    m_referenceEllipse.reset();
    update();
}

bool CanvasWidget::hasReferenceLine() const
{
    return m_referenceLine.has_value();
}

bool CanvasWidget::hasReferenceCircle() const
{
    return m_referenceCircle.has_value();
}

bool CanvasWidget::hasReferenceEllipse() const
{
    return m_referenceEllipse.has_value();
}

void CanvasWidget::setOriginalPolygon(const Polygon2d& polygon)
{
    m_originalPolygon = polygon;
    update();
}

void CanvasWidget::setTransformedPolygon(const Polygon2d& polygon)
{
    m_transformedPolygon = polygon;
    update();
}

void CanvasWidget::clearPolygons()
{
    m_originalPolygon.clear();
    m_transformedPolygon.clear();
    update();
}

const Polygon2d& CanvasWidget::originalPolygon() const
{
    return m_originalPolygon;
}

const Polygon2d& CanvasWidget::transformedPolygon() const
{
    return m_transformedPolygon;
}

void CanvasWidget::setClipWindow(const Rect2d& window, ClipBoundary highlightedBoundary)
{
    m_clipWindow = window;
    m_highlightedBoundary = highlightedBoundary;
    update();
}

void CanvasWidget::clearClipWindow()
{
    m_clipWindow.reset();
    m_highlightedBoundary = ClipBoundary::None;
    update();
}

std::optional<Rect2d> CanvasWidget::clipWindow() const
{
    return m_clipWindow;
}

ClipBoundary CanvasWidget::highlightedClipBoundary() const
{
    return m_highlightedBoundary;
}

void CanvasWidget::setViewportWindow(const Rect2d& viewport)
{
    m_viewportWindow = viewport;
    update();
}

void CanvasWidget::clearViewportWindow()
{
    m_viewportWindow.reset();
    update();
}

std::optional<Rect2d> CanvasWidget::viewportWindow() const
{
    return m_viewportWindow;
}

void CanvasWidget::setClipPoint(const Point2d& point, std::optional<bool> accepted)
{
    m_clipPoint = ClipPointState{point, accepted};
    update();
}

void CanvasWidget::clearClipPoint()
{
    m_clipPoint.reset();
    update();
}

std::optional<Point2d> CanvasWidget::clipPoint() const
{
    return m_clipPoint.has_value() ? std::optional<Point2d>(m_clipPoint->point) : std::nullopt;
}

std::optional<bool> CanvasWidget::clipPointAccepted() const
{
    return m_clipPoint.has_value() ? m_clipPoint->accepted : std::nullopt;
}

void CanvasWidget::setOriginalSegment(const Point2d& p1, const Point2d& p2)
{
    m_originalSegment = std::make_pair(p1, p2);
    update();
}

void CanvasWidget::clearOriginalSegment()
{
    m_originalSegment.reset();
    update();
}

bool CanvasWidget::hasOriginalSegment() const
{
    return m_originalSegment.has_value();
}

void CanvasWidget::setClippedSegment(const Point2d& p1, const Point2d& p2, bool accepted)
{
    m_clippedSegment = ClippedSegmentState{p1, p2, accepted};
    update();
}

void CanvasWidget::clearClippedSegment()
{
    m_clippedSegment.reset();
    update();
}

bool CanvasWidget::hasClippedSegment() const
{
    return m_clippedSegment.has_value();
}

void CanvasWidget::setHighlightPoint(const Point2d& point)
{
    m_highlightPoint = point;
    update();
}

void CanvasWidget::clearHighlightPoint()
{
    m_highlightPoint.reset();
    update();
}

std::optional<Point2d> CanvasWidget::highlightPoint() const
{
    return m_highlightPoint;
}

void CanvasWidget::clearClippingOverlays()
{
    m_clipWindow.reset();
    m_highlightedBoundary = ClipBoundary::None;
    m_viewportWindow.reset();
    m_clipPoint.reset();
    m_originalSegment.reset();
    m_clippedSegment.reset();
    m_highlightPoint.reset();
    m_originalPolygon.clear();
    m_transformedPolygon.clear();
    update();
}

QPointF CanvasWidget::worldToScreen(const Point2d& world) const
{
    const ViewportMetrics m = computeMetrics();
    const double sx = m.gridLeft + (world.x - (m_worldBounds.xmin - 0.5)) * m.cellSize;
    const double sy = m.gridBottom - (world.y - (m_worldBounds.ymin - 0.5)) * m.cellSize;
    return QPointF(sx, sy);
}

double CanvasWidget::cellSize() const
{
    return computeMetrics().cellSize;
}

QSize CanvasWidget::sizeHint() const
{
    return QSize(380, 290);
}

CanvasWidget::ViewportMetrics CanvasWidget::computeMetrics() const
{
    ViewportMetrics m;
    const double pad = computeCanvasPadding(width(), height());
    const double availW = std::max(1.0, static_cast<double>(width()) - 2.0 * pad);
    const double availH = std::max(1.0, static_cast<double>(height()) - 2.0 * pad);

    const double worldCols = m_worldBounds.width() + 1.0;
    const double worldRows = m_worldBounds.height() + 1.0;

    m.cellSize = std::max(1.0, std::min(availW / worldCols, availH / worldRows));
    m.gridWidth = m.cellSize * worldCols;
    m.gridHeight = m.cellSize * worldRows;
    m.gridLeft = (static_cast<double>(width()) - m.gridWidth) * 0.5;
    m.gridTop = (static_cast<double>(height()) - m.gridHeight) * 0.5;
    m.gridBottom = m.gridTop + m.gridHeight;
    return m;
}

QRectF CanvasWidget::pixelCellRect(const Point2i& pixel, const ViewportMetrics& metrics) const
{
    const QPointF center = worldToScreen(Point2d{static_cast<double>(pixel.x), static_cast<double>(pixel.y)});
    const double half = 0.5 * metrics.cellSize;
    return QRectF(center.x() - half, center.y() - half, metrics.cellSize, metrics.cellSize);
}

void CanvasWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    // Canvas widget background
    painter.fillRect(rect(), QColor(QStringLiteral("#FFFFFF")));

    const ViewportMetrics m = computeMetrics();
    const QRectF gridRect(m.gridLeft, m.gridTop, m.gridWidth, m.gridHeight);

    // Subtle workspace backdrop for the coordinate grid
    painter.fillRect(gridRect, QColor(QStringLiteral("#FAFBFD")));

    const int minX = static_cast<int>(std::ceil(m_worldBounds.xmin));
    const int maxX = static_cast<int>(std::floor(m_worldBounds.xmax));
    const int minY = static_cast<int>(std::ceil(m_worldBounds.ymin));
    const int maxY = static_cast<int>(std::floor(m_worldBounds.ymax));

    // Pixel grid lines (cell boundaries at integer +/- 0.5)
    const int gridStep = (m.cellSize < 4.5) ? 5 : 1;
    painter.setPen(QPen(QColor(QStringLiteral("#E2E8F0")), 1.0));
    for (int x = minX; x <= maxX + 1; x += gridStep) {
        const double sx = worldToScreen(Point2d{static_cast<double>(x) - 0.5, 0.0}).x();
        painter.drawLine(QPointF(sx, m.gridTop), QPointF(sx, m.gridBottom));
    }
    for (int y = minY; y <= maxY + 1; y += gridStep) {
        const double sy = worldToScreen(Point2d{0.0, static_cast<double>(y) - 0.5}).y();
        painter.drawLine(QPointF(m.gridLeft, sy), QPointF(m.gridLeft + m.gridWidth, sy));
    }

    // Coordinate axes passing through (0, 0)
    const QPointF originScreen = worldToScreen(Point2d{0.0, 0.0});
    QPen axisPen(QColor(QStringLiteral("#64748B")), 1.5);
    painter.setPen(axisPen);
    if (m_worldBounds.ymin - 0.5 <= 0.0 && m_worldBounds.ymax + 0.5 >= 0.0) {
        painter.drawLine(QPointF(m.gridLeft, originScreen.y()),
                         QPointF(m.gridLeft + m.gridWidth, originScreen.y()));
    }
    if (m_worldBounds.xmin - 0.5 <= 0.0 && m_worldBounds.xmax + 0.5 >= 0.0) {
        painter.drawLine(QPointF(originScreen.x(), m.gridTop),
                         QPointF(originScreen.x(), m.gridBottom));
    }

    // Outer grid border
    painter.setPen(QPen(QColor(QStringLiteral("#CBD5E1")), 1.0));
    painter.drawRect(gridRect);

    // Numeric coordinate labels (adaptive interval to avoid overlap on small sizes)
    int labelStep = 1;
    if (m.cellSize < 3.0) {
        labelStep = 50;
    } else if (m.cellSize < 5.0) {
        labelStep = 20;
    } else if (m.cellSize < 8.0) {
        labelStep = 10;
    } else if (m.cellSize < 14.0) {
        labelStep = 5;
    } else if (m.cellSize < 24.0) {
        labelStep = 2;
    }

    QFont labelFont = font();
    labelFont.setPointSize(8);
    painter.setFont(labelFont);
    painter.setPen(QColor(QStringLiteral("#475569")));

    painter.save();
    painter.setLayoutDirection(Qt::LeftToRight);

    for (int x = minX; x <= maxX; ++x) {
        if (x % labelStep != 0) {
            continue;
        }
        const double sx = worldToScreen(Point2d{static_cast<double>(x), 0.0}).x();
        const QRectF tickRect(sx - 16.0, m.gridBottom + 4.0, 32.0, 18.0);
        painter.drawText(tickRect,
                         Qt::AlignHCenter | Qt::AlignTop | Qt::TextForceLeftToRight,
                         QString::number(x));
    }

    for (int y = minY; y <= maxY; ++y) {
        if (y % labelStep != 0) {
            continue;
        }
        const double sy = worldToScreen(Point2d{0.0, static_cast<double>(y)}).y();
        const double tickLeft = std::max(1.0, m.gridLeft - 33.0);
        const double tickWidth = std::max(24.0, m.gridLeft - tickLeft - 5.0);
        const QRectF tickRect(tickLeft, sy - 9.0, tickWidth, 18.0);
        painter.drawText(tickRect,
                         Qt::AlignRight | Qt::AlignVCenter | Qt::TextForceLeftToRight,
                         QString::number(y));
    }

    // Axis titles (+X right, +Y up)
    QFont axisFont = font();
    axisFont.setPointSize(9);
    axisFont.setBold(true);
    painter.setFont(axisFont);
    painter.setPen(QColor(QStringLiteral("#0F2338")));
    painter.drawText(QRectF(m.gridLeft + m.gridWidth + 6.0, originScreen.y() - 10.0, 22.0, 20.0),
                     Qt::AlignLeft | Qt::AlignVCenter | Qt::TextForceLeftToRight,
                     QStringLiteral("X"));
    painter.drawText(QRectF(originScreen.x() - 12.0, m.gridTop - 24.0, 24.0, 20.0),
                     Qt::AlignHCenter | Qt::AlignBottom | Qt::TextForceLeftToRight,
                     QStringLiteral("Y"));

    painter.restore();

    // Origin marker
    if (m_worldBounds.contains(Point2d{0.0, 0.0})) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(QColor(QStringLiteral("#0F2338")), 1.2));
        painter.setBrush(QColor(QStringLiteral("#FFFFFF")));
        painter.drawEllipse(originScreen, 3.0, 3.0);
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    // Plotted raster pixels (cumulative)
    const double inset = std::clamp(m.cellSize * 0.1, 1.0, 3.0);
    painter.setBrush(QColor(QStringLiteral("#1A6B7C")));
    painter.setPen(QPen(QColor(QStringLiteral("#0F4C59")), 1.0));
    for (const Point2i& p : m_plottedPixels) {
        if (static_cast<double>(p.x) < m_worldBounds.xmin - 0.5 ||
            static_cast<double>(p.x) > m_worldBounds.xmax + 0.5 ||
            static_cast<double>(p.y) < m_worldBounds.ymin - 0.5 ||
            static_cast<double>(p.y) > m_worldBounds.ymax + 0.5) {
            continue;
        }
        const QRectF cell = pixelCellRect(p, m).adjusted(inset, inset, -inset, -inset);
        painter.drawRect(cell);
    }

    // Optional reference / ideal geometry overlay
    if (m_referenceLine.has_value()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF p1 = worldToScreen(m_referenceLine->first);
        const QPointF p2 = worldToScreen(m_referenceLine->second);
        QPen refPen(QColor(QStringLiteral("#2563EB")), 1.75, Qt::DashLine);
        painter.setPen(refPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(p1, p2);
        painter.setBrush(QColor(QStringLiteral("#2563EB")));
        painter.drawEllipse(p1, 3.0, 3.0);
        painter.drawEllipse(p2, 3.0, 3.0);
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    if (m_referenceCircle.has_value()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF centerScreen = worldToScreen(m_referenceCircle->center);
        const double radiusPx = m_referenceCircle->radius * m.cellSize;
        QPen refPen(QColor(QStringLiteral("#2563EB")), 1.75, Qt::DashLine);
        painter.setPen(refPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(centerScreen, radiusPx, radiusPx);
        painter.setBrush(QColor(QStringLiteral("#2563EB")));
        painter.drawEllipse(centerScreen, 3.0, 3.0);
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    if (m_referenceEllipse.has_value()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF centerScreen = worldToScreen(m_referenceEllipse->center);
        const double rxPx = m_referenceEllipse->rx * m.cellSize;
        const double ryPx = m_referenceEllipse->ry * m.cellSize;
        QPen refPen(QColor(QStringLiteral("#2563EB")), 1.75, Qt::DashLine);
        painter.setPen(refPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(centerScreen, rxPx, ryPx);
        painter.setBrush(QColor(QStringLiteral("#2563EB")));
        painter.drawEllipse(centerScreen, 3.0, 3.0);
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    QVector<QRectF> badgeAvoidRects;
    for (const Point2d& pt : m_transformedPolygon) {
        const QPointF sp = worldToScreen(pt);
        badgeAvoidRects.append(QRectF(sp.x() - 18.0, sp.y() - 16.0, 36.0, 32.0));
    }
    for (const Point2d& pt : m_originalPolygon) {
        const QPointF sp = worldToScreen(pt);
        badgeAvoidRects.append(QRectF(sp.x() - 6.0, sp.y() - 6.0, 12.0, 12.0));
    }
    if (m_clipPoint.has_value()) {
        const QPointF sp = worldToScreen(m_clipPoint->point);
        badgeAvoidRects.append(QRectF(sp.x() - 10.0, sp.y() - 16.0, 32.0, 26.0));
    }
    if (m_highlightPoint.has_value()) {
        const QPointF sp = worldToScreen(*m_highlightPoint);
        badgeAvoidRects.append(QRectF(sp.x() - 8.0, sp.y() - 8.0, 16.0, 16.0));
    }

    QVector<QRectF> occupiedLabelRects;

    if (m_clipWindow.has_value() && m_clipWindow->isValid()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF tl = worldToScreen(Point2d{m_clipWindow->xmin, m_clipWindow->ymax});
        const QPointF br = worldToScreen(Point2d{m_clipWindow->xmax, m_clipWindow->ymin});
        const QRectF winRect = QRectF(tl, br).normalized();

        painter.setPen(QPen(QColor(QStringLiteral("#1E293B")), 2.0, Qt::SolidLine));
        painter.setBrush(QColor(26, 107, 124, 18));
        painter.drawRect(winRect);

        if (m_highlightedBoundary != ClipBoundary::None) {
            QPen highlightPen(QColor(QStringLiteral("#D97706")), 3.5, Qt::SolidLine);
            painter.setPen(highlightPen);
            switch (m_highlightedBoundary) {
            case ClipBoundary::Left:
                painter.drawLine(winRect.topLeft(), winRect.bottomLeft());
                break;
            case ClipBoundary::Right:
                painter.drawLine(winRect.topRight(), winRect.bottomRight());
                break;
            case ClipBoundary::Bottom:
                painter.drawLine(winRect.bottomLeft(), winRect.bottomRight());
                break;
            case ClipBoundary::Top:
                painter.drawLine(winRect.topLeft(), winRect.topRight());
                break;
            case ClipBoundary::None:
                break;
            }
        }

        QFont wFont = font();
        wFont.setPointSize(8);
        wFont.setBold(true);
        painter.setFont(wFont);
        const QString winText = tr("Window");
        const QFontMetricsF wMetrics(wFont);
        const double wPillWidth = std::max(44.0, wMetrics.horizontalAdvance(winText) + 12.0);
        const double wPillHeight = std::max(15.0, wMetrics.height() + 2.0);
        const QRectF wRect = placeBoxBadge(winRect,
                                           wPillWidth,
                                           wPillHeight,
                                           static_cast<double>(width()),
                                           static_cast<double>(height()),
                                           m.gridTop,
                                           badgeAvoidRects);
        badgeAvoidRects.append(wRect.adjusted(-2.0, 0.0, 2.0, 0.0));
        occupiedLabelRects.append(wRect.adjusted(-2.0, 0.0, 2.0, 0.0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, 215));
        painter.drawRoundedRect(wRect.adjusted(-2.0, 0.0, 2.0, 0.0), 3.0, 3.0);
        painter.save();
        painter.setLayoutDirection(QGuiApplication::layoutDirection());
        painter.setPen(QColor(QStringLiteral("#1E293B")));
        painter.drawText(wRect, Qt::AlignCenter, winText);
        painter.restore();
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    if (m_viewportWindow.has_value() && m_viewportWindow->isValid()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF tl = worldToScreen(Point2d{m_viewportWindow->xmin, m_viewportWindow->ymax});
        const QPointF br = worldToScreen(Point2d{m_viewportWindow->xmax, m_viewportWindow->ymin});
        const QRectF vpRect = QRectF(tl, br).normalized();

        painter.setPen(QPen(QColor(QStringLiteral("#7C3AED")), 2.0, Qt::SolidLine));
        painter.setBrush(QColor(124, 58, 237, 20));
        painter.drawRect(vpRect);

        QFont vpFont = font();
        vpFont.setPointSize(8);
        vpFont.setBold(true);
        painter.setFont(vpFont);
        const QString vpText = tr("Viewport");
        const QFontMetricsF vpMetrics(vpFont);
        const double vpPillWidth = std::max(52.0, vpMetrics.horizontalAdvance(vpText) + 12.0);
        const double vpPillHeight = std::max(15.0, vpMetrics.height() + 2.0);
        const QRectF vpLabelRect = placeBoxBadge(vpRect,
                                                 vpPillWidth,
                                                 vpPillHeight,
                                                 static_cast<double>(width()),
                                                 static_cast<double>(height()),
                                                 m.gridTop,
                                                 badgeAvoidRects);
        occupiedLabelRects.append(vpLabelRect.adjusted(-2.0, 0.0, 2.0, 0.0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, 215));
        painter.drawRoundedRect(vpLabelRect.adjusted(-2.0, 0.0, 2.0, 0.0), 3.0, 3.0);
        painter.save();
        painter.setLayoutDirection(QGuiApplication::layoutDirection());
        painter.setPen(QColor(QStringLiteral("#6D28D9")));
        painter.drawText(vpLabelRect, Qt::AlignCenter, vpText);
        painter.restore();
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    auto drawPolygonOverlay = [this, &painter, &occupiedLabelRects](const Polygon2d& poly,
                                                                    const QPen& strokePen,
                                                                    const QColor& fillColor,
                                                                    const QColor& vertexFill,
                                                                    const QColor& vertexBorder,
                                                                    double vertexRadius,
                                                                    bool showLabels) {
        if (poly.size() < 3) {
            return;
        }
        painter.setRenderHint(QPainter::Antialiasing, true);
        QPolygonF screenPoly;
        screenPoly.reserve(static_cast<int>(poly.size()));
        QPointF centroid(0.0, 0.0);
        for (const Point2d& pt : poly) {
            const QPointF sp = worldToScreen(pt);
            screenPoly << sp;
            centroid += sp;
        }
        centroid /= static_cast<double>(screenPoly.size());

        painter.setPen(strokePen);
        painter.setBrush(fillColor);
        painter.drawPolygon(screenPoly);

        QFont vFont = font();
        vFont.setPointSize(8);
        vFont.setBold(true);
        painter.setFont(vFont);

        QVector<QRectF> vertexBoxes;
        vertexBoxes.reserve(screenPoly.size());
        for (const QPointF& sp : screenPoly) {
            vertexBoxes.append(QRectF(sp.x() - vertexRadius - 1.0,
                                      sp.y() - vertexRadius - 1.0,
                                      (vertexRadius + 1.0) * 2.0,
                                      (vertexRadius + 1.0) * 2.0));
        }

        for (int i = 0; i < screenPoly.size(); ++i) {
            const QPointF& sp = screenPoly[i];
            painter.setPen(QPen(vertexBorder, 1.5));
            painter.setBrush(vertexFill);
            painter.drawEllipse(sp, vertexRadius, vertexRadius);

            if (showLabels) {
                QPointF dir = sp - centroid;
                const double len = std::hypot(dir.x(), dir.y());
                if (len > 1e-3) {
                    dir /= len;
                } else {
                    dir = QPointF(0.7, -0.7);
                }

                constexpr double kAnglesDeg[] = {0.0, 35.0, -35.0, 75.0, -75.0, 120.0, -120.0, 180.0};
                constexpr double kPi = 3.14159265358979323846;
                const double baseAngle = std::atan2(dir.y(), dir.x());
                const double maxX = std::max(2.0, static_cast<double>(width()) - 28.0);
                const double maxY = std::max(2.0, static_cast<double>(height()) - 18.0);

                QRectF bestRect;
                double bestPenalty = std::numeric_limits<double>::infinity();
                for (double offsetDeg : kAnglesDeg) {
                    const double rad = baseAngle + offsetDeg * kPi / 180.0;
                    const QPointF candCenter(sp.x() + std::cos(rad) * 14.0,
                                             sp.y() + std::sin(rad) * 14.0);
                    const double rx = std::clamp(candCenter.x() - 13.0, 2.0, maxX);
                    const double ry = std::clamp(candCenter.y() - 8.0, 2.0, maxY);
                    const QRectF cand(rx, ry, 26.0, 16.0);

                    double penalty = 0.0;
                    for (const QRectF& occ : occupiedLabelRects) {
                        penalty += rectIntersectionArea(cand.adjusted(-1.0, -1.0, 1.0, 1.0), occ);
                    }
                    for (const QRectF& vbox : vertexBoxes) {
                        penalty += rectIntersectionArea(cand, vbox);
                    }
                    if (penalty <= 0.0) {
                        bestRect = cand;
                        break;
                    }
                    if (penalty < bestPenalty) {
                        bestPenalty = penalty;
                        bestRect = cand;
                    }
                }

                occupiedLabelRects.append(bestRect);
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(255, 255, 255, 200));
                painter.drawRoundedRect(bestRect, 3.0, 3.0);
                painter.save();
                painter.setLayoutDirection(Qt::LeftToRight);
                painter.setPen(QColor(QStringLiteral("#0F2338")));
                painter.drawText(bestRect, Qt::AlignCenter | Qt::TextForceLeftToRight, QStringLiteral("V%1").arg(i));
                painter.restore();
            }
        }
        painter.setRenderHint(QPainter::Antialiasing, false);
    };

    if (!m_originalPolygon.empty()) {
        drawPolygonOverlay(
            m_originalPolygon,
            QPen(QColor(QStringLiteral("#2563EB")), 1.75, Qt::DashLine),
            QColor(37, 99, 235, 22),
            QColor(QStringLiteral("#2563EB")),
            QColor(QStringLiteral("#1D4ED8")),
            3.5,
            false);
    }

    if (!m_transformedPolygon.empty()) {
        drawPolygonOverlay(
            m_transformedPolygon,
            QPen(QColor(QStringLiteral("#0F766E")), 2.25, Qt::SolidLine),
            QColor(26, 107, 124, 42),
            QColor(QStringLiteral("#F59E0B")),
            QColor(QStringLiteral("#92400E")),
            4.2,
            true);
    }

    if (m_originalSegment.has_value()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF p1 = worldToScreen(m_originalSegment->first);
        const QPointF p2 = worldToScreen(m_originalSegment->second);
        painter.setPen(QPen(QColor(QStringLiteral("#2563EB")), 1.8, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(p1, p2);
        painter.setPen(QPen(QColor(QStringLiteral("#1D4ED8")), 1.5));
        painter.setBrush(QColor(QStringLiteral("#2563EB")));
        painter.drawEllipse(p1, 3.5, 3.5);
        painter.drawEllipse(p2, 3.5, 3.5);
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    if (m_clippedSegment.has_value()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF p1 = worldToScreen(m_clippedSegment->p1);
        const QPointF p2 = worldToScreen(m_clippedSegment->p2);
        const QColor lineColor = m_clippedSegment->accepted
            ? QColor(QStringLiteral("#0F766E"))
            : QColor(QStringLiteral("#DC2626"));
        const QColor borderColor = m_clippedSegment->accepted
            ? QColor(QStringLiteral("#115E59"))
            : QColor(QStringLiteral("#991B1B"));
        painter.setPen(QPen(lineColor, 3.0, Qt::SolidLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(p1, p2);
        painter.setPen(QPen(borderColor, 1.5));
        painter.setBrush(lineColor);
        painter.drawEllipse(p1, 4.5, 4.5);
        painter.drawEllipse(p2, 4.5, 4.5);
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    if (m_clipPoint.has_value()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF sp = worldToScreen(m_clipPoint->point);
        QColor fillColor(QStringLiteral("#2563EB"));
        QColor ringColor(QStringLiteral("#1D4ED8"));
        if (m_clipPoint->accepted.has_value()) {
            if (*m_clipPoint->accepted) {
                fillColor = QColor(QStringLiteral("#059669"));
                ringColor = QColor(QStringLiteral("#065F46"));
            } else {
                fillColor = QColor(QStringLiteral("#DC2626"));
                ringColor = QColor(QStringLiteral("#991B1B"));
            }
        }
        painter.setPen(QPen(ringColor, 2.0));
        painter.setBrush(fillColor);
        painter.drawEllipse(sp, 5.5, 5.5);

        QFont pFont = font();
        pFont.setPointSize(8);
        pFont.setBold(true);
        painter.setFont(pFont);
        painter.save();
        painter.setLayoutDirection(Qt::LeftToRight);
        painter.setPen(QColor(QStringLiteral("#0F2338")));
        painter.drawText(QRectF(sp.x() + 7.0, sp.y() - 16.0, 24.0, 16.0),
                         Qt::AlignLeft | Qt::AlignVCenter | Qt::TextForceLeftToRight,
                         QStringLiteral("P"));
        painter.restore();
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    if (m_highlightPoint.has_value()) {
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QPointF sp = worldToScreen(*m_highlightPoint);
        QPolygonF diamond;
        diamond << QPointF(sp.x(), sp.y() - 6.0)
                << QPointF(sp.x() + 6.0, sp.y())
                << QPointF(sp.x(), sp.y() + 6.0)
                << QPointF(sp.x() - 6.0, sp.y());
        painter.setPen(QPen(QColor(QStringLiteral("#92400E")), 1.8));
        painter.setBrush(QColor(QStringLiteral("#F59E0B")));
        painter.drawPolygon(diamond);
        painter.setRenderHint(QPainter::Antialiasing, false);
    }

    // Current / active pixels highlight (distinguished by color and inner frame/marker)
    for (const Point2i& active : m_currentPixels) {
        if (static_cast<double>(active.x) < m_worldBounds.xmin - 0.5 ||
            static_cast<double>(active.x) > m_worldBounds.xmax + 0.5 ||
            static_cast<double>(active.y) < m_worldBounds.ymin - 0.5 ||
            static_cast<double>(active.y) > m_worldBounds.ymax + 0.5) {
            continue;
        }
        const QRectF cell = pixelCellRect(active, m).adjusted(inset, inset, -inset, -inset);
        painter.setBrush(QColor(QStringLiteral("#F59E0B")));
        painter.setPen(QPen(QColor(QStringLiteral("#92400E")), 2.0));
        painter.drawRect(cell);

        const double markerHalf = std::clamp(cell.width() * 0.16, 2.0, 4.5);
        const QPointF c = cell.center();
        painter.fillRect(QRectF(c.x() - markerHalf, c.y() - markerHalf,
                                markerHalf * 2.0, markerHalf * 2.0),
                         QColor(QStringLiteral("#78350F")));
    }
}
