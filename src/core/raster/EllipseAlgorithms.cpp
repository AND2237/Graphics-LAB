#include "core/raster/EllipseAlgorithms.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kAngleEpsilon = 1e-9;
constexpr double kMinEllipseDeltaThetaDegrees = 0.5;
constexpr double kMaxEllipseDeltaThetaDegrees = 90.0;

int roundCoordinate(double value)
{
    return static_cast<int>(std::lround(value));
}

bool isValidAngularStep(double deltaThetaDegrees)
{
    return std::isfinite(deltaThetaDegrees)
        && deltaThetaDegrees >= kMinEllipseDeltaThetaDegrees
        && deltaThetaDegrees <= kMaxEllipseDeltaThetaDegrees;
}

void appendUniquePixels(const std::vector<Point2i>& candidates,
                        std::set<std::pair<int, int>>& seenCumulative,
                        std::vector<Point2i>& outStepNewPixels,
                        std::vector<Point2i>& outTraceCumulative)
{
    for (const Point2i& p : candidates) {
        if (seenCumulative.insert({p.x, p.y}).second) {
            outStepNewPixels.push_back(p);
            outTraceCumulative.push_back(p);
        }
    }
}

void populateDegenerateEllipseTrace(EllipseTrace& trace)
{
    trace.isDegenerate = true;
    std::set<std::pair<int, int>> seenCumulative;

    if (trace.rx == 0 && trace.ry == 0) {
        EllipseStep step;
        step.stepIndex = 0;
        step.localPoint = Point2i{0, 0};
        step.calculatedX = 0.0;
        step.calculatedY = 0.0;
        step.movement = EllipseMove::Degenerate;
        step.activePixels = generateFourSymmetricEllipsePoints(step.localPoint, trace.center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels, trace.cumulativePixels);
        trace.steps.push_back(std::move(step));
        return;
    }

    if (trace.rx == 0) {
        // Vertical line segment along x = 0 from y = ry down to 0 via 4-way symmetry
        int stepIndex = 0;
        for (int y = trace.ry; y >= 0; --y) {
            EllipseStep step;
            step.stepIndex = stepIndex++;
            step.localPoint = Point2i{0, y};
            step.calculatedX = 0.0;
            step.calculatedY = static_cast<double>(y);
            step.movement = EllipseMove::Degenerate;
            step.activePixels = generateFourSymmetricEllipsePoints(step.localPoint, trace.center);
            appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels, trace.cumulativePixels);
            trace.steps.push_back(std::move(step));
        }
        return;
    }

    // Horizontal line segment along y = 0 from x = 0 through rx via 4-way symmetry
    for (int x = 0; x <= trace.rx; ++x) {
        EllipseStep step;
        step.stepIndex = x;
        step.localPoint = Point2i{x, 0};
        step.calculatedX = static_cast<double>(x);
        step.calculatedY = 0.0;
        step.movement = EllipseMove::Degenerate;
        step.activePixels = generateFourSymmetricEllipsePoints(step.localPoint, trace.center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels, trace.cumulativePixels);
        trace.steps.push_back(std::move(step));
    }
}

std::vector<double> buildFirstQuadrantAngles(double deltaThetaDegrees)
{
    std::vector<double> angles;
    for (int i = 0; ; ++i) {
        double thetaDeg = static_cast<double>(i) * deltaThetaDegrees;
        if (thetaDeg >= 90.0 - kAngleEpsilon) {
            thetaDeg = 90.0;
        }
        angles.push_back(thetaDeg);
        if (thetaDeg >= 90.0 - kAngleEpsilon) {
            break;
        }
    }
    return angles;
}

} // namespace

std::vector<Point2i> generateFourSymmetricEllipsePoints(const Point2i& local, const Point2i& center)
{
    const Point2i candidates[4] = {
        {center.x + local.x, center.y + local.y},
        {center.x - local.x, center.y + local.y},
        {center.x + local.x, center.y - local.y},
        {center.x - local.x, center.y - local.y}
    };

    std::vector<Point2i> uniquePoints;
    uniquePoints.reserve(4);
    for (const Point2i& pt : candidates) {
        if (std::find(uniquePoints.begin(), uniquePoints.end(), pt) == uniquePoints.end()) {
            uniquePoints.push_back(pt);
        }
    }
    return uniquePoints;
}

