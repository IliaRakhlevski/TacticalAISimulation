#include "PathFinder.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdlib>
#include <queue>
#include "Constants.h"
#include "Grid.h"

namespace sim
{
    namespace
    {
        constexpr int kStraightCost = 10;
        constexpr int kDiagonalCost = 14;
        constexpr int kCellCount = kGridSize * kGridSize;

        int Index(Cell c) { return c.row * kGridSize + c.col; }

        int Heuristic(Cell a, Cell b)
        {
            int dx = std::abs(a.col - b.col);
            int dy = std::abs(a.row - b.row);
            return kStraightCost * (dx + dy) + (kDiagonalCost - 2 * kStraightCost) * std::min(dx, dy);
        }

        struct OpenEntry
        {
            int f;
            int g;
            Cell cell;
            bool operator>(const OpenEntry& other) const { return f > other.f; }
        };

        struct Step { int dc; int dr; };
        constexpr std::array<Step, 8> kSteps =
        { { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } } };
    }

    std::optional<Path> PathFinder::Find(Cell start, Cell goal, const std::vector<Cell>& blocked)
    {
        std::array<bool, kCellCount> passable{};
        for (int row = 0; row < kGridSize; ++row)
            for (int col = 0; col < kGridSize; ++col)
                passable[Index({ col, row })] = Grid::IsFree({ col, row });
        for (Cell c : blocked)
            if (Grid::InBounds(c))
                passable[Index(c)] = false;

        if (!Grid::InBounds(start) || !Grid::InBounds(goal) || !passable[Index(goal)])
            return std::nullopt;
        passable[Index(start)] = true;

        std::array<int, kCellCount> g;
        g.fill(INT_MAX);
        std::array<int, kCellCount> parent;
        parent.fill(-1);
        std::array<bool, kCellCount> closed{};

        std::priority_queue<OpenEntry, std::vector<OpenEntry>, std::greater<OpenEntry>> open;
        g[Index(start)] = 0;
        open.push({ Heuristic(start, goal), 0, start });

        while (!open.empty())
        {
            OpenEntry current = open.top();
            open.pop();
            int ci = Index(current.cell);
            if (closed[ci] || current.g != g[ci])
                continue;  // an outdated entry: this cell was reached cheaper later
            closed[ci] = true;

            if (current.cell == goal)
            {
                Path path;
                path.cost = current.g;
                for (int i = ci; i != -1; i = parent[i])
                    path.cells.push_back({ i % kGridSize, i / kGridSize });
                std::reverse(path.cells.begin(), path.cells.end());
                return path;
            }

            for (Step s : kSteps)
            {
                Cell next{ current.cell.col + s.dc, current.cell.row + s.dr };
                if (!Grid::InBounds(next) || !passable[Index(next)])
                    continue;
                bool diagonal = s.dc != 0 && s.dr != 0;
                if (diagonal && (!Grid::IsFree({ current.cell.col + s.dc, current.cell.row }) ||
                                 !Grid::IsFree({ current.cell.col, current.cell.row + s.dr })))
                    continue;  // would cut the corner of a wall

                int ni = Index(next);
                int newG = current.g + (diagonal ? kDiagonalCost : kStraightCost);
                if (newG < g[ni])
                {
                    g[ni] = newG;
                    parent[ni] = ci;
                    open.push({ newG + Heuristic(next, goal), newG, next });
                }
            }
        }
        return std::nullopt;
    }

    std::vector<Cell> PathFinder::Waypoints(const Path& path)
    {
        std::vector<Cell> points;
        const auto& c = path.cells;
        for (size_t i = 1; i < c.size(); ++i)
        {
            bool last = (i + 1 == c.size());
            if (last)
            {
                points.push_back(c[i]);
                break;
            }
            int dc1 = c[i].col - c[i - 1].col, dr1 = c[i].row - c[i - 1].row;
            int dc2 = c[i + 1].col - c[i].col, dr2 = c[i + 1].row - c[i].row;
            if (dc1 != dc2 || dr1 != dr2)
                points.push_back(c[i]);
        }
        return points;
    }
}
