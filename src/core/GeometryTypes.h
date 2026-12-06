#pragma once

#include <array>
#include <cstddef>
#include <vector>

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

using Polygon2d = std::vector<Point2d>;

struct Matrix3x3 {
    // Row-major 3x3 homogeneous transformation matrix for column vectors [x, y, 1]^T.
    std::array<double, 9> m{{
        1.0, 0.0, 0.0,
        0.0, 1.0, 0.0,
        0.0, 0.0, 1.0
    }};

    static constexpr Matrix3x3 identity() noexcept
    {
        return Matrix3x3{};
    }

    constexpr double at(int row, int col) const noexcept
    {
        return m[static_cast<std::size_t>(row * 3 + col)];
    }

    constexpr void set(int row, int col, double value) noexcept
    {
        m[static_cast<std::size_t>(row * 3 + col)] = value;
    }

    constexpr double operator()(int row, int col) const noexcept
    {
        return at(row, col);
    }

    constexpr double& operator()(int row, int col) noexcept
    {
        return m[static_cast<std::size_t>(row * 3 + col)];
    }
};