EllipseTrace generateDirectCartesianEllipse(const Point2i& center, int rx, int ry)
{
    EllipseTrace trace;
    trace.algorithm = EllipseAlgorithm::DirectCartesian;
    trace.center = center;
    trace.rx = rx;
    trace.ry = ry;

    if (rx < 0 || ry < 0) {
        return trace;
    }

    if (rx == 0 || ry == 0) {
        populateDegenerateEllipseTrace(trace);
        return trace;
    }

    const double rxSq = static_cast<double>(rx) * static_cast<double>(rx);
    std::set<std::pair<int, int>> seenCumulative;

    trace.steps.reserve(static_cast<std::size_t>(rx) + 1);
    for (int x = 0; x <= rx; ++x) {
        const double xSq = static_cast<double>(x) * static_cast<double>(x);
        const double radicand = std::max(0.0, 1.0 - (xSq / rxSq));
        const double yCalc = static_cast<double>(ry) * std::sqrt(radicand);
        const int yRounded = roundCoordinate(yCalc);

        EllipseStep step;
        step.stepIndex = x;
        step.localPoint = Point2i{x, yRounded};
        step.calculatedX = static_cast<double>(x);
        step.calculatedY = yCalc;
        step.movement = EllipseMove::Sample;
        step.activePixels = generateFourSymmetricEllipsePoints(step.localPoint, center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels, trace.cumulativePixels);

        trace.steps.push_back(std::move(step));
    }

    return trace;
}

EllipseTrace generateParametricEllipse(const Point2i& center, int rx, int ry, double deltaThetaDegrees)
{
    EllipseTrace trace;
    trace.algorithm = EllipseAlgorithm::Parametric;
    trace.center = center;
    trace.rx = rx;
    trace.ry = ry;
    trace.deltaThetaDegrees = deltaThetaDegrees;

    if (rx < 0 || ry < 0 || !isValidAngularStep(deltaThetaDegrees)) {
        return trace;
    }

    if (rx == 0 || ry == 0) {
        populateDegenerateEllipseTrace(trace);
        return trace;
    }

    const std::vector<double> angles = buildFirstQuadrantAngles(deltaThetaDegrees);
    std::set<std::pair<int, int>> seenCumulative;
    trace.steps.reserve(angles.size());

    for (std::size_t i = 0; i < angles.size(); ++i) {
        const double thetaDeg = angles[i];
        const double thetaRad = thetaDeg * (kPi / 180.0);
        const double xCalc = static_cast<double>(rx) * std::cos(thetaRad);
        const double yCalc = static_cast<double>(ry) * std::sin(thetaRad);

        EllipseStep step;
        step.stepIndex = static_cast<int>(i);
        step.localPoint = Point2i{roundCoordinate(xCalc), roundCoordinate(yCalc)};
        step.calculatedX = xCalc;
        step.calculatedY = yCalc;
        step.angleDegrees = thetaDeg;
        step.movement = EllipseMove::Sample;
        step.activePixels = generateFourSymmetricEllipsePoints(step.localPoint, center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels, trace.cumulativePixels);

        trace.steps.push_back(std::move(step));
    }

    return trace;
}

EllipseTrace generatePolarEllipse(const Point2i& center, int rx, int ry, double deltaThetaDegrees)
{
    EllipseTrace trace;
    trace.algorithm = EllipseAlgorithm::Polar;
    trace.center = center;
    trace.rx = rx;
    trace.ry = ry;
    trace.deltaThetaDegrees = deltaThetaDegrees;

    if (rx < 0 || ry < 0 || !isValidAngularStep(deltaThetaDegrees)) {
        return trace;
    }

    if (rx == 0 || ry == 0) {
        populateDegenerateEllipseTrace(trace);
        return trace;
    }

    const double rxSq = static_cast<double>(rx) * static_cast<double>(rx);
    const double rySq = static_cast<double>(ry) * static_cast<double>(ry);
    const std::vector<double> angles = buildFirstQuadrantAngles(deltaThetaDegrees);
    std::set<std::pair<int, int>> seenCumulative;
    trace.steps.reserve(angles.size());

    for (std::size_t i = 0; i < angles.size(); ++i) {
        const double thetaDeg = angles[i];
        const double thetaRad = thetaDeg * (kPi / 180.0);
        const double cosT = std::cos(thetaRad);
        const double sinT = std::sin(thetaRad);

        const double denom = std::sqrt((cosT * cosT) / rxSq + (sinT * sinT) / rySq);
        const double rTheta = 1.0 / denom;
        const double xCalc = rTheta * cosT;
        const double yCalc = rTheta * sinT;

        EllipseStep step;
        step.stepIndex = static_cast<int>(i);
        step.localPoint = Point2i{roundCoordinate(xCalc), roundCoordinate(yCalc)};
        step.calculatedX = xCalc;
        step.calculatedY = yCalc;
        step.angleDegrees = thetaDeg;
        step.radialDistance = rTheta;
        step.movement = EllipseMove::Sample;
        step.activePixels = generateFourSymmetricEllipsePoints(step.localPoint, center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels, trace.cumulativePixels);

        trace.steps.push_back(std::move(step));
    }

    return trace;
}

