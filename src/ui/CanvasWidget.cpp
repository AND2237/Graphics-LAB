#include "ui/CanvasWidget.h"

#include <QPainter>
#include <QPaintEvent>

#include <algorithm>
#include <cmath>

namespace {
constexpr double kCanvasPadding = 36.0;
}

CanvasWidget::CanvasWidget(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("canvasWidget"));
    setMinimumSize(280, 280);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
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
    return QSize(560, 500);
}

CanvasWidget::ViewportMetrics CanvasWidget::computeMetrics() const
{
    ViewportMetrics m;
    const double availW = std::max(1.0, static_cast<double>(width()) - 2.0 * kCanvasPadding);
    const double availH = std::max(1.0, static_cast<double>(height()) - 2.0 * kCanvasPadding);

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
    painter.setPen(QPen(QColor(QStringLiteral("#E2E8F0")), 1.0));
    for (int x = minX; x <= maxX + 1; ++x) {
        const double sx = worldToScreen(Point2d{static_cast<double>(x) - 0.5, 0.0}).x();
        painter.drawLine(QPointF(sx, m.gridTop), QPointF(sx, m.gridBottom));
    }
    for (int y = minY; y <= maxY + 1; ++y) {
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
    if (m.cellSize < 8.0) {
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

    for (int x = minX; x <= maxX; ++x) {
        if (x % labelStep != 0) {
            continue;
        }
        const double sx = worldToScreen(Point2d{static_cast<double>(x), 0.0}).x();
        const QRectF tickRect(sx - 16.0, m.gridBottom + 4.0, 32.0, 18.0);
        painter.drawText(tickRect, Qt::AlignHCenter | Qt::AlignTop, QString::number(x));
    }

    for (int y = minY; y <= maxY; ++y) {
        if (y % labelStep != 0) {
            continue;
        }
        const double sy = worldToScreen(Point2d{0.0, static_cast<double>(y)}).y();
        const QRectF tickRect(m.gridLeft - 32.0, sy - 9.0, 27.0, 18.0);
        painter.drawText(tickRect, Qt::AlignRight | Qt::AlignVCenter, QString::number(y));
    }

    // Axis titles (+X right, +Y up)
    QFont axisFont = font();
    axisFont.setPointSize(9);
    axisFont.setBold(true);
    painter.setFont(axisFont);
    painter.setPen(QColor(QStringLiteral("#0F2338")));
    painter.drawText(QRectF(m.gridLeft + m.gridWidth + 6.0, originScreen.y() - 10.0, 22.0, 20.0),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("X"));
    painter.drawText(QRectF(originScreen.x() - 12.0, m.gridTop - 24.0, 24.0, 20.0),
                     Qt::AlignHCenter | Qt::AlignBottom,
                     QStringLiteral("Y"));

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
