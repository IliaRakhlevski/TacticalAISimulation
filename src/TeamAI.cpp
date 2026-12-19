#include "TeamAI.h"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include "Grid.h"
#include "PathFinder.h"
#include "World.h"

namespace sim
{
    namespace
    {
        bool AllIdle(const Squad& squad)
        {
            return std::all_of(squad.begin(), squad.end(),
                               [](const Unit& u) { return !u.Alive() || u.IsIdle(); });
        }

        // Cells within one step (8 neighbours or the same cell).
        bool Near(Cell a, Cell b)
        {
            return std::abs(a.col - b.col) <= 1 && std::abs(a.row - b.row) <= 1;
        }

        float FacingAcross(Cell from, Cell to)
        {
            return AngleTo(CellCenter(from), CellCenter(to));
        }
    }

    // ------------------------------------------------------------------ shared

    int FindVisibleEnemy(const Unit& self, int selfIndex, const Squad& enemies,
                         const std::array<UnitMind, kUnitsPerTeam>* avoidTargetsOf)
    {
        int best = -1, fallback = -1;
        float bestDist = 1e9f, fallbackDist = 1e9f;
        for (int e = 0; e < kUnitsPerTeam; ++e)
        {
            const Unit& enemy = enemies[e];
            if (!enemy.Alive() || !Grid::LineOfSight(self.Position(), enemy.Position()))
                continue;

            bool takenByOther = false;
            if (avoidTargetsOf)
                for (int k = 0; k < kUnitsPerTeam; ++k)
                    takenByOther = takenByOther || (k != selfIndex && (*avoidTargetsOf)[k].target == e);

            float d = Distance(self.Position(), enemy.Position());
            if (takenByOther)
            {
                if (d < fallbackDist) { fallbackDist = d; fallback = e; }
            }
            else if (d < bestDist)
            {
                bestDist = d;
                best = e;
            }
        }
        return best != -1 ? best : fallback;
    }

    void ShootStep(Unit& unit, UnitMind& mind)
    {
        if (mind.aimPending)
        {
            unit.TurnTo(AngleTo(unit.Position(), mind.aimAt));
            mind.aimPending = false;
        }
        if (unit.IsFacing(unit.EndHeading()) && unit.CanFire())
        {
            unit.Fire();
            mind.stage = Stage::Attack;
        }
    }

    // ----------------------------------------------------------------- red team

    void RedTeam::Reset()
    {
        minds_ = {};
        deployed_ = inPosition_ = rebalancing_ = false;
    }

    void RedTeam::Deploy(World& world)
    {
        const auto& cr = world.crossings;
        if (cr.empty())
            return;
        // One unit per crossing; with fewer crossings than units, the extra
        // units double up starting from the first crossing.
        for (int i = 0; i < kUnitsPerTeam; ++i)
        {
            const Crossing& c = cr[i % cr.size()];
            world.red[i].MoveTo(c.inner, FacingAcross(c.inner, c.outer));
        }
        deployed_ = true;
    }

    void RedTeam::Think(World& world)
    {
        if (!deployed_)
            return;
        if (!inPosition_)
        {
            if (!AllIdle(world.red))
                return;
            inPosition_ = true;
            for (auto& m : minds_)
                m.stage = Stage::Attack;
        }

        Rebalance(world);

        for (int i = 0; i < kUnitsPerTeam; ++i)
        {
            Unit& unit = world.red[i];
            UnitMind& mind = minds_[i];
            if (!unit.Alive())
                continue;

            if (mind.stage == Stage::ForceMoving && unit.IsIdle())
            {
                mind.stage = Stage::Attack;
                rebalancing_ = false;
            }

            if (mind.stage == Stage::Attack)
            {
                int enemy = FindVisibleEnemy(unit, i, world.blue, &minds_);
                if (enemy != -1)
                {
                    unit.Stop();
                    mind.stage = Stage::Shoot;
                    mind.aimPending = true;
                    mind.aimAt = world.blue[enemy].Position();
                    mind.target = enemy;
                }
            }
            else if (mind.stage == Stage::Shoot)
            {
                ShootStep(unit, mind);
            }
        }
    }

