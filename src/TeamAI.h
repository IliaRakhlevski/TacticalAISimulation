#pragma once

#include <array>
#include "Constants.h"
#include "Geometry.h"
#include "Unit.h"

namespace sim
{
    class World;

    using Squad = std::array<Unit, kUnitsPerTeam>;

    // What a unit is doing from the team's point of view.
    enum class Stage
    {
        Attack,       // free to act: look for enemies, move on
        Shoot,        // turning to an enemy and firing
        ForceMoving   // carrying out a move order, ignoring everything else
    };

    // Per-unit memory shared by both team AIs.
    struct UnitMind
    {
        Stage stage = Stage::Attack;
        bool  aimPending = false;   // the unit has to turn to 'aimAt' before firing
        Vec2  aimAt;
        int   target = -1;          // index of the enemy this unit shot at last
    };

    // Closest visible living enemy. If 'avoidTargetsOf' is given, enemies already
    // targeted by other units of that squad are chosen only when nothing else is visible.
    int FindVisibleEnemy(const Unit& self, int selfIndex, const Squad& enemies,
                         const std::array<UnitMind, kUnitsPerTeam>* avoidTargetsOf);

    // Stop, turn to the enemy and fire as soon as the gun is loaded and aimed.
    void ShootStep(Unit& unit, UnitMind& mind);

    // Defenders: take positions at the crossings into the target region,
    // keep enough units at each crossing and shoot attackers on sight.
    class RedTeam
    {
    public:
        void Reset();
        void Deploy(World& world);       // order units to their positions
        bool InPosition() const { return inPosition_; }
        void Think(World& world);

    private:
        void Rebalance(World& world);

        std::array<UnitMind, kUnitsPerTeam> minds_{};
        bool deployed_ = false;
        bool inPosition_ = false;
        bool rebalancing_ = false;
    };

    // Attackers: spread over the crossings, dodge bullets and defenders,
    // change crossing after losses and push for the target.
    class BlueTeam
    {
    public:
        void Reset();
        void Think(World& world);

    private:
        enum class Phase { WaitForIdle, Planning, Attacking };

        void Plan(World& world);
        void Attack(World& world);
        void CountAttackers(World& world);
        bool TryFlee(World& world, int i);
        bool FindNextCrossing(World& world, int i, Cell& out) const;
        bool BulletThreat(const World& world, Vec2 point) const;

        struct BlueMind : UnitMind
        {
            int  stepsSinceHit = 0;
            int  flees = 0;
            int  nextRegroupHealth = kStartHealth / kRegroupHealthStep * kRegroupHealthStep;
            bool hiding = false;       // stepping aside from a defender that came too close
            bool atFightPosition = false;
        };

        std::array<BlueMind, kUnitsPerTeam> minds_{};
        Phase phase_ = Phase::WaitForIdle;
        bool recountAttackers_ = false;
    };
}
