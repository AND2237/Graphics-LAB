#include "core/transform/TransformationAlgorithms.h"

#include <cmath>

namespace {

constexpr double kPi = 3.14159265358979323846;

bool isValidPolygon(const Polygon2d& polygon)
{
    if (polygon.size() < 3) {
        return false;
    }
    for (const Point2d& p : polygon) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
            return false;
        }
    }
    return true;
}

bool isValidOperation(const TransformOperation& op)
{
    switch (op.type) {
    case TransformType::Translation:
        return std::isfinite(op.tx) && std::isfinite(op.ty);
    case TransformType::Scaling:
        return std::isfinite(op.sx) && std::isfinite(op.sy);
    case TransformType::Rotation:
        return std::isfinite(op.angleDegrees)
            && std::isfinite(op.pivot.x)
            && std::isfinite(op.pivot.y);
    case TransformType::Reflection:
        return true;
    case TransformType::Shearing:
        return std::isfinite(op.shearFactor);
    }
    return false;
}

} // namespace

Matrix3x3 makeIdentityMatrix()
{
    return Matrix3x3::identity();
}

Matrix3x3 makeTranslationMatrix(double tx, double ty)
{
    Matrix3x3 m = Matrix3x3::identity();
    m.set(0, 2, tx);
    m.set(1, 2, ty);
    return m;
}

Matrix3x3 makeScalingMatrix(double sx, double sy)
{
    Matrix3x3 m = Matrix3x3::identity();
    m.set(0, 0, sx);
    m.set(1, 1, sy);
    return m;
}

Matrix3x3 makeRotationMatrix(double angleDegrees)
{
    const double rad = angleDegrees * (kPi / 180.0);
    const double c = std::cos(rad);
    const double s = std::sin(rad);

    Matrix3x3 m = Matrix3x3::identity();
    m.set(0, 0, c);
    m.set(0, 1, -s);
    m.set(1, 0, s);
    m.set(1, 1, c);
    return m;
}

Matrix3x3 makePivotRotationMatrix(double angleDegrees, const Point2d& pivot)
{
    // M = T(a, b) * R(theta) * T(-a, -b)
    const Matrix3x3 toOrigin = makeTranslationMatrix(-pivot.x, -pivot.y);
    const Matrix3x3 rot = makeRotationMatrix(angleDegrees);
    const Matrix3x3 back = makeTranslationMatrix(pivot.x, pivot.y);
    return multiplyMatrices(back, multiplyMatrices(rot, toOrigin));
}

Matrix3x3 makeReflectionMatrix(ReflectionAxis axis)
{
    Matrix3x3 m = Matrix3x3::identity();
    switch (axis) {
    case ReflectionAxis::XAxis:
        m.set(1, 1, -1.0);
        break;
    case ReflectionAxis::YAxis:
        m.set(0, 0, -1.0);
        break;
    case ReflectionAxis::Origin:
        m.set(0, 0, -1.0);
        m.set(1, 1, -1.0);
        break;
    case ReflectionAxis::LineYEqualsX:
        m.set(0, 0, 0.0);
        m.set(0, 1, 1.0);
        m.set(1, 0, 1.0);
        m.set(1, 1, 0.0);
        break;
    }
    return m;
}

Matrix3x3 makeHorizontalShearMatrix(double shx)
{
    Matrix3x3 m = Matrix3x3::identity();
    m.set(0, 1, shx);
    return m;
}

Matrix3x3 makeVerticalShearMatrix(double shy)
{
    Matrix3x3 m = Matrix3x3::identity();
    m.set(1, 0, shy);
    return m;
}

