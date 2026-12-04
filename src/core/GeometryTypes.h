#pragma once

// Mathematical coordinate convention used across Core:
//   +X points right, +Y points upward.
// Screen-space Y inversion is strictly confined to UI rendering (CanvasWidget).

struct Point2i {
    int x = 0;
    int y = 0;

    constexpr bool operator==(const Point2i& other) const noexcept
    {
        return x == other.x && y == other.y;
    }

    constexpr bool operator!=(const Point2i& other) const noexcept
    {
        return !(*this == other);
    }
};

struct Point2d {
    double x = 0.0;
    double y = 0.0;

    constexpr bool operator==(const Point2d& other) const noexcept
    {
        return x == other.x && y == other.y;
    }

    constexpr bool operator!=(const Point2d& other) const noexcept
    {
        return !(*this == other);
    }
};

struct Rect2d {
    double xmin = 0.0;
    double ymin = 0.0;
    double xmax = 0.0;
    double ymax = 0.0;

    constexpr bool isValid() const noexcept
    {
        return xmin < xmax && ymin < ymax;
    }

    constexpr double width() const noexcept
    {
        return xmax - xmin;
    }

    constexpr double height() const noexcept
    {
        return ymax - ymin;
    }

    constexpr bool contains(const Point2d& p) const noexcept
    {
        return p.x >= xmin && p.x <= xmax && p.y >= ymin && p.y <= ymax;
    }
};
