#include "core/raster/CircleAlgorithms.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kAngleEpsilon = 1e-9;
constexpr int kMaxPolarSamples = 7200;
constexpr double kMinPolarDeltaThetaDegrees = 360.0 / static_cast<double>(kMaxPolarSamples); // 0.05 deg
constexpr double kMaxPolarDeltaThetaDegrees = 360.0;

bool isValidPolarInput(int radius, double deltaThetaDegrees)
{
    return radius > 0
        && std::isfinite(deltaThetaDegrees)
        && deltaThetaDegrees >= kMinPolarDeltaThetaDegrees
        && deltaThetaDegrees <= kMaxPolarDeltaThetaDegrees;
}

int roundCoordinate(double value)
{
    return static_cast<int>(std::lround(value));
}

void appendUniquePixels(const std::vector<Point2i>& candidates,
                        std::set<std::pair<int, int>>& seenCumulative,
                        std::vector<Point2i>& outNewPixels)
{
    for (const Point2i& p : candidates) {
        if (seenCumulative.insert({p.x, p.y}).second) {
            outNewPixels.push_back(p);
        }
    }
}

} // namespace

std::vector<Point2i> generateSymmetricCirclePoints(const Point2i& local, const Point2i& center)
{
    const Point2i candidates[8] = {
        { center.x + local.x, center.y + local.y},
        { center.x + local.y, center.y + local.x},
        { center.x - local.x, center.y + local.y},
        { center.x - local.y, center.y + local.x},
        { center.x + local.x, center.y - local.y},
        { center.x + local.y, center.y - local.x},
        { center.x - local.x, center.y - local.y},
        { center.x - local.y, center.y - local.x},
    };

    std::vector<Point2i> uniquePoints;
    uniquePoints.reserve(8);
    for (const Point2i& pt : candidates) {
        if (std::find(uniquePoints.begin(), uniquePoints.end(), pt) == uniquePoints.end()) {
            uniquePoints.push_back(pt);
        }
    }
    return uniquePoints;
}

CircleTrace generateDirectCartesianCircle(const Point2i& center, int radius)
{
    CircleTrace trace;
    trace.algorithm = CircleAlgorithm::DirectCartesian;
    trace.center = center;
    trace.radius = radius;

    if (radius <= 0) {
        return trace;
    }

    const std::int64_t rSq = static_cast<std::int64_t>(radius) * static_cast<std::int64_t>(radius);
    std::set<std::pair<int, int>> seenCumulative;

    trace.steps.reserve(static_cast<std::size_t>(radius) + 1);
    for (int x = 0; x <= radius; ++x) {
        const std::int64_t xSq = static_cast<std::int64_t>(x) * static_cast<std::int64_t>(x);
        const double yCalc = std::sqrt(static_cast<double>(rSq - xSq));
        const int yRounded = roundCoordinate(yCalc);

        CircleStep step;
        step.stepIndex = x;
        step.localPoint = Point2i{x, yRounded};
        step.calculatedY = yCalc;
        step.movement = (x == 0) ? CircleMove::Start : CircleMove::CartesianSample;
        step.activePixels = generateSymmetricCirclePoints(step.localPoint, center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels);

        trace.steps.push_back(std::move(step));
    }

    return trace;
}

CircleTrace generatePolarCircle(const Point2i& center, int radius, double deltaThetaDegrees)
{
    CircleTrace trace;
    trace.algorithm = CircleAlgorithm::Polar;
    trace.center = center;
    trace.radius = radius;
    trace.deltaThetaDegrees = deltaThetaDegrees;

    if (!isValidPolarInput(radius, deltaThetaDegrees)) {
        return trace;
    }

    std::set<std::pair<int, int>> seenCumulative;

    for (int i = 0; i < kMaxPolarSamples; ++i) {
        const double thetaDeg = static_cast<double>(i) * deltaThetaDegrees;
        if (thetaDeg >= 360.0 - kAngleEpsilon) {
            break;
        }

        const double thetaRad = thetaDeg * (kPi / 180.0);
        const double xCalc = static_cast<double>(radius) * std::cos(thetaRad);
        const double yCalc = static_cast<double>(radius) * std::sin(thetaRad);
        const Point2i local{roundCoordinate(xCalc), roundCoordinate(yCalc)};
        const Point2i world{center.x + local.x, center.y + local.y};

        CircleStep step;
        step.stepIndex = i;
        step.localPoint = local;
        step.calculatedX = xCalc;
        step.calculatedY = yCalc;
        step.angleDegrees = thetaDeg;
        step.movement = (i == 0) ? CircleMove::Start : CircleMove::PolarSample;
        step.activePixels.push_back(world);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels);

        trace.steps.push_back(std::move(step));
    }

    return trace;
}

