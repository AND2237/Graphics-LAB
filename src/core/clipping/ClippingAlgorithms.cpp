#include "core/clipping/ClippingAlgorithms.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr double kClipEps = 1e-9;
constexpr double kParamEps = 1e-12;
constexpr double kBoundarySnapEps = 1e-13;
constexpr int kMaxCohenSutherlandIterations = 16;

bool isFinitePoint(const Point2d& pt) noexcept
{
    return std::isfinite(pt.x) && std::isfinite(pt.y);
}

bool isFiniteRect(const Rect2d& r) noexcept
{
    return std::isfinite(r.xmin) && std::isfinite(r.ymin) &&
           std::isfinite(r.xmax) && std::isfinite(r.ymax) &&
           r.isValid();
}

bool pointsEqual(const Point2d& a, const Point2d& b) noexcept
{
    return std::abs(a.x - b.x) <= kClipEps && std::abs(a.y - b.y) <= kClipEps;
}

double boundaryCoord(const Rect2d& window, ClipBoundary boundary) noexcept
{
    switch (boundary) {
    case ClipBoundary::Left:
        return window.xmin;
    case ClipBoundary::Right:
        return window.xmax;
    case ClipBoundary::Bottom:
        return window.ymin;
    case ClipBoundary::Top:
        return window.ymax;
    case ClipBoundary::None:
        return 0.0;
    }
    return 0.0;
}

bool isInsideBoundary(const Point2d& pt, const Rect2d& window, ClipBoundary boundary) noexcept
{
    switch (boundary) {
    case ClipBoundary::Left:
        return pt.x >= window.xmin - kClipEps;
    case ClipBoundary::Right:
        return pt.x <= window.xmax + kClipEps;
    case ClipBoundary::Bottom:
        return pt.y >= window.ymin - kClipEps;
    case ClipBoundary::Top:
        return pt.y <= window.ymax + kClipEps;
    case ClipBoundary::None:
        return true;
    }
    return false;
}

Point2d intersectBoundary(const Point2d& a,
                          const Point2d& b,
                          const Rect2d& window,
                          ClipBoundary boundary) noexcept
{
    switch (boundary) {
    case ClipBoundary::Left:
    case ClipBoundary::Right: {
        const double bx = boundaryCoord(window, boundary);
        const double dx = b.x - a.x;
        if (dx == 0.0) {
            return Point2d{bx, a.y};
        }
        const double t = (bx - a.x) / dx;
        const double y = a.y + t * (b.y - a.y);
        if (!std::isfinite(t) || !std::isfinite(y)) {
            return Point2d{bx, a.y};
        }
        return Point2d{bx, y};
    }
    case ClipBoundary::Bottom:
    case ClipBoundary::Top: {
        const double by = boundaryCoord(window, boundary);
        const double dy = b.y - a.y;
        if (dy == 0.0) {
            return Point2d{a.x, by};
        }
        const double t = (by - a.y) / dy;
        const double x = a.x + t * (b.x - a.x);
        if (!std::isfinite(t) || !std::isfinite(x)) {
            return Point2d{a.x, by};
        }
        return Point2d{x, by};
    }
    case ClipBoundary::None:
        return a;
    }
    return a;
}

void appendUniqueVertex(Polygon2d& poly, const Point2d& vertex)
{
    if (poly.empty() || !pointsEqual(poly.back(), vertex)) {
        poly.push_back(vertex);
    }
}

void appendUniqueVertexTracked(Polygon2d& poly, Polygon2d& emitted, const Point2d& vertex)
{
    if (poly.empty() || !pointsEqual(poly.back(), vertex)) {
        poly.push_back(vertex);
        emitted.push_back(vertex);
    }
}

Polygon2d normalizeInputPolygon(const Polygon2d& polygon)
{
    Polygon2d result;
    result.reserve(polygon.size());
    for (const Point2d& pt : polygon) {
        if (!isFinitePoint(pt)) {
            return {};
        }
        appendUniqueVertex(result, pt);
    }
    if (result.size() >= 2 && pointsEqual(result.front(), result.back())) {
        result.pop_back();
    }
    return result;
}

} // namespace

