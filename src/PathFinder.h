#pragma once

#include <optional>
#include <vector>
#include "Geometry.h"

namespace sim
{
    struct Path
    {
        std::vector<Cell> cells;  // from the start cell to the goal cell, both included
        int cost = 0;             // 10 per straight step, 14 per diagonal step
    };

    // A* search on the grid with 8-way movement.
    // A diagonal step is allowed only when both side cells are free, so a path
    // never cuts the corner of a wall. The heuristic is the octile distance,
    // which never overestimates the real cost, so the path found is the shortest.
    class PathFinder
    {
    public:
        // 'blocked' are free cells the path must avoid (for example cells taken
        // by enemies). The start cell is never treated as blocked.
        static std::optional<Path> Find(Cell start, Cell goal,
                                        const std::vector<Cell>& blocked = {});

        // Keeps only the cells where the direction changes and the goal,
        // and drops the start cell: the list of points a unit drives to.
        static std::vector<Cell> Waypoints(const Path& path);
    };
}