    // If attackers outnumber defenders at one crossing, move a defender there
    // from a crossing where defenders outnumber attackers. One move at a time.
    void RedTeam::Rebalance(World& world)
    {
        if (rebalancing_)
            return;

        for (Crossing& c : world.crossings)
        {
            c.defenders = 0;
            for (const Unit& u : world.red)
                if (u.Alive() && Near(u.CurrentCell(), c.inner))
                    ++c.defenders;
        }

        for (const Crossing& weak : world.crossings)
        {
            if (weak.defenders >= weak.attackers)
                continue;
            for (const Crossing& strong : world.crossings)
            {
                if (strong.defenders <= strong.attackers)
                    continue;
                for (int k = 0; k < kUnitsPerTeam; ++k)
                {
                    Unit& u = world.red[k];
                    if (!u.Alive() || !Near(u.CurrentCell(), strong.inner) || Near(u.CurrentCell(), weak.inner))
                        continue;
                    u.MoveTo(weak.inner, FacingAcross(weak.inner, weak.outer));
                    minds_[k].stage = Stage::ForceMoving;
                    rebalancing_ = true;
                    return;
                }
            }
        }
    }

    // ---------------------------------------------------------------- blue team

    void BlueTeam::Reset()
    {
        minds_ = {};
        phase_ = Phase::WaitForIdle;
        recountAttackers_ = false;
    }

    void BlueTeam::Think(World& world)
    {
        switch (phase_)
        {
        case Phase::WaitForIdle:
            if (AllIdle(world.blue))
                phase_ = Phase::Planning;
            break;
        case Phase::Planning:
            if (AllIdle(world.blue))
                Plan(world);
            break;
        case Phase::Attacking:
            if (recountAttackers_)
            {
                CountAttackers(world);
                recountAttackers_ = false;
            }
            Attack(world);
            break;
        }
    }

    // Spread the attackers over the crossings, just outside the target region.
    void BlueTeam::Plan(World& world)
    {
        const auto& cr = world.crossings;
        if (cr.empty())
            return;
        auto region = world.TargetRegionCells();
        for (int i = 0; i < kUnitsPerTeam; ++i)
        {
            const Crossing& c = cr[i % cr.size()];
            world.blue[i].MoveTo(c.outer, FacingAcross(c.outer, c.inner), region);
        }
        phase_ = Phase::Attacking;
    }

    // For every crossing, count the attackers for which it is the nearest one.
    void BlueTeam::CountAttackers(World& world)
    {
        for (Crossing& c : world.crossings)
            c.attackers = 0;
        auto region = world.TargetRegionCells();
        for (const Unit& u : world.blue)
        {
            if (!u.Alive())
                continue;
            int best = -1, bestCost = INT_MAX;
            for (size_t j = 0; j < world.crossings.size(); ++j)
            {
                auto path = PathFinder::Find(u.CurrentCell(), world.crossings[j].outer, region);
                if (path && path->cost < bestCost)
                {
                    bestCost = path->cost;
                    best = static_cast<int>(j);
                }
            }
            if (best != -1)
                ++world.crossings[best].attackers;
        }
    }

    // A bullet that can see the point and got noticeably closer during the last step.
    bool BlueTeam::BulletThreat(const World& world, Vec2 point) const
    {
        for (const Unit& r : world.red)
        {
            const Bullet& b = r.GetBullet();
            if (b.flying && Grid::LineOfSight(point, b.pos) &&
                Distance(point, b.prev) - Distance(point, b.pos) >= kBulletApproach)
                return true;
        }
        return false;
    }

    // Step into a neighbouring cell that no bullet is heading for,
    // without passing through cells taken by defenders.
    bool BlueTeam::TryFlee(World& world, int i)
    {
        Unit& unit = world.blue[i];
        auto blocked = world.LivingCells(world.red);
        Cell here = unit.CurrentCell();
        const int order[8][2] = { { 0, 1 }, { 1, 1 }, { -1, 1 }, { 1, 0 }, { -1, 0 }, { 1, -1 }, { -1, -1 }, { 0, -1 } };
        for (auto& d : order)
        {
            Cell c{ here.col + d[0], here.row + d[1] };
            if (!Grid::IsFree(c) || BulletThreat(world, CellCenter(c)))
                continue;
            if (!PathFinder::Find(here, c, blocked))
                continue;
            unit.MoveTo(c, unit.Heading(), blocked);
            minds_[i].stage = Stage::ForceMoving;
            ++minds_[i].flees;
            return true;
        }
        return false;
    }

