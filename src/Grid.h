#pragma once

#include <vector>
#include "Constants.h"
#include "Geometry.h"

namespace sim
{
    // The battlefield: a fixed 10 x 10 map divided into regions.
    // Region 1 is an obstacle (wall); every other number is an open region,
    // a group of free cells that the AI treats as one area. A crossing is a
    // pair of neighbouring cells that belong to two different regions.
    class Grid
    {
    public:
        static constexpr int kObstacle = 1;

        static bool InBounds(Cell c);
        static bool IsFree(Cell c);          // inside the field and not a wall
        static int  RegionOf(Cell c);        // region number; kObstacle for walls
        static std::vector<Cell> CellsOfRegion(int region);

        // True if the straight segment between two points does not cross a wall.
        static bool LineOfSight(Vec2 a, Vec2 b);

        // True if a point lies inside the field and not inside a wall.
        static bool IsOpenPoint(Vec2 p);
    };
}
