#pragma once

#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"

#include <vector>

Matrix3x3 makeIdentityMatrix();
Matrix3x3 makeTranslationMatrix(double tx, double ty);
Matrix3x3 makeScalingMatrix(double sx, double sy);
Matrix3x3 makeRotationMatrix(double angleDegrees);
Matrix3x3 makePivotRotationMatrix(double angleDegrees, const Point2d& pivot);
Matrix3x3 makeReflectionMatrix(ReflectionAxis axis);
Matrix3x3 makeHorizontalShearMatrix(double shx);
Matrix3x3 makeVerticalShearMatrix(double shy);

Matrix3x3 buildOperationMatrix(const TransformOperation& op);
Matrix3x3 multiplyMatrices(const Matrix3x3& lhs, const Matrix3x3& rhs);
Point2d transformPoint(const Matrix3x3& matrix, const Point2d& point);
Polygon2d transformPolygon(const Matrix3x3& matrix, const Polygon2d& polygon);

Matrix3x3 composeTransformationSequence(const std::vector<TransformOperation>& operations);
TransformTrace generateTransformTrace(const Polygon2d& originalPolygon,
                                      const std::vector<TransformOperation>& operations);
