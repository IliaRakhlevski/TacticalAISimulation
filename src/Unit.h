#pragma once

#include <deque>
#include <vector>
#include "Constants.h"
#include "Geometry.h"

namespace sim
{
    enum class Team { Red, Blue };

    struct Bullet
    {
        Vec2  pos;
        Vec2  prev;            // position one step ago, used to tell if it is approaching
        float heading = 0.0f;
        bool  flying = false;
    };

    // One fighter: movement along a path, turning, health and a weapon.
    // Decisions (where to go, whom to shoot) are made by the team AI.
    class Unit
    {
    public:
        Unit() = default;
        Unit(Team team, Cell start, float heading);

        // Movement orders. 'endHeading' is the direction to face after arriving;
        // 'blocked' are cells the path must avoid.
        void MoveTo(Cell goal, float endHeading, std::vector<Cell> blocked = {});
        void Stop();                   // stop where it is, keep the heading
        void TurnTo(float heading);    // stop and turn to a direction

        // Advances movement, turning and reloading by one simulation step.
        void Step();

        bool CanFire() const;
        void Fire();
        void StepBullet();
        void TakeHit();

        bool  IsIdle() const           { return motion_ == Motion::Idle; }
        bool  IsFacing(float deg) const;
        Cell  CurrentCell() const      { return CellAt(pos_); }
        Vec2  Position() const         { return pos_; }
        float Heading() const          { return heading_; }
        float EndHeading() const       { return endHeading_; }
        Team  GetTeam() const          { return team_; }
        bool  Alive() const            { return health_ > 0; }
        int   Health() const           { return health_; }
        Bullet&       GetBullet()      { return bullet_; }
        const Bullet& GetBullet() const { return bullet_; }
        bool  IsMoving() const         { return motion_ == Motion::Moving; }
        Vec2  Destination() const      { return dest_; }   // the point it drives to now
        const std::deque<Cell>& Waypoints() const { return waypoints_; }   // the points after it

        // Set when a bullet hits the unit; the team AI reads and clears it.
        bool  WasHit() const           { return wasHit_; }
        void  ClearHit()               { wasHit_ = false; }

    private:
        enum class Motion { Idle, Planning, Moving };

        void NextWaypoint();
        void Turn();
        void Drive();

        Team   team_ = Team::Red;
        Vec2   pos_;
        float  heading_ = 0.0f;        // where the unit faces now
        float  desiredHeading_ = 0.0f; // where it is turning to
        float  endHeading_ = 0.0f;     // where it should face after the move
        float  accel_ = kMinAccel;
        int    health_ = kStartHealth;
        int    reload_ = 0;
        bool   wasHit_ = false;
        Bullet bullet_;

        Motion motion_ = Motion::Idle;
        Cell   goal_;
        std::vector<Cell> blocked_;
        std::deque<Cell>  waypoints_;
        Vec2   dest_;                  // the waypoint the unit drives to now
    };
}
