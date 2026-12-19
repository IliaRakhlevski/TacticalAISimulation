#pragma once

// Simulation constants.
// Distances are in cell units: the field is a 10 x 10 grid and one cell is 1.0 long.
// The original 2009 program worked in screen pixels with a cell of about 95 px;
// the values below are the same values converted to cells, so the behaviour
// does not depend on the window size any more.

namespace sim
{
    constexpr int   kGridSize        = 10;     // cells per side
    constexpr int   kUnitsPerTeam    = 3;
    constexpr int   kFrameMs         = 40;     // simulation step, 25 steps per second

    constexpr int   kStartHealth     = 39;     // hits a unit can take
    constexpr float kUnitRadius      = 0.16f;  // body radius, also the hit box half size
    constexpr float kBarrelLength    = 0.42f;  // from the centre to the end of the barrel

    constexpr float kMaxSpeed        = 0.105f; // cells per step at full acceleration
    constexpr float kMinAccel        = 0.5f;   // acceleration factor at start and near the goal
    constexpr float kAccelStep       = 0.05f;
    constexpr float kBrakingDistance = 0.84f;  // start slowing down this close to a waypoint
    constexpr float kArriveDistance  = 0.05f;  // a waypoint counts as reached

    constexpr float kAngleSnap       = 2.5f;   // degrees; closer than this the heading snaps
    constexpr float kAimTolerance    = 0.5f;   // degrees; a unit fires only when it faces the enemy

    constexpr float kBulletSpeed     = 0.126f; // cells per step
    constexpr int   kReloadSteps     = 20;     // steps between two shots of one unit

    constexpr float kFleeDistance    = 0.84f;  // an attacker this close to a defender steps aside
    constexpr float kCaptureDistance = 0.32f;  // an attacker this close to the target captures it
    constexpr float kBulletApproach  = 0.105f; // a bullet closing in faster than this is a threat
    constexpr int   kRapidHitSteps   = 30;     // two hits closer than this make an attacker flee
    constexpr int   kFleesBeforeRegroup = 5;   // after this many flees an attacker changes crossing
    constexpr int   kRegroupHealthStep  = 10;  // an attacker changes crossing at 30, 20 and 10 health
}
