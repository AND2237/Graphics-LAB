#pragma once

#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"

#include <cstdint>
#include <optional>

namespace ClippingAlgorithms {

constexpr std::uint8_t kOutcodeInside = 0x00;
constexpr std::uint8_t kOutcodeLeft = 0x01;   // bit 0
constexpr std::uint8_t kOutcodeRight = 0x02;  // bit 1
constexpr std::uint8_t kOutcodeBottom = 0x04; // bit 2
constexpr std::uint8_t kOutcodeTop = 0x08;    // bit 3

std::uint8_t computeOutcode(const Point2d& point, const Rect2d& window);

PointClipTrace clipPoint(const Point2d& point, const Rect2d& window);

LineClipTrace clipLineCohenSutherland(const Point2d& p1, const Point2d& p2, const Rect2d& window);

LineClipTrace clipLineLiangBarsky(const Point2d& p1, const Point2d& p2, const Rect2d& window);

PolygonClipTrace clipPolygonSutherlandHodgman(const Polygon2d& polygon, const Rect2d& window);

WindowViewportTrace mapWindowToViewport(const Rect2d& window,
                                        const Rect2d& viewport,
                                        const Polygon2d& windowPolygon,
                                        std::optional<Point2d> windowPoint = std::nullopt);

} // namespace ClippingAlgorithms
