#pragma once

#include <cstdint>
#include <vector>
#include "Constants.h"
#include "Geometry.h"
#include "TeamAI.h"
#include "Unit.h"

namespace sim
{
    // A crossing into the target region: 'inner' is inside the region,
    // 'outer' is the neighbouring cell of another region.
    struct Crossing
    {
        Cell inner;
        Cell outer;
        int  defenders = 0;   // red units next to 'inner'
        int  attackers = 0;   // blue units heading for this crossing
    };

    enum class Phase { WaitingForStart, Running, BlueWon, RedWon };

    // The whole simulation state. Pure logic: no window, no drawing, no threads,
    // so it can be stepped from any thread and copied for rendering.
    class World
    {
    public:
        explicit World(std::uint32_t seed);

        void Reset(std::uint32_t seed);   // new game with a random target position
        void Start();                     // defenders move out, the game begins
        void Step();                      // one simulation step (kFrameMs)

        Phase         GetPhase() const { return phase_; }
        std::uint64_t Frame() const    { return frame_; }

        Squad red;
        Squad blue;
        Cell  target;
        int   targetRegion = 0;
        std::vector<Crossing> crossings;

        std::vector<Cell> TargetRegionCells() const;
        std::vector<Cell> LivingCells(const Squad& squad) const;

    private:
        void FindCrossings();
        void ResolveHits(Squad& shooters, Squad& targets);
        bool TargetCaptured() const;

        RedTeam  redAI_;
        BlueTeam blueAI_;
        Phase    phase_ = Phase::WaitingForStart;
        std::uint64_t frame_ = 0;
    };
}
