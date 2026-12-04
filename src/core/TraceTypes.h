#pragma once

#include "core/GeometryTypes.h"

#include <cstdint>
#include <optional>
#include <vector>

struct RasterizationStep {
    int stepIndex = 0;
    std::vector<Point2i> plottedPixels;
    std::optional<Point2i> activePixel;
};

struct RasterizationTrace {
    std::vector<RasterizationStep> steps;

    bool isEmpty() const noexcept
    {
        return steps.empty();
    }

    bool isValid() const noexcept
    {
        return !steps.empty();
    }

    int stepCount() const noexcept
    {
        return static_cast<int>(steps.size());
    }

    const RasterizationStep* stepAt(int index) const noexcept
    {
        if (index < 0 || index >= stepCount()) {
            return nullptr;
        }
        return &steps[static_cast<std::size_t>(index)];
    }
};

enum class LineAlgorithm {
    DDA = 0,
    Bresenham
};

enum class LineMove {
    Start = 0,
    DDAIncrement,
    East,
    West,
    North,
    South,
    NorthEast,
    NorthWest,
    SouthEast,
    SouthWest
};

struct LineStep {
    int stepIndex = 0;
    Point2i pixel;
    std::optional<double> calculatedX;
    std::optional<double> calculatedY;
    std::optional<std::int64_t> decisionParameter;
    std::optional<std::int64_t> decisionParameterBeforeMove;
    LineMove movement = LineMove::Start;
};

struct LineTrace {
    LineAlgorithm algorithm = LineAlgorithm::DDA;
    Point2i start;
    Point2i end;

    int dx = 0;
    int dy = 0;
    int totalSteps = 0;

    // DDA metadata
    double xIncrement = 0.0;
    double yIncrement = 0.0;

    // Bresenham metadata
    bool xMajor = true;
    int sx = 1;
    int sy = 1;
    std::int64_t initialDecisionParameter = 0;

    std::vector<LineStep> steps;

    bool isEmpty() const noexcept
    {
        return steps.empty();
    }

    bool isValid() const noexcept
    {
        return !steps.empty();
    }

    int stepCount() const noexcept
    {
        return static_cast<int>(steps.size());
    }

    const LineStep* stepAt(int index) const noexcept
    {
        if (index < 0 || index >= stepCount()) {
            return nullptr;
        }
        return &steps[static_cast<std::size_t>(index)];
    }
};

enum class CircleAlgorithm {
    DirectCartesian = 0,
    Polar,
    IncrementalPolar,
    Midpoint,
    Bresenham
};

enum class CircleMove {
    Start = 0,
    East,
    SouthEast,
    CartesianSample,
    PolarSample,
    IncrementalRotation
};

struct CircleStep {
    int stepIndex = 0;
    Point2i localPoint;
    std::optional<double> calculatedX;
    std::optional<double> calculatedY;
    std::optional<double> angleDegrees;
    std::optional<std::int64_t> decisionBefore;
    std::optional<std::int64_t> decisionAfter;
    CircleMove movement = CircleMove::Start;
    std::vector<Point2i> activePixels;
    std::vector<Point2i> plottedPixels;
};

struct CircleTrace {
    CircleAlgorithm algorithm = CircleAlgorithm::Midpoint;
    Point2i center;
    int radius = 0;
    double deltaThetaDegrees = 0.0;
    std::int64_t initialDecisionParameter = 0;
    std::vector<CircleStep> steps;

    bool isEmpty() const noexcept
    {
        return steps.empty();
    }

    bool isValid() const noexcept
    {
        return !steps.empty();
    }

    int stepCount() const noexcept
    {
        return static_cast<int>(steps.size());
    }

    const CircleStep* stepAt(int index) const noexcept
    {
        if (index < 0 || index >= stepCount()) {
            return nullptr;
        }
        return &steps[static_cast<std::size_t>(index)];
    }
};

enum class EllipseAlgorithm {
    DirectCartesian = 0,
    Parametric,
    Polar,
    Midpoint
};

enum class EllipseRegion {
    None = 0,
    Region1,
    Region2
};

enum class EllipseMove {
    Sample = 0,
    East,
    South,
    SouthEast,
    Degenerate
};

struct EllipseStep {
    int stepIndex = 0;
    Point2i localPoint;
    EllipseRegion region = EllipseRegion::None;
    std::optional<double> calculatedX;
    std::optional<double> calculatedY;
    std::optional<double> angleDegrees;
    std::optional<double> radialDistance;
    std::optional<std::int64_t> dx;
    std::optional<std::int64_t> dy;
    std::optional<double> decisionBefore;
    std::optional<double> decisionAfter;
    EllipseMove movement = EllipseMove::Sample;
    std::vector<Point2i> activePixels;
    std::vector<Point2i> plottedPixels;
};

struct EllipseTrace {
    EllipseAlgorithm algorithm = EllipseAlgorithm::Midpoint;
    Point2i center;
    int rx = 0;
    int ry = 0;
    double deltaThetaDegrees = 0.0;
    double initialP1 = 0.0;
    std::optional<double> initialP2;
    bool isDegenerate = false;
    std::vector<Point2i> cumulativePixels;
    std::vector<EllipseStep> steps;

    bool isEmpty() const noexcept
    {
        return steps.empty();
    }

    bool isValid() const noexcept
    {
        return !steps.empty();
    }

    int stepCount() const noexcept
    {
        return static_cast<int>(steps.size());
    }

    const EllipseStep* stepAt(int index) const noexcept
    {
        if (index < 0 || index >= stepCount()) {
            return nullptr;
        }
        return &steps[static_cast<std::size_t>(index)];
    }
};
