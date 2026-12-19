#include "Unit.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include "Grid.h"
#include "PathFinder.h"

namespace sim
{
    Unit::Unit(Team team, Cell start, float heading)
        : team_(team),
          pos_(CellCenter(start)),
          heading_(heading),
          desiredHeading_(heading),
          endHeading_(heading),
          dest_(CellCenter(start))
    {
    }

    void Unit::MoveTo(Cell goal, float endHeading, std::vector<Cell> blocked)
    {
        goal_ = goal;
        endHeading_ = NormalizeAngle(endHeading);
        blocked_ = std::move(blocked);
        waypoints_.clear();
        motion_ = Motion::Planning;   // the path is computed on the next step
    }

    void Unit::Stop()
    {
        waypoints_.clear();
        dest_ = pos_;
        accel_ = kMinAccel;
        motion_ = Motion::Idle;
    }

    void Unit::TurnTo(float heading)
    {
        Stop();
        endHeading_ = desiredHeading_ = NormalizeAngle(heading);
    }

    bool Unit::IsFacing(float deg) const
    {
        return std::fabs(AngleDiff(heading_, deg)) <= kAimTolerance;
    }

    void Unit::Step()
    {
        ++reload_;
        if (!Alive())
            return;

        if (motion_ == Motion::Planning)
        {
            auto path = PathFinder::Find(CurrentCell(), goal_, blocked_);
            if (!path)
            {
                Stop();
            }
            else
            {
                auto points = PathFinder::Waypoints(*path);
                if (points.empty())
                    points.push_back(goal_);   // already in the goal cell: drive to its centre
                waypoints_.assign(points.begin(), points.end());
                motion_ = Motion::Moving;
                NextWaypoint();
            }
        }

        Turn();
        if (motion_ == Motion::Moving)
            Drive();
    }

    void Unit::NextWaypoint()
    {
        if (waypoints_.empty())
        {
            motion_ = Motion::Idle;
            desiredHeading_ = endHeading_;
            return;
        }
        dest_ = CellCenter(waypoints_.front());
        waypoints_.pop_front();
        desiredHeading_ = AngleTo(pos_, dest_);
    }

    // Turns towards the desired heading, faster when the difference is large.
    void Unit::Turn()
    {
        float diff = AngleDiff(heading_, desiredHeading_);
        float absDiff = std::fabs(diff);
        if (absDiff < kAngleSnap)
        {
            heading_ = desiredHeading_;
            return;
        }
        float rate = absDiff < 10.0f ? 2.0f : absDiff < 30.0f ? 4.0f : absDiff < 60.0f ? 8.0f : 12.0f;
        heading_ = NormalizeAngle(heading_ + (diff > 0.0f ? rate : -rate));
    }

    // Moves towards the current waypoint: speeds up on the way, slows down near it.
    void Unit::Drive()
    {
        float dist = Distance(pos_, dest_);
        if (dist < kArriveDistance)
        {
            accel_ = kMinAccel;
            NextWaypoint();
            return;
        }

        float step = std::min(kMaxSpeed * accel_, dist);
        pos_ = pos_ + (dest_ - pos_) * (step / dist);

        if (Distance(pos_, dest_) <= kBrakingDistance)
            accel_ = std::max(kMinAccel, accel_ - kAccelStep);
        else
            accel_ = std::min(1.0f, accel_ + kAccelStep);
    }

    bool Unit::CanFire() const
    {
        return Alive() && !bullet_.flying && reload_ > kReloadSteps;
    }

    void Unit::Fire()
    {
        bullet_.pos = pos_ + Direction(heading_) * kBarrelLength;
        bullet_.prev = bullet_.pos;
        bullet_.heading = heading_;
        bullet_.flying = true;
        reload_ = 0;
    }

    void Unit::StepBullet()
    {
        if (!bullet_.flying)
            return;
        if (!Grid::IsOpenPoint(bullet_.pos))
        {
            bullet_.flying = false;   // hit a wall or left the field
            return;
        }
        bullet_.prev = bullet_.pos;
        bullet_.pos = bullet_.pos + Direction(bullet_.heading) * kBulletSpeed;
    }

    void Unit::TakeHit()
    {
        if (health_ > 0)
            --health_;
        wasHit_ = true;
    }
}
