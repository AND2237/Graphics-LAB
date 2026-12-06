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

enum class TransformType {
    Translation = 0,
    Scaling,
    Rotation,
    Reflection,
    Shearing
};

enum class ReflectionAxis {
    XAxis = 0,
    YAxis,
    Origin,
    LineYEqualsX
};

enum class ShearAxis {
    Horizontal = 0,
    Vertical
};

struct TransformOperation {
    TransformType type = TransformType::Translation;

    // Translation
    double tx = 0.0;
    double ty = 0.0;

    // Scaling
    double sx = 1.0;
    double sy = 1.0;

    // Rotation
    double angleDegrees = 0.0;
    Point2d pivot{0.0, 0.0};

    // Reflection
    ReflectionAxis reflectionAxis = ReflectionAxis::XAxis;

    // Shearing
    ShearAxis shearAxis = ShearAxis::Horizontal;
    double shearFactor = 0.0;
};

struct TransformStep {
    int stepIndex = 0;
    int operationIndex = -1;
    std::optional<TransformOperation> operation;
    Matrix3x3 appliedMatrix;
    Matrix3x3 compositeMatrix;
    Polygon2d verticesBefore;
    Polygon2d verticesAfter;
};

struct TransformTrace {
    Polygon2d originalPolygon;
    std::vector<TransformOperation> operations;
    std::vector<TransformStep> steps;
    Polygon2d finalPolygon;

    bool isEmpty() const noexcept
    {
        return steps.empty();
    }

    bool isValid() const noexcept
    {
        return !steps.empty() && originalPolygon.size() >= 3;
    }

    int stepCount() const noexcept
    {
        return static_cast<int>(steps.size());
    }

    const TransformStep* stepAt(int index) const noexcept
    {
        if (index < 0 || index >= stepCount()) {
            return nullptr;
        }
        return &steps[static_cast<std::size_t>(index)];
    }
};

enum class ClipBoundary {
    None = 0,
    Left,
    Right,
    Bottom,
    Top
};

enum class ClipDecision {
    Initial = 0,
    Inside,
    Outside,
    TrivialAccept,
    TrivialReject,
    ClipEdge,
    RejectConstraint,
    UpdateEnter,
    UpdateLeave,
    KeepConstraint,
    KeepParallel
};

enum class ClipAlgorithm {
    Point = 0,
    CohenSutherland,
    LiangBarsky,
    SutherlandHodgman,
    WindowToViewport
};

struct PointClipTrace {
    Rect2d window;
    Point2d point;
    bool accepted = false;
    bool xInside = false;
    bool yInside = false;
    bool valid = false;

    bool isValid() const noexcept
    {
        return valid && window.isValid();
    }
};

struct LineClipStep {
    int stepIndex = 0;
    ClipDecision decision = ClipDecision::Initial;
    ClipBoundary activeBoundary = ClipBoundary::None;
    Point2d p1;
    Point2d p2;
    std::uint8_t outcode1 = 0;
    std::uint8_t outcode2 = 0;
    double p = 0.0;
    double q = 0.0;
    std::optional<double> r;
    double tEnter = 0.0;
    double tLeave = 1.0;
    std::optional<Point2d> intersection;
    bool visible = false;
};

struct LineClipTrace {
    ClipAlgorithm algorithm = ClipAlgorithm::CohenSutherland;
    Rect2d window;
    Point2d originalP1;
    Point2d originalP2;
    std::optional<Point2d> clippedP1;
    std::optional<Point2d> clippedP2;
    bool accepted = false;
    bool terminatedByGuard = false;
    std::vector<LineClipStep> steps;

    bool isEmpty() const noexcept
    {
        return steps.empty();
    }

    bool isValid() const noexcept
    {
        return !steps.empty() && window.isValid() && !terminatedByGuard;
    }

    int stepCount() const noexcept
    {
        return static_cast<int>(steps.size());
    }

    const LineClipStep* stepAt(int index) const noexcept
    {
        if (index < 0 || index >= stepCount()) {
            return nullptr;
        }
        return &steps[static_cast<std::size_t>(index)];
    }
};

enum class PolygonClipCase {
    Initial = 0,
    InToIn,
    InToOut,
    OutToOut,
    OutToIn
};

struct PolygonClipEdgeStep {
    Point2d edgeStart;
    Point2d edgeEnd;
    bool startInside = false;
    bool endInside = false;
    PolygonClipCase clipCase = PolygonClipCase::Initial;
    std::optional<Point2d> intersection;
    Polygon2d emittedVertices;
};

struct PolygonClipStep {
    int stepIndex = 0;
    ClipBoundary boundary = ClipBoundary::None;
    double boundaryValue = 0.0;
    Polygon2d inputPolygon;
    Polygon2d outputPolygon;
    std::vector<PolygonClipEdgeStep> edgeSteps;
};

struct PolygonClipTrace {
    Rect2d window;
    Polygon2d originalPolygon;
    Polygon2d clippedPolygon;
    std::vector<PolygonClipStep> steps;

    bool isEmpty() const noexcept
    {
        return steps.empty();
    }

    bool isValid() const noexcept
    {
        return !steps.empty() && window.isValid() && originalPolygon.size() >= 3;
    }

    int stepCount() const noexcept
    {
        return static_cast<int>(steps.size());
    }

    const PolygonClipStep* stepAt(int index) const noexcept
    {
        if (index < 0 || index >= stepCount()) {
            return nullptr;
        }
        return &steps[static_cast<std::size_t>(index)];
    }
};

struct WindowViewportTrace {
    Rect2d window;
    Rect2d viewport;
    double sx = 1.0;
    double sy = 1.0;
    double tx = 0.0;
    double ty = 0.0;
    Matrix3x3 matrix;
    Polygon2d windowPolygon;
    Polygon2d viewportPolygon;
    bool hasPoint = false;
    Point2d windowPoint;
    Point2d viewportPoint;
    bool valid = false;

    bool isValid() const noexcept
    {
        return valid && window.isValid() && viewport.isValid();
    }
};