    // The second nearest crossing: used to try another way in after losses.
    bool BlueTeam::FindNextCrossing(World& world, int i, Cell& out) const
    {
        auto region = world.TargetRegionCells();
        std::vector<std::pair<int, Cell>> costs;
        for (const Crossing& c : world.crossings)
            if (auto path = PathFinder::Find(world.blue[i].CurrentCell(), c.outer, region))
                costs.push_back({ path->cost, c.outer });
        if (costs.empty())
            return false;

        int minCost = INT_MAX;
        for (auto& [cost, cell] : costs)
            minCost = std::min(minCost, cost);
        int second = INT_MAX;
        for (auto& [cost, cell] : costs)
            if (cost > minCost && cost < second)
            {
                second = cost;
                out = cell;
            }
        return second != INT_MAX;
    }

    void BlueTeam::Attack(World& world)
    {
        for (int i = 0; i < kUnitsPerTeam; ++i)
        {
            Unit& unit = world.blue[i];
            BlueMind& mind = minds_[i];
            if (!unit.Alive())
                continue;
            ++mind.stepsSinceHit;

            // A defender came too close: step aside first, whatever else is going on.
            if (!mind.hiding)
                for (const Unit& r : world.red)
                    if (r.Alive() && Distance(r.Position(), unit.Position()) < kFleeDistance && TryFlee(world, i))
                    {
                        mind.hiding = true;
                        break;
                    }

            if (mind.stage == Stage::ForceMoving)
            {
                if (unit.IsIdle())
                {
                    // The move is done: head for the target.
                    mind.stage = Stage::Attack;
                    unit.MoveTo(world.target, unit.Heading());
                    mind.hiding = false;
                    if (!mind.atFightPosition)
                    {
                        mind.atFightPosition = true;
                        recountAttackers_ = true;
                    }
                }
                continue;
            }

            if (mind.stage == Stage::Shoot)
            {
                ShootStep(unit, mind);
                continue;
            }

            // Stage::Attack
            bool lostHealth = unit.Health() <= mind.nextRegroupHealth;
            if (lostHealth || mind.flees >= kFleesBeforeRegroup)
            {
                Cell next;
                if (FindNextCrossing(world, i, next))
                {
                    unit.MoveTo(next, unit.Heading(), world.TargetRegionCells());
                    mind.stage = Stage::ForceMoving;
                    mind.atFightPosition = false;
                    if (lostHealth)
                        mind.nextRegroupHealth -= kRegroupHealthStep;
                    if (mind.flees >= kFleesBeforeRegroup)
                        mind.flees = 0;
                    continue;
                }
            }

            if (unit.WasHit())
            {
                unit.ClearHit();
                bool rapid = mind.stepsSinceHit < kRapidHitSteps;
                mind.stepsSinceHit = 0;
                if (rapid && TryFlee(world, i))
                    continue;
            }

            if (BulletThreat(world, unit.Position()) && TryFlee(world, i))
                continue;

            int enemy = FindVisibleEnemy(unit, i, world.red, nullptr);
            if (enemy != -1)
            {
                unit.Stop();
                mind.stage = Stage::Shoot;
                mind.aimPending = true;
                mind.aimAt = world.red[enemy].Position();
                mind.target = enemy;
                if (!mind.atFightPosition)
                {
                    mind.atFightPosition = true;
                    bool all = std::all_of(minds_.begin(), minds_.end(),
                                           [](const BlueMind& m) { return m.atFightPosition; });
                    if (all)
                        recountAttackers_ = true;
                }
                continue;
            }

            if (unit.IsIdle())
                unit.MoveTo(world.target, unit.Heading());
        }
    }
}
