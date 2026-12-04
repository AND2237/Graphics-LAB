#include "core/raster/LineAlgorithms.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {

int roundCoordinate(double value)
{
    return static_cast<int>(std::lround(value));
}

LineMove movementFromDelta(int deltaX, int deltaY)
{
    if (deltaX > 0 && deltaY == 0) {
        return LineMove::East;
    }
    if (deltaX < 0 && deltaY == 0) {
        return LineMove::West;
    }
    if (deltaX == 0 && deltaY > 0) {
        return LineMove::North;
    }
    if (deltaX == 0 && deltaY < 0) {
        return LineMove::South;
    }
    if (deltaX > 0 && deltaY > 0) {
        return LineMove::NorthEast;
    }
    if (deltaX < 0 && deltaY > 0) {
        return LineMove::NorthWest;
    }
    if (deltaX > 0 && deltaY < 0) {
        return LineMove::SouthEast;
    }
    if (deltaX < 0 && deltaY < 0) {
        return LineMove::SouthWest;
    }
    return LineMove::Start;
}

} // namespace

LineTrace generateDdaLine(const Point2i& start, const Point2i& end)
{
    LineTrace trace;
    trace.algorithm = LineAlgorithm::DDA;
    trace.start = start;
    trace.end = end;

    const int dx = end.x - start.x;
    const int dy = end.y - start.y;
    const int stepCount = std::max(std::abs(dx), std::abs(dy));

    trace.dx = dx;
    trace.dy = dy;
    trace.totalSteps = stepCount;

    if (stepCount == 0) {
        trace.xIncrement = 0.0;
        trace.yIncrement = 0.0;

        LineStep step;
        step.stepIndex = 0;
        step.pixel = start;
        step.calculatedX = static_cast<double>(start.x);
        step.calculatedY = static_cast<double>(start.y);
        step.movement = LineMove::Start;
        trace.steps.push_back(step);
        return trace;
    }

    trace.xIncrement = static_cast<double>(dx) / static_cast<double>(stepCount);
    trace.yIncrement = static_cast<double>(dy) / static_cast<double>(stepCount);

    double x = static_cast<double>(start.x);
    double y = static_cast<double>(start.y);

    trace.steps.reserve(static_cast<std::size_t>(stepCount) + 1);
    for (int i = 0; i <= stepCount; ++i) {
        LineStep step;
        step.stepIndex = i;
        step.calculatedX = x;
        step.calculatedY = y;
        step.pixel = Point2i{roundCoordinate(x), roundCoordinate(y)};
        step.movement = (i == 0) ? LineMove::Start : LineMove::DDAIncrement;
        trace.steps.push_back(step);

        // Preserve unrounded floating-point coordinates for subsequent steps.
        x += trace.xIncrement;
        y += trace.yIncrement;
    }

    return trace;
}

LineTrace generateBresenhamLine(const Point2i& start, const Point2i& end)
{
    LineTrace trace;
    trace.algorithm = LineAlgorithm::Bresenham;
    trace.start = start;
    trace.end = end;

    const std::int64_t absDx = std::llabs(static_cast<std::int64_t>(end.x) - start.x);
    const std::int64_t absDy = std::llabs(static_cast<std::int64_t>(end.y) - start.y);
    const int sx = (start.x < end.x) ? 1 : (start.x > end.x ? -1 : 0);
    const int sy = (start.y < end.y) ? 1 : (start.y > end.y ? -1 : 0);

    const bool xMajor = (absDx >= absDy);
    const std::int64_t major = xMajor ? absDx : absDy;
    const std::int64_t minor = xMajor ? absDy : absDx;

    trace.dx = static_cast<int>(absDx);
    trace.dy = static_cast<int>(absDy);
    trace.totalSteps = static_cast<int>(major);
    trace.xMajor = xMajor;
    trace.sx = sx;
    trace.sy = sy;

    std::int64_t p = 2 * minor - major;
    trace.initialDecisionParameter = p;

    int x = start.x;
    int y = start.y;

    trace.steps.reserve(static_cast<std::size_t>(major) + 1);

    LineStep initialStep;
    initialStep.stepIndex = 0;
    initialStep.pixel = Point2i{x, y};
    initialStep.decisionParameter = p;
    initialStep.decisionParameterBeforeMove = std::nullopt;
    initialStep.movement = LineMove::Start;
    trace.steps.push_back(initialStep);

    for (std::int64_t i = 1; i <= major; ++i) {
        const std::int64_t pBefore = p;
        int deltaX = 0;
        int deltaY = 0;

        if (xMajor) {
            deltaX = sx;
            if (p < 0) {
                p += 2 * minor;
            } else {
                deltaY = sy;
                p += 2 * minor - 2 * major;
            }
        } else {
            deltaY = sy;
            if (p < 0) {
                p += 2 * minor;
            } else {
                deltaX = sx;
                p += 2 * minor - 2 * major;
            }
        }

        x += deltaX;
        y += deltaY;

        LineStep step;
        step.stepIndex = static_cast<int>(i);
        step.pixel = Point2i{x, y};
        step.decisionParameter = p;
        step.decisionParameterBeforeMove = pBefore;
        step.movement = movementFromDelta(deltaX, deltaY);
        trace.steps.push_back(step);
    }

    return trace;
}