EllipseTrace generateMidpointEllipse(const Point2i& center, int rx, int ry)
{
    EllipseTrace trace;
    trace.algorithm = EllipseAlgorithm::Midpoint;
    trace.center = center;
    trace.rx = rx;
    trace.ry = ry;

    if (rx < 0 || ry < 0) {
        return trace;
    }

    if (rx == 0 || ry == 0) {
        populateDegenerateEllipseTrace(trace);
        return trace;
    }

    const std::int64_t rx64 = static_cast<std::int64_t>(rx);
    const std::int64_t ry64 = static_cast<std::int64_t>(ry);
    const std::int64_t rxSquared = rx64 * rx64;
    const std::int64_t rySquared = ry64 * ry64;

    std::int64_t x = 0;
    std::int64_t y = ry64;
    std::int64_t dx = 0;
    std::int64_t dy = 2 * rxSquared * y;

    double p1 = static_cast<double>(rySquared)
        - static_cast<double>(rxSquared * ry64)
        + 0.25 * static_cast<double>(rxSquared);
    trace.initialP1 = p1;

    std::set<std::pair<int, int>> seenCumulative;
    int stepIndex = 0;

    // Region 1: dx < dy
    while (dx < dy) {
        const Point2i currentLocal{static_cast<int>(x), static_cast<int>(y)};
        const std::int64_t dxBefore = dx;
        const std::int64_t dyBefore = dy;
        const double p1Before = p1;
        EllipseMove move = EllipseMove::East;

        x = x + 1;
        dx = dx + 2 * rySquared;

        if (p1 < 0.0) {
            p1 = p1 + static_cast<double>(dx) + static_cast<double>(rySquared);
            move = EllipseMove::East;
        } else {
            y = y - 1;
            dy = dy - 2 * rxSquared;
            p1 = p1 + static_cast<double>(dx - dy) + static_cast<double>(rySquared);
            move = EllipseMove::SouthEast;
        }

        EllipseStep step;
        step.stepIndex = stepIndex++;
        step.localPoint = currentLocal;
        step.region = EllipseRegion::Region1;
        step.dx = dxBefore;
        step.dy = dyBefore;
        step.decisionBefore = p1Before;
        step.decisionAfter = p1;
        step.movement = move;
        step.activePixels = generateFourSymmetricEllipsePoints(currentLocal, center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels, trace.cumulativePixels);

        trace.steps.push_back(std::move(step));
    }

    // Region 2: y >= 0
    const double xHalf = static_cast<double>(x) + 0.5;
    const double yMinusOne = static_cast<double>(y - 1);
    double p2 = static_cast<double>(rySquared) * (xHalf * xHalf)
        + static_cast<double>(rxSquared) * (yMinusOne * yMinusOne)
        - static_cast<double>(rxSquared * rySquared);
    trace.initialP2 = p2;

    while (y >= 0) {
        const Point2i currentLocal{static_cast<int>(x), static_cast<int>(y)};
        const std::int64_t dxBefore = dx;
        const std::int64_t dyBefore = dy;
        const double p2Before = p2;
        EllipseMove move = EllipseMove::South;

        y = y - 1;
        dy = dy - 2 * rxSquared;

        if (p2 > 0.0) {
            p2 = p2 + static_cast<double>(rxSquared) - static_cast<double>(dy);
            move = EllipseMove::South;
        } else {
            x = x + 1;
            dx = dx + 2 * rySquared;
            p2 = p2 + static_cast<double>(dx - dy) + static_cast<double>(rxSquared);
            move = EllipseMove::SouthEast;
        }

        EllipseStep step;
        step.stepIndex = stepIndex++;
        step.localPoint = currentLocal;
        step.region = EllipseRegion::Region2;
        step.dx = dxBefore;
        step.dy = dyBefore;
        step.decisionBefore = p2Before;
        step.decisionAfter = p2;
        step.movement = move;
        step.activePixels = generateFourSymmetricEllipsePoints(currentLocal, center);
        appendUniquePixels(step.activePixels, seenCumulative, step.plottedPixels, trace.cumulativePixels);

        trace.steps.push_back(std::move(step));
    }

    return trace;
}