Matrix3x3 buildOperationMatrix(const TransformOperation& op)
{
    switch (op.type) {
    case TransformType::Translation:
        return makeTranslationMatrix(op.tx, op.ty);
    case TransformType::Scaling:
        return makeScalingMatrix(op.sx, op.sy);
    case TransformType::Rotation:
        if (op.pivot.x == 0.0 && op.pivot.y == 0.0) {
            return makeRotationMatrix(op.angleDegrees);
        }
        return makePivotRotationMatrix(op.angleDegrees, op.pivot);
    case TransformType::Reflection:
        return makeReflectionMatrix(op.reflectionAxis);
    case TransformType::Shearing:
        return (op.shearAxis == ShearAxis::Horizontal)
            ? makeHorizontalShearMatrix(op.shearFactor)
            : makeVerticalShearMatrix(op.shearFactor);
    }
    return Matrix3x3::identity();
}

Matrix3x3 multiplyMatrices(const Matrix3x3& lhs, const Matrix3x3& rhs)
{
    Matrix3x3 result;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += lhs.at(r, k) * rhs.at(k, c);
            }
            result.set(r, c, sum);
        }
    }
    return result;
}

Point2d transformPoint(const Matrix3x3& matrix, const Point2d& point)
{
    // Column vector P = [x, y, 1]^T, P' = M * P
    const double x = matrix.at(0, 0) * point.x + matrix.at(0, 1) * point.y + matrix.at(0, 2);
    const double y = matrix.at(1, 0) * point.x + matrix.at(1, 1) * point.y + matrix.at(1, 2);
    const double w = matrix.at(2, 0) * point.x + matrix.at(2, 1) * point.y + matrix.at(2, 2);

    if (w != 1.0 && std::abs(w) > 1e-12) {
        return Point2d{x / w, y / w};
    }
    return Point2d{x, y};
}

Polygon2d transformPolygon(const Matrix3x3& matrix, const Polygon2d& polygon)
{
    Polygon2d result;
    result.reserve(polygon.size());
    for (const Point2d& vertex : polygon) {
        result.push_back(transformPoint(matrix, vertex));
    }
    return result;
}

Matrix3x3 composeTransformationSequence(const std::vector<TransformOperation>& operations)
{
    // Execution order: M1 first, M2 second => M_combined = M_n * ... * M2 * M1
    Matrix3x3 composite = Matrix3x3::identity();
    for (const TransformOperation& op : operations) {
        if (!isValidOperation(op)) {
            return Matrix3x3::identity();
        }
        const Matrix3x3 opMat = buildOperationMatrix(op);
        composite = multiplyMatrices(opMat, composite);
    }
    return composite;
}

TransformTrace generateTransformTrace(const Polygon2d& originalPolygon,
                                      const std::vector<TransformOperation>& operations)
{
    TransformTrace trace;
    if (!isValidPolygon(originalPolygon)) {
        return trace;
    }

    for (const TransformOperation& op : operations) {
        if (!isValidOperation(op)) {
            return trace;
        }
    }

    trace.originalPolygon = originalPolygon;
    trace.operations = operations;

    Matrix3x3 composite = Matrix3x3::identity();
    Polygon2d currentVertices = originalPolygon;

    // Step 0: unmodified original polygon
    TransformStep initialStep;
    initialStep.stepIndex = 0;
    initialStep.operationIndex = -1;
    initialStep.operation = std::nullopt;
    initialStep.appliedMatrix = Matrix3x3::identity();
    initialStep.compositeMatrix = composite;
    initialStep.verticesBefore = currentVertices;
    initialStep.verticesAfter = currentVertices;
    trace.steps.push_back(std::move(initialStep));

    for (std::size_t i = 0; i < operations.size(); ++i) {
        const TransformOperation& op = operations[i];
        const Matrix3x3 applied = buildOperationMatrix(op);
        composite = multiplyMatrices(applied, composite);
        Polygon2d after = transformPolygon(applied, currentVertices);

        TransformStep step;
        step.stepIndex = static_cast<int>(i) + 1;
        step.operationIndex = static_cast<int>(i);
        step.operation = op;
        step.appliedMatrix = applied;
        step.compositeMatrix = composite;
        step.verticesBefore = currentVertices;
        step.verticesAfter = after;

        currentVertices = std::move(after);
        trace.steps.push_back(std::move(step));
    }

    trace.finalPolygon = std::move(currentVertices);
    return trace;
}
