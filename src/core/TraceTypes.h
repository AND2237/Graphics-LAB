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
