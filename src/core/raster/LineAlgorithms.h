#pragma once

#include "core/GeometryTypes.h"
#include "core/TraceTypes.h"

LineTrace generateDdaLine(const Point2i& start, const Point2i& end);
LineTrace generateBresenhamLine(const Point2i& start, const Point2i& end);
