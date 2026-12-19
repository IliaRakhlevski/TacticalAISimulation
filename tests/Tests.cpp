// Console tests: path finding, line of sight, and a batch of full games
// played without a window. Exit code 0 means every check passed.

#include <cstdio>
#include <cstdlib>
#include "Grid.h"
#include "PathFinder.h"
#include "World.h"

using namespace sim;

namespace
{
    int g_failures = 0;

    void Check(bool ok, const char* what)
    {
        std::printf("%s  %s\n", ok ? "[ OK ]" : "[FAIL]", what);
        if (!ok)
            ++g_failures;
    }

    void PathTests()
    {
        // Straight line along the top row: 3 steps of 10.
        auto p = PathFinder::Find({ 6, 0 }, { 9, 0 });
        Check(p && p->cost == 30 && p->cells.size() == 4, "straight path along row 0 costs 30");

        // Goal is a wall: no path.
        Check(!PathFinder::Find({ 0, 0 }, { 5, 0 }), "no path into a wall");

        // Blocked goal: no path.
        Check(!PathFinder::Find({ 6, 0 }, { 9, 0 }, { { 9, 0 } }), "no path into a blocked cell");

        // The start cell is never blocked.
        Check(PathFinder::Find({ 6, 0 }, { 7, 0 }, { { 6, 0 } }).has_value(), "start cell is ignored in the blocked list");

        // No corner cutting: the diagonal from (4,0) to (5,1) would touch the wall
        // at (5,0), so the path must go through (4,1).
        auto c = PathFinder::Find({ 4, 0 }, { 5, 1 });
        Check(c && c->cost == 20, "diagonal next to a wall is not taken (cost 20, not 14)");

        // Path from corner to corner exists and every step is between free neighbours.
        auto far = PathFinder::Find({ 0, 0 }, { 9, 9 });
        bool valid = far.has_value();
        if (far)
            for (size_t i = 1; i < far->cells.size(); ++i)
            {
                Cell a = far->cells[i - 1], b = far->cells[i];
                valid = valid && Grid::IsFree(b) && std::abs(a.col - b.col) <= 1 && std::abs(a.row - b.row) <= 1;
            }
        Check(valid, "corner to corner path is continuous and avoids walls");

        // Waypoints drop the start and keep only turns and the goal.
        auto w = PathFinder::Waypoints(*p);
        Check(w.size() == 1 && w[0] == Cell{ 9, 0 }, "straight path has a single waypoint");
    }

    void SightTests()
    {
        Check(Grid::LineOfSight(CellCenter({ 6, 0 }), CellCenter({ 9, 0 })), "clear line along row 0");
        Check(!Grid::LineOfSight(CellCenter({ 4, 0 }), CellCenter({ 6, 0 })), "wall at (5,0) blocks the view");
    }

    void GameTests()
    {
        const int games = 200;
        const int maxSteps = 25 * 60 * 10;   // ten minutes of simulated time
        int redWins = 0, blueWins = 0, unfinished = 0;
        long long totalSteps = 0;

        for (int g = 0; g < games; ++g)
        {
            World w(static_cast<std::uint32_t>(g + 1));
            w.Start();
            int steps = 0;
            while (w.GetPhase() == Phase::Running && steps < maxSteps)
            {
                w.Step();
                ++steps;
            }
            totalSteps += steps;
            switch (w.GetPhase())
            {
            case Phase::RedWon:  ++redWins; break;
            case Phase::BlueWon: ++blueWins; break;
            default:             ++unfinished; break;
            }
        }

        std::printf("       %d games: red %d, blue %d, unfinished %d, average %.0f steps (%.1f s)\n",
                    games, redWins, blueWins, unfinished,
                    static_cast<double>(totalSteps) / games,
                    static_cast<double>(totalSteps) / games * kFrameMs / 1000.0);
        Check(redWins + blueWins + unfinished == games, "every game was counted");
        Check(redWins > 0 && blueWins > 0, "both teams can win");
    }
}

int main()
{
    PathTests();
    SightTests();
    GameTests();
    std::printf(g_failures == 0 ? "\nAll checks passed\n" : "\n%d check(s) failed\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