namespace ClippingAlgorithms {

std::uint8_t computeOutcode(const Point2d& point, const Rect2d& window)
{
    std::uint8_t code = kOutcodeInside;
    if (point.x < window.xmin) {
        code |= kOutcodeLeft;
    } else if (point.x > window.xmax) {
        code |= kOutcodeRight;
    }
    if (point.y < window.ymin) {
        code |= kOutcodeBottom;
    } else if (point.y > window.ymax) {
        code |= kOutcodeTop;
    }
    return code;
}

PointClipTrace clipPoint(const Point2d& point, const Rect2d& window)
{
    PointClipTrace trace;
    trace.window = window;
    trace.point = point;

    if (!isFiniteRect(window) || !isFinitePoint(point)) {
        trace.valid = false;
        trace.accepted = false;
        return trace;
    }

    trace.valid = true;
    trace.xInside = (point.x >= window.xmin && point.x <= window.xmax);
    trace.yInside = (point.y >= window.ymin && point.y <= window.ymax);
    trace.accepted = trace.xInside && trace.yInside;
    return trace;
}

LineClipTrace clipLineCohenSutherland(const Point2d& p1, const Point2d& p2, const Rect2d& window)
{
    LineClipTrace trace;
    trace.algorithm = ClipAlgorithm::CohenSutherland;
    trace.window = window;
    trace.originalP1 = p1;
    trace.originalP2 = p2;

    if (!isFiniteRect(window) || !isFinitePoint(p1) || !isFinitePoint(p2)) {
        return trace;
    }

    Point2d cur1 = p1;
    Point2d cur2 = p2;
    std::uint8_t c1 = computeOutcode(cur1, window);
    std::uint8_t c2 = computeOutcode(cur2, window);

    // Step 0: unmodified input segment and initial endpoint outcodes
    {
        LineClipStep step0;
        step0.stepIndex = 0;
        step0.decision = ClipDecision::Initial;
        step0.activeBoundary = ClipBoundary::None;
        step0.p1 = cur1;
        step0.p2 = cur2;
        step0.outcode1 = c1;
        step0.outcode2 = c2;
        step0.visible = true;
        trace.steps.push_back(step0);
    }

    for (int iter = 0; iter < kMaxCohenSutherlandIterations; ++iter) {
        if ((c1 | c2) == 0) {
            LineClipStep acceptStep;
            acceptStep.stepIndex = static_cast<int>(trace.steps.size());
            acceptStep.decision = ClipDecision::TrivialAccept;
            acceptStep.activeBoundary = ClipBoundary::None;
            acceptStep.p1 = cur1;
            acceptStep.p2 = cur2;
            acceptStep.outcode1 = c1;
            acceptStep.outcode2 = c2;
            acceptStep.visible = true;
            trace.steps.push_back(acceptStep);

            trace.accepted = true;
            trace.clippedP1 = cur1;
            trace.clippedP2 = cur2;
            return trace;
        }

        if ((c1 & c2) != 0) {
            LineClipStep rejectStep;
            rejectStep.stepIndex = static_cast<int>(trace.steps.size());
            rejectStep.decision = ClipDecision::TrivialReject;
            rejectStep.activeBoundary = ClipBoundary::None;
            rejectStep.p1 = cur1;
            rejectStep.p2 = cur2;
            rejectStep.outcode1 = c1;
            rejectStep.outcode2 = c2;
            rejectStep.visible = false;
            trace.steps.push_back(rejectStep);

            trace.accepted = false;
            trace.clippedP1 = std::nullopt;
            trace.clippedP2 = std::nullopt;
            return trace;
        }

        const bool clipFirst = (c1 != 0);
        const std::uint8_t cOut = clipFirst ? c1 : c2;

        ClipBoundary boundary = ClipBoundary::None;
        Point2d inter;
        const double dx = cur2.x - cur1.x;
        const double dy = cur2.y - cur1.y;

        if ((cOut & kOutcodeTop) != 0) {
            boundary = ClipBoundary::Top;
            if (dy == 0.0) {
                trace.terminatedByGuard = true;
                trace.accepted = false;
                trace.clippedP1 = std::nullopt;
                trace.clippedP2 = std::nullopt;
                return trace;
            }
            inter.x = cur1.x + dx * (window.ymax - cur1.y) / dy;
            inter.y = window.ymax;
        } else if ((cOut & kOutcodeBottom) != 0) {
            boundary = ClipBoundary::Bottom;
            if (dy == 0.0) {
                trace.terminatedByGuard = true;
                trace.accepted = false;
                trace.clippedP1 = std::nullopt;
                trace.clippedP2 = std::nullopt;
                return trace;
            }
            inter.x = cur1.x + dx * (window.ymin - cur1.y) / dy;
            inter.y = window.ymin;
        } else if ((cOut & kOutcodeRight) != 0) {
            boundary = ClipBoundary::Right;
            if (dx == 0.0) {
                trace.terminatedByGuard = true;
                trace.accepted = false;
                trace.clippedP1 = std::nullopt;
                trace.clippedP2 = std::nullopt;
                return trace;
            }
            inter.y = cur1.y + dy * (window.xmax - cur1.x) / dx;
            inter.x = window.xmax;
        } else {
            boundary = ClipBoundary::Left;
            if (dx == 0.0) {
                trace.terminatedByGuard = true;
                trace.accepted = false;
                trace.clippedP1 = std::nullopt;
                trace.clippedP2 = std::nullopt;
                return trace;
            }
            inter.y = cur1.y + dy * (window.xmin - cur1.x) / dx;
            inter.x = window.xmin;
        }

        if (!std::isfinite(inter.x) || !std::isfinite(inter.y)) {
            trace.terminatedByGuard = true;
            trace.accepted = false;
            trace.clippedP1 = std::nullopt;
            trace.clippedP2 = std::nullopt;
            return trace;
        }

        // Snap only tiny out-of-bounds IEEE rounding noise back onto window boundaries;
        // never overwrite valid interior coordinates near a boundary.
        if (inter.x < window.xmin && (window.xmin - inter.x) <= kBoundarySnapEps) {
            inter.x = window.xmin;
        } else if (inter.x > window.xmax && (inter.x - window.xmax) <= kBoundarySnapEps) {
            inter.x = window.xmax;
        }
        if (inter.y < window.ymin && (window.ymin - inter.y) <= kBoundarySnapEps) {
            inter.y = window.ymin;
        } else if (inter.y > window.ymax && (inter.y - window.ymax) <= kBoundarySnapEps) {
            inter.y = window.ymax;
        }

        if (clipFirst) {
            cur1 = inter;
            c1 = computeOutcode(cur1, window);
        } else {
            cur2 = inter;
            c2 = computeOutcode(cur2, window);
        }

        LineClipStep clipStep;
        clipStep.stepIndex = static_cast<int>(trace.steps.size());
        clipStep.decision = ClipDecision::ClipEdge;
        clipStep.activeBoundary = boundary;
        clipStep.p1 = cur1;
        clipStep.p2 = cur2;
        clipStep.outcode1 = c1;
        clipStep.outcode2 = c2;
        clipStep.intersection = inter;
        clipStep.visible = true;
        trace.steps.push_back(clipStep);
    }

    trace.terminatedByGuard = true;
    trace.accepted = false;
    trace.clippedP1 = std::nullopt;
    trace.clippedP2 = std::nullopt;
    return trace;
}

LineClipTrace clipLineLiangBarsky(const Point2d& p1, const Point2d& p2, const Rect2d& window)
{
    LineClipTrace trace;
    trace.algorithm = ClipAlgorithm::LiangBarsky;
    trace.window = window;
    trace.originalP1 = p1;
    trace.originalP2 = p2;

    if (!isFiniteRect(window) || !isFinitePoint(p1) || !isFinitePoint(p2)) {
        return trace;
    }

    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;

    double tEnter = 0.0;
    double tLeave = 1.0;

    // Step 0: unmodified input segment with initial [tEnter, tLeave] = [0, 1]
    {
        LineClipStep step0;
        step0.stepIndex = 0;
        step0.decision = ClipDecision::Initial;
        step0.activeBoundary = ClipBoundary::None;
        step0.p1 = p1;
        step0.p2 = p2;
        step0.tEnter = tEnter;
        step0.tLeave = tLeave;
        step0.visible = true;
        trace.steps.push_back(step0);
    }

    struct Constraint {
        ClipBoundary boundary;
        double p;
        double q;
    };

    const Constraint constraints[4] = {
        {ClipBoundary::Left, -dx, p1.x - window.xmin},
        {ClipBoundary::Right, dx, window.xmax - p1.x},
        {ClipBoundary::Bottom, -dy, p1.y - window.ymin},
        {ClipBoundary::Top, dy, window.ymax - p1.y},
    };

    for (const Constraint& c : constraints) {
        LineClipStep step;
        step.stepIndex = static_cast<int>(trace.steps.size());
        step.activeBoundary = c.boundary;
        step.p = c.p;
        step.q = c.q;

        if (c.p == 0.0) {
            step.r = std::nullopt;
            if (c.q < 0.0) {
                step.decision = ClipDecision::RejectConstraint;
                step.tEnter = tEnter;
                step.tLeave = tLeave;
                step.p1 = Point2d{p1.x + tEnter * dx, p1.y + tEnter * dy};
                step.p2 = Point2d{p1.x + tLeave * dx, p1.y + tLeave * dy};
                step.visible = false;
                trace.steps.push_back(step);

                trace.accepted = false;
                trace.clippedP1 = std::nullopt;
                trace.clippedP2 = std::nullopt;
                return trace;
            }

            step.decision = ClipDecision::KeepParallel;
            step.tEnter = tEnter;
            step.tLeave = tLeave;
            step.p1 = Point2d{p1.x + tEnter * dx, p1.y + tEnter * dy};
            step.p2 = Point2d{p1.x + tLeave * dx, p1.y + tLeave * dy};
            step.visible = true;
            trace.steps.push_back(step);
            continue;
        }

        const double r = c.q / c.p;
        if (!std::isfinite(r)) {
            trace.terminatedByGuard = true;
            trace.accepted = false;
            trace.clippedP1 = std::nullopt;
            trace.clippedP2 = std::nullopt;
            return trace;
        }
        step.r = r;

        if (c.p < 0.0) {
            bool updated = false;
            if (r > tEnter) {
                tEnter = r;
                updated = true;
            }
            if (tEnter > tLeave + kParamEps) {
                step.decision = ClipDecision::RejectConstraint;
                step.tEnter = tEnter;
                step.tLeave = tLeave;
                step.p1 = Point2d{p1.x + std::clamp(tEnter, 0.0, 1.0) * dx,
                                  p1.y + std::clamp(tEnter, 0.0, 1.0) * dy};
                step.p2 = Point2d{p1.x + std::clamp(tLeave, 0.0, 1.0) * dx,
                                  p1.y + std::clamp(tLeave, 0.0, 1.0) * dy};
                step.visible = false;
                trace.steps.push_back(step);

                trace.accepted = false;
                trace.clippedP1 = std::nullopt;
                trace.clippedP2 = std::nullopt;
                return trace;
            }
            if (std::abs(tEnter - tLeave) <= kParamEps) {
                tEnter = tLeave;
            }
            step.decision = updated ? ClipDecision::UpdateEnter : ClipDecision::KeepConstraint;
        } else {
            bool updated = false;
            if (r < tLeave) {
                tLeave = r;
                updated = true;
            }
            if (tLeave < tEnter - kParamEps) {
                step.decision = ClipDecision::RejectConstraint;
                step.tEnter = tEnter;
                step.tLeave = tLeave;
                step.p1 = Point2d{p1.x + std::clamp(tEnter, 0.0, 1.0) * dx,
                                  p1.y + std::clamp(tEnter, 0.0, 1.0) * dy};
                step.p2 = Point2d{p1.x + std::clamp(tLeave, 0.0, 1.0) * dx,
                                  p1.y + std::clamp(tLeave, 0.0, 1.0) * dy};
                step.visible = false;
                trace.steps.push_back(step);

                trace.accepted = false;
                trace.clippedP1 = std::nullopt;
                trace.clippedP2 = std::nullopt;
                return trace;
            }
            if (std::abs(tLeave - tEnter) <= kParamEps) {
                tLeave = tEnter;
            }
            step.decision = updated ? ClipDecision::UpdateLeave : ClipDecision::KeepConstraint;
        }

        step.tEnter = tEnter;
        step.tLeave = tLeave;
        step.intersection = Point2d{p1.x + r * dx, p1.y + r * dy};
        step.p1 = Point2d{p1.x + tEnter * dx, p1.y + tEnter * dy};
        step.p2 = Point2d{p1.x + tLeave * dx, p1.y + tLeave * dy};
        step.visible = true;
        trace.steps.push_back(step);
    }

    tEnter = std::clamp(tEnter, 0.0, 1.0);
    tLeave = std::clamp(tLeave, 0.0, 1.0);
    const Point2d finalP1{p1.x + tEnter * dx, p1.y + tEnter * dy};
    const Point2d finalP2{p1.x + tLeave * dx, p1.y + tLeave * dy};

    LineClipStep acceptStep;
    acceptStep.stepIndex = static_cast<int>(trace.steps.size());
    acceptStep.decision = ClipDecision::TrivialAccept;
    acceptStep.activeBoundary = ClipBoundary::None;
    acceptStep.p1 = finalP1;
    acceptStep.p2 = finalP2;
    acceptStep.tEnter = tEnter;
    acceptStep.tLeave = tLeave;
    acceptStep.visible = true;
    trace.steps.push_back(acceptStep);

    trace.accepted = true;
    trace.clippedP1 = finalP1;
    trace.clippedP2 = finalP2;
    return trace;
}

PolygonClipTrace clipPolygonSutherlandHodgman(const Polygon2d& polygon, const Rect2d& window)
{
    PolygonClipTrace trace;
    trace.window = window;

    const Polygon2d normalized = normalizeInputPolygon(polygon);
    trace.originalPolygon = normalized;

    if (!isFiniteRect(window) || normalized.size() < 3) {
        return trace;
    }

    // Step 0: unmodified input polygon
    {
        PolygonClipStep step0;
        step0.stepIndex = 0;
        step0.boundary = ClipBoundary::None;
        step0.boundaryValue = 0.0;
        step0.inputPolygon = normalized;
        step0.outputPolygon = normalized;
        trace.steps.push_back(step0);
    }

    const ClipBoundary boundaries[4] = {
        ClipBoundary::Left,
        ClipBoundary::Right,
        ClipBoundary::Bottom,
        ClipBoundary::Top,
    };

    Polygon2d current = normalized;
    for (const ClipBoundary boundary : boundaries) {
        PolygonClipStep step;
        step.stepIndex = static_cast<int>(trace.steps.size());
        step.boundary = boundary;
        step.boundaryValue = boundaryCoord(window, boundary);
        step.inputPolygon = current;

        Polygon2d nextPoly;
        if (!current.empty()) {
            const std::size_t count = current.size();
            for (std::size_t i = 0; i < count; ++i) {
                const Point2d& s = current[(i + count - 1) % count];
                const Point2d& e = current[i];
                const bool sInside = isInsideBoundary(s, window, boundary);
                const bool eInside = isInsideBoundary(e, window, boundary);

                PolygonClipEdgeStep edgeStep;
                edgeStep.edgeStart = s;
                edgeStep.edgeEnd = e;
                edgeStep.startInside = sInside;
                edgeStep.endInside = eInside;

                if (sInside && eInside) {
                    edgeStep.clipCase = PolygonClipCase::InToIn;
                    appendUniqueVertexTracked(nextPoly, edgeStep.emittedVertices, e);
                } else if (sInside && !eInside) {
                    edgeStep.clipCase = PolygonClipCase::InToOut;
                    const Point2d inter = intersectBoundary(s, e, window, boundary);
                    edgeStep.intersection = inter;
                    appendUniqueVertexTracked(nextPoly, edgeStep.emittedVertices, inter);
                } else if (!sInside && eInside) {
                    edgeStep.clipCase = PolygonClipCase::OutToIn;
                    const Point2d inter = intersectBoundary(s, e, window, boundary);
                    edgeStep.intersection = inter;
                    appendUniqueVertexTracked(nextPoly, edgeStep.emittedVertices, inter);
                    appendUniqueVertexTracked(nextPoly, edgeStep.emittedVertices, e);
                } else {
                    edgeStep.clipCase = PolygonClipCase::OutToOut;
                }

                step.edgeSteps.push_back(edgeStep);
            }

            if (nextPoly.size() >= 2 && pointsEqual(nextPoly.front(), nextPoly.back())) {
                const Point2d duplicateClosing = nextPoly.back();
                nextPoly.pop_back();
                for (auto it = step.edgeSteps.rbegin(); it != step.edgeSteps.rend(); ++it) {
                    if (!it->emittedVertices.empty() && pointsEqual(it->emittedVertices.back(), duplicateClosing)) {
                        it->emittedVertices.pop_back();
                        break;
                    }
                }
            }
        }

        step.outputPolygon = nextPoly;
        trace.steps.push_back(step);
        current = std::move(nextPoly);
    }

    if (current.size() >= 3) {
        trace.clippedPolygon = current;
    } else {
        trace.clippedPolygon.clear();
    }
    return trace;
}

WindowViewportTrace mapWindowToViewport(const Rect2d& window,
                                        const Rect2d& viewport,
                                        const Polygon2d& windowPolygon,
                                        std::optional<Point2d> windowPoint)
{
    WindowViewportTrace trace;
    trace.window = window;
    trace.viewport = viewport;

    if (!isFiniteRect(window) || !isFiniteRect(viewport)) {
        trace.valid = false;
        return trace;
    }
    if (windowPoint.has_value() && !isFinitePoint(*windowPoint)) {
        trace.valid = false;
        return trace;
    }

    const Polygon2d normalizedPoly = normalizeInputPolygon(windowPolygon);
    if (!windowPolygon.empty() && normalizedPoly.empty()) {
        trace.valid = false;
        return trace;
    }

    const double sx = viewport.width() / window.width();
    const double sy = viewport.height() / window.height();
    const double tx = viewport.xmin - window.xmin * sx;
    const double ty = viewport.ymin - window.ymin * sy;

    Matrix3x3 matrix = Matrix3x3::identity();
    matrix.set(0, 0, sx);
    matrix.set(0, 2, tx);
    matrix.set(1, 1, sy);
    matrix.set(1, 2, ty);

    auto mapPoint = [&matrix](const Point2d& pt) noexcept -> Point2d {
        return Point2d{
            matrix.at(0, 0) * pt.x + matrix.at(0, 1) * pt.y + matrix.at(0, 2),
            matrix.at(1, 0) * pt.x + matrix.at(1, 1) * pt.y + matrix.at(1, 2)
        };
    };

    trace.sx = sx;
    trace.sy = sy;
    trace.tx = tx;
    trace.ty = ty;
    trace.matrix = matrix;
    trace.windowPolygon = normalizedPoly;
    trace.viewportPolygon.reserve(normalizedPoly.size());
    for (const Point2d& pt : normalizedPoly) {
        trace.viewportPolygon.push_back(mapPoint(pt));
    }

    if (windowPoint.has_value()) {
        trace.hasPoint = true;
        trace.windowPoint = *windowPoint;
        trace.viewportPoint = mapPoint(*windowPoint);
    }

    trace.valid = true;
    return trace;
}

} // namespace ClippingAlgorithms
