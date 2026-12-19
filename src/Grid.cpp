#include "Grid.h"

#include <algorithm>
#include <cmath>

namespace sim
{
    namespace
    {
        // Region map, [row][column]. 1 = wall. The map is the one from the 2009 version.
        constexpr int kRegions[kGridSize][kGridSize] =
        {
            //  0   1   2   3   4   5   6   7   8   9    column
            {   2,  2,  3,  3,  4,  1,  7,  7,  8,  8 },  // row 0
            {   2,  2,  1,  1,  6,  6,  7,  7,  1,  9 },  // row 1
            {   1,  5,  5,  5,  1, 13,  1, 10,  1,  9 },  // row 2
            {  16, 16,  1, 15,  1, 13,  1, 11, 11, 12 },  // row 3
            {  16, 16,  1, 15, 14, 14,  1, 11, 11,  1 },  // row 4
            {  17,  1,  1, 15,  1,  1,  1,  1, 25, 25 },  // row 5
            {  17,  1, 19, 19, 19, 19, 19, 19, 25, 25 },  // row 6
            {  17,  1, 20,  1, 23,  1,  1, 24,  1, 26 },  // row 7
            {  17,  1, 20, 21, 22, 22,  1, 24,  1, 26 },  // row 8
            {  17, 18, 20,  1, 22, 22,  1, 24, 27, 26 },  // row 9
        };

        // Step used to walk along a line when checking visibility, in cells.
        constexpr float kSightStep = 0.05f;
    }

    bool Grid::InBounds(Cell c)
    {
        return c.col >= 0 && c.row >= 0 && c.col < kGridSize && c.row < kGridSize;
    }

    int Grid::RegionOf(Cell c)
    {
        return InBounds(c) ? kRegions[c.row][c.col] : kObstacle;
    }

    bool Grid::IsFree(Cell c)
    {
        return RegionOf(c) != kObstacle;
    }

    std::vector<Cell> Grid::CellsOfRegion(int region)
    {
        std::vector<Cell> cells;
        for (int row = 0; row < kGridSize; ++row)
            for (int col = 0; col < kGridSize; ++col)
                if (kRegions[row][col] == region)
                    cells.push_back({ col, row });
        return cells;
    }

    bool Grid::IsOpenPoint(Vec2 p)
    {
        if (p.x < 0.0f || p.y < 0.0f || p.x >= kGridSize || p.y >= kGridSize)
            return false;
        return IsFree(CellAt(p));
    }

    bool Grid::LineOfSight(Vec2 a, Vec2 b)
    {
        float length = Distance(a, b);
        int steps = std::max(1, static_cast<int>(std::ceil(length / kSightStep)));
        for (int i = 0; i <= steps; ++i)
        {
            float t = static_cast<float>(i) / steps;
            if (!IsOpenPoint(a + (b - a) * t))
                return false;
        }
        return true;
    }
}