CircleTrace generateIncrementalPolarCircle(const Point2i& center, int radius, double deltaThetaDegrees)
{
    CircleTrace trace;
    trace.algorithm = CircleAlgorithm::IncrementalPolar;
    trace.center = center;
    trace.radius = radius;
    trace.deltaThetaDegrees = deltaThetaDegrees;

    if (!isValidPolarInput(radius, deltaThetaDegrees)) {
        return trace;
    }

    const double deltaRad = deltaThetaDegrees * (kPi / 180.0);
    const double cosDelta = std::cos(deltaRad);
    const double sinDelta = std::sin(deltaRad);

    double x = static_cast<double>(radius);
    double y = 0.0;

    std::set<std::pair<int, int>> seenCumulative;

    for (int i = 0; i < kMaxPolarSamples; ++i) {
        const double thetaDeg = static_cast<double>(i) * deltaThetaDegrees;
        if (thetaDeg >= 360.0 - kAngleEpsilon) {
            break;
        }

        const Point2i local{roundCoordinate(x), roundCoordinate(y)};
        const Point2i world{center.x + local.x, center.y + local.y};

        CircleStep step;
        step.stepIndex = i;
        step.localPoint = local;
        step.calculatedX = x;
        step.calculatedY = y;
        step.angleDegrees = thetaDeg;
        step.movement = (i == 0) ? CircleMove::Start : CircleMove::IncrementalRotation;
        step.activePixels.push_back(world);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels);

        trace.steps.push_back(std::move(step));

        // Rotate using full-precision floating-point coordinates (never rounded).
        const double xNew = x * cosDelta - y * sinDelta;
        const double yNew = x * sinDelta + y * cosDelta;
        x = xNew;
        y = yNew;
    }

    return trace;
}

CircleTrace generateMidpointCircle(const Point2i& center, int radius)
{
    CircleTrace trace;
    trace.algorithm = CircleAlgorithm::Midpoint;
    trace.center = center;
    trace.radius = radius;

    if (radius <= 0) {
        return trace;
    }

    std::int64_t x = 0;
    std::int64_t y = static_cast<std::int64_t>(radius);
    std::int64_t p = 1 - static_cast<std::int64_t>(radius);
    trace.initialDecisionParameter = p;

    std::set<std::pair<int, int>> seenCumulative;
    int stepIndex = 0;

    while (x <= y) {
        const Point2i local{static_cast<int>(x), static_cast<int>(y)};
        const std::int64_t pBefore = p;
        CircleMove move = CircleMove::East;

        if (p < 0) {
            p = p + 2 * x + 3;
            x = x + 1;
            move = CircleMove::East;
        } else {
            p = p + 2 * (x - y) + 5;
            x = x + 1;
            y = y - 1;
            move = CircleMove::SouthEast;
        }

        CircleStep step;
        step.stepIndex = stepIndex++;
        step.localPoint = local;
        step.decisionBefore = pBefore;
        step.decisionAfter = p;
        step.movement = move;
        step.activePixels = generateSymmetricCirclePoints(local, center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels);

        trace.steps.push_back(std::move(step));
    }

    return trace;
}

CircleTrace generateBresenhamCircle(const Point2i& center, int radius)
{
    CircleTrace trace;
    trace.algorithm = CircleAlgorithm::Bresenham;
    trace.center = center;
    trace.radius = radius;

    if (radius <= 0) {
        return trace;
    }

    std::int64_t x = 0;
    std::int64_t y = static_cast<std::int64_t>(radius);
    std::int64_t d = 3 - 2 * static_cast<std::int64_t>(radius);
    trace.initialDecisionParameter = d;

    std::set<std::pair<int, int>> seenCumulative;
    int stepIndex = 0;

    while (x <= y) {
        const Point2i local{static_cast<int>(x), static_cast<int>(y)};
        const std::int64_t dBefore = d;
        CircleMove move = CircleMove::East;

        if (d < 0) {
            d = d + 4 * x + 6;
            move = CircleMove::East;
        } else {
            d = d + 4 * (x - y) + 10;
            y = y - 1;
            move = CircleMove::SouthEast;
        }
        x = x + 1;

        CircleStep step;
        step.stepIndex = stepIndex++;
        step.localPoint = local;
        step.decisionBefore = dBefore;
        step.decisionAfter = d;
        step.movement = move;
        step.activePixels = generateSymmetricCirclePoints(local, center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels);

        trace.steps.push_back(std::move(step));
    }

    return trace;
}
