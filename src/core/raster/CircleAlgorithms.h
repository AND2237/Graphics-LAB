#pragma once

#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"

#include <vector>

std::vector<Point2i> generateSymmetricCirclePoints(const Point2i& local, const Point2i& center);

CircleTrace generateDirectCartesianCircle(const Point2i& center, int radius);
CircleTrace generatePolarCircle(const Point2i& center, int radius, double deltaThetaDegrees);
CircleTrace generateIncrementalPolarCircle(const Point2i& center, int radius, double deltaThetaDegrees);
CircleTrace generateMidpointCircle(const Point2i& center, int radius);
CircleTrace generateBresenhamCircle(const Point2i& center, int radius);
