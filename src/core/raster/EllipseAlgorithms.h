#pragma once

#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"

#include <vector>

std::vector<Point2i> generateFourSymmetricEllipsePoints(const Point2i& local, const Point2i& center);

EllipseTrace generateDirectCartesianEllipse(const Point2i& center, int rx, int ry);
EllipseTrace generateParametricEllipse(const Point2i& center, int rx, int ry, double deltaThetaDegrees);
EllipseTrace generatePolarEllipse(const Point2i& center, int rx, int ry, double deltaThetaDegrees);
EllipseTrace generateMidpointEllipse(const Point2i& center, int rx, int ry);
