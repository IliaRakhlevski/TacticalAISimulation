#include "World.h"

#include <array>
#include <cmath>
#include <random>
#include "Grid.h"

namespace sim
{
    namespace
    {
        // Target positions that give interesting games (chosen in the 2009 version).
        constexpr std::array<Cell, 6> kTargetCells =
        { { { 6, 1 }, { 5, 6 }, { 0, 0 }, { 4, 9 }, { 8, 3 }, { 3, 3 } } };

        // Both teams start in the same three corners; the defenders move out first.
        constexpr std::array<Cell, kUnitsPerTeam>  kStartCells    = { { { 9, 0 }, { 0, 9 }, { 9, 9 } } };
        constexpr std::array<float, kUnitsPerTeam> kStartHeadings = { 180.0f, 135.0f, 135.0f };

        Squad MakeSquad(Team team)
        {
            Squad squad;
            for (int i = 0; i < kUnitsPerTeam; ++i)
                squad[i] = Unit(team, kStartCells[i], kStartHeadings[i]);
            return squad;
        }
    }

    World::World(std::uint32_t seed)
    {
        Reset(seed);
    }

    void World::Reset(std::uint32_t seed)
    {
        std::mt19937 rng(seed);
        std::uniform_int_distribution<size_t> pick(0, kTargetCells.size() - 1);
        target = kTargetCells[pick(rng)];
        targetRegion = Grid::RegionOf(target);

        red = MakeSquad(Team::Red);
        blue = MakeSquad(Team::Blue);
        crossings.clear();
        redAI_.Reset();
        blueAI_.Reset();
        phase_ = Phase::WaitingForStart;
        frame_ = 0;
    }

    void World::Start()
    {
        if (phase_ != Phase::WaitingForStart)
            return;
        FindCrossings();
        redAI_.Deploy(*this);
        phase_ = Phase::Running;
    }

    void World::FindCrossings()
    {
        crossings.clear();
        auto cells = TargetRegionCells();
        for (auto it = cells.rbegin(); it != cells.rend(); ++it)
        {
            Cell inner = *it;
            const Cell neighbours[] = { { inner.col + 1, inner.row }, { inner.col, inner.row - 1 },
                                        { inner.col - 1, inner.row }, { inner.col, inner.row + 1 } };
            for (Cell outer : neighbours)
                if (Grid::IsFree(outer) && Grid::RegionOf(outer) != targetRegion)
                    crossings.push_back({ inner, outer });
        }
    }

    std::vector<Cell> World::TargetRegionCells() const
    {
        return Grid::CellsOfRegion(targetRegion);
    }

    std::vector<Cell> World::LivingCells(const Squad& squad) const
    {
        std::vector<Cell> cells;
        for (const Unit& u : squad)
            if (u.Alive())
                cells.push_back(u.CurrentCell());
        return cells;
    }

    void World::Step()
    {
        if (phase_ != Phase::Running)
            return;
        ++frame_;

        redAI_.Think(*this);
        if (redAI_.InPosition())
            blueAI_.Think(*this);

        ResolveHits(red, blue);
        for (Unit& u : red)
            u.Step();

        if (redAI_.InPosition())
        {
            if (TargetCaptured())
            {
                phase_ = Phase::BlueWon;
                return;
            }
            ResolveHits(blue, red);
            for (Unit& u : blue)
                u.Step();
        }

        for (Unit& u : red)
            u.StepBullet();
        for (Unit& u : blue)
            u.StepBullet();

        bool anyBlueAlive = false;
        for (const Unit& u : blue)
            anyBlueAlive = anyBlueAlive || u.Alive();
        if (!anyBlueAlive)
            phase_ = Phase::RedWon;
    }

    void World::ResolveHits(Squad& shooters, Squad& targets)
    {
        for (Unit& shooter : shooters)
        {
            Bullet& b = shooter.GetBullet();
            if (!b.flying)
                continue;
            for (Unit& t : targets)
            {
                if (!t.Alive())
                    continue;
                Vec2 d = b.pos - t.Position();
                if (std::fabs(d.x) < kUnitRadius && std::fabs(d.y) < kUnitRadius)
                {
                    b.flying = false;
                    t.TakeHit();
                    break;
                }
            }
        }
    }

    bool World::TargetCaptured() const
    {
        Vec2 centre = CellCenter(target);
        for (const Unit& u : blue)
            if (u.Alive() && Distance(u.Position(), centre) < kCaptureDistance)
                return true;
        return false;
    }
}
