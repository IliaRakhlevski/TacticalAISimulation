#pragma once

#include <cmath>

// Basic 2D types. Screen convention: x grows to the right, y grows down,
// so an angle of 90 degrees points down and angles grow clockwise.

namespace sim
{
    constexpr float kPi = 3.14159265358979f;

    struct Vec2
    {
        float x = 0.0f;
        float y = 0.0f;
    };

    inline Vec2  operator+(Vec2 a, Vec2 b)   { return { a.x + b.x, a.y + b.y }; }
    inline Vec2  operator-(Vec2 a, Vec2 b)   { return { a.x - b.x, a.y - b.y }; }
    inline Vec2  operator*(Vec2 a, float k)  { return { a.x * k, a.y * k }; }
    inline float Length(Vec2 v)              { return std::sqrt(v.x * v.x + v.y * v.y); }
    inline float Distance(Vec2 a, Vec2 b)    { return Length(a - b); }

    // A grid cell: column and row.
    struct Cell
    {
        int col = 0;
        int row = 0;
    };

    inline bool operator==(Cell a, Cell b) { return a.col == b.col && a.row == b.row; }
    inline bool operator!=(Cell a, Cell b) { return !(a == b); }

    // Centre of a cell in cell units.
    inline Vec2 CellCenter(Cell c) { return { c.col + 0.5f, c.row + 0.5f }; }

    // Cell that contains a point.
    inline Cell CellAt(Vec2 p)
    {
        return { static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)) };
    }

    // Angle from 'from' to 'to' in degrees, in the range [0, 360).
    inline float AngleTo(Vec2 from, Vec2 to)
    {
        float deg = std::atan2(to.y - from.y, to.x - from.x) * 180.0f / kPi;
        return deg < 0.0f ? deg + 360.0f : deg;
    }

    // Angle brought into the range [0, 360).
    inline float NormalizeAngle(float deg)
    {
        deg = std::fmod(deg, 360.0f);
        return deg < 0.0f ? deg + 360.0f : deg;
    }

    // Signed shortest turn from 'from' to 'to', in the range (-180, 180].
    inline float AngleDiff(float from, float to)
    {
        float d = NormalizeAngle(to - from);
        return d > 180.0f ? d - 360.0f : d;
    }

    // Unit vector for an angle in degrees.
    inline Vec2 Direction(float deg)
    {
        float rad = deg * kPi / 180.0f;
        return { std::cos(rad), std::sin(rad) };
    }
}
