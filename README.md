# Tactical AI Simulation

*AI course project · 2009 · rewritten in modern C++ in 2026 with an AI coding assistant*

A Windows desktop simulation in C++17 with Win32 and GDI. Two AI teams of three units fight on a 2D map:
the **red** team defends a blinking target, the **blue** team tries to capture it.
Units find their way with A\*, see each other only in a straight line not blocked by walls, and shoot.

![The plan view: the red defenders hold the crossings into the target region (yellow lines), the blue attackers follow their A* paths (thin blue lines) towards the target; health bars on the right](docs/images/battle.png)

### Demo

A full game in one take (2.5 min): the defenders take their positions at the crossings, the attackers
spread out and push in; the plan view is turned on after 20 seconds. The attackers come in from
several sides, and the game ends when the last attacker is destroyed.

▶ **[Watch the demo video](docs/media/TacticalAISimulation-demo.mp4)**

## How the AI works

**The map.** A 10 × 10 grid. Walls are fixed; the free cells are grouped into numbered regions.
A *crossing* is a pair of neighbouring cells that belong to two different regions. The crossings into
the target's region are the ways in, and both teams plan around them.

**Path finding.** A\* on the grid with 8-way movement (cost 10 straight, 14 diagonal). A diagonal step is
allowed only when both side cells are free, so paths never cut the corner of a wall. The heuristic is the
octile distance, which never overestimates the real cost, so the path found is the shortest one.
The path is then reduced to the cells where the direction changes: the waypoints a unit drives to.

**Red team (defence).**
- Moves to the crossings into the target region, one unit per crossing.
- Keeps the balance: if attackers outnumber defenders at one crossing, a defender comes over from a
  crossing where defenders outnumber attackers.
- Shoots the closest visible attacker, preferring one that no other defender is already shooting at.

**Blue team (attack).**
- Spreads over the crossings, just outside the target region.
- Steps aside when a defender comes too close, when a bullet is heading its way, or after two hits in quick succession.
- After losing health (at 30, 20 and 10 points) or after five dodges, tries the second nearest crossing instead.
- Shoots visible defenders; otherwise pushes for the target.

The game ends when an attacker reaches the target (blue wins) or when all attackers are destroyed (red wins).
In 200 games played by the test program, red won 105 and blue 95.

## Tactics in detail

All distances are in cells (the field is 10 × 10 cells), all times in simulation steps:
one step is 40 ms, 25 steps per second. The numbers are in `Constants.h`, the decisions in `TeamAI.cpp`.

### Rules shared by both teams

- **Movement.** A unit drives from waypoint to waypoint. It starts at half speed, speeds up to
  0.105 cells per step (about 2.6 cells per second) and slows down again within 0.84 cells of a waypoint.
  It turns 2, 4, 8 or 12 degrees per step: faster when the angle left to turn is larger.
- **Sight.** A unit sees an enemy when the straight line between their centres does not pass through a wall.
  The line is checked every 0.05 cells. There is no other limit: no range, no field of view.
- **Shooting.** A unit that decides to shoot stops and turns towards the point where it saw the enemy.
  It fires when it faces that point within half a degree and has reloaded (20 steps since its last shot).
  Each unit has one bullet in the air at a time.
- **Bullets.** A bullet flies straight at 0.126 cells per step and disappears when it hits a wall or leaves the field.
  It hits a unit when it comes within 0.16 cells of its centre on both axes. Each hit takes 1 point of 39.

### Red team: defence

1. **Deploy.** At the start every defender goes to the inner cell of a crossing and faces outwards,
   one defender per crossing. With fewer than three crossings, the extra defenders double up, starting from the first one;
   with more than three, the rest stay unguarded at first.
   The attackers wait until all defenders are in place.
2. **Guard.** A defender does not move on its own. When it sees an attacker, it shoots. It chooses the closest
   visible attacker that no other defender has picked; if all visible attackers are taken, the closest one.
3. **Rebalance.** Every step the team counts its defenders at each crossing: a defender counts when it stands
   on the inner cell or next to it. The number of attackers per crossing comes from the blue team's own plan
   (described below): the simulation lets the defenders know where the attackers are heading.
   If a crossing has fewer defenders than attackers and another one has more defenders than attackers,
   one defender moves from the strong crossing to the weak one. Only one defender moves at a time;
   the next one can move when it arrives.

### Blue team: attack

1. **Approach.** Every attacker goes to the outer cell of a crossing, one per crossing, the same way the
   defenders were spread. Its path avoids the cells of the target region, so it goes around and does not
   walk through the defended area. On the way it already shoots at every defender it sees.
2. **Count.** Each attacker finds the crossing it can reach most cheaply (by A\* path cost). The number of
   attackers per crossing is what the red team uses to rebalance. The count is made when an attacker settles
   into a new fighting position: after a step aside or a change of crossing, and once all three have started shooting.
3. **Fight.** Every step each living attacker goes through this list and acts on the first rule that applies.
   An attacker that is stepping aside, changing crossing or turning to shoot first finishes that; only rule 1 can interrupt it.
   1. A defender is closer than 0.84 cells and the attacker is not already stepping away from one: **step aside.**
   2. An attacker that has just finished a step aside or a change of crossing **heads for the target.**
   3. Its health has dropped to 30, then 20, then 10, or it has stepped aside 5 times: **change crossing,**
      going to the second cheapest crossing (again around the target region).
   4. It was hit twice within 30 steps (1.2 seconds): **step aside.**
   5. A defender's bullet is coming at it: **step aside.** A bullet counts as coming when the attacker is
      in its line of sight and the bullet got at least 0.105 cells closer during the last step.
   6. It sees a defender: **shoot** the closest one.
   7. It has nothing to do: **head for the target.**
4. **Step aside.** The attacker moves into one of the 8 neighbouring cells. The cells are tried in a fixed order:
   down, down-right, down-left, right, left, up-right, up-left, up. A cell is skipped if it is a wall,
   if a bullet is coming at it, or if no path leads there without passing through a cell taken by a defender.
   When it gets there, it turns back to the direction it faced before, so it can shoot again quickly.

### One simulation step

1. The red team decides; if all defenders are in place, the blue team decides too.
2. Red bullets hit, then the defenders move.
3. If an attacker is within 0.32 cells of the centre of the target, blue wins. Otherwise blue bullets hit and the attackers move.
4. All bullets fly one step.
5. If no attacker is left, red wins.

### The plan view (key P)

- **Thick yellow lines** are the crossings into the target region: each joins the centre of a cell inside the
  region with the centre of its neighbour outside. They show the map, not a unit, so they stay on screen
  when the defender of a crossing is gone.
- **Thin lines** in the team colour are the routes: from a unit to the waypoint it drives to now, then through
  the rest of its waypoints.

## Architecture

![Overview: the UI thread and the simulation thread share the world under a mutex; the game logic does not depend on the window](docs/images/overview.png)

| File | Role |
|------|------|
| `Grid` | Map, regions, line of sight |
| `PathFinder` | A\* search and waypoints |
| `Unit` | Movement along a path, turning, health, weapon |
| `TeamAI` | Red and blue team decisions |
| `World` | Game state and rules; one call of `Step()` is one simulation step |
| `Renderer`, `GdiObjects` | GDI drawing with double buffering; RAII wrappers for GDI objects |
| `main.cpp` | Window, input, simulation thread |

- **Logic is separated from drawing.** `World` knows nothing about windows or GDI, so the same code runs in the
  window and in the console test program.
- **Two threads.** The simulation runs on a worker thread at a fixed step of 40 ms. The UI thread handles
  input and paints. The world is protected by a `std::mutex`: the UI thread copies it under the lock and draws
  the copy without holding the lock, so drawing never slows the simulation down. The worker thread is stopped
  and joined before the window is destroyed.
- **No flicker.** Each frame is drawn into an off-screen bitmap and copied to the window in one `BitBlt`.
- **DPI aware.** The picture is sharp on 125–200% display scaling.

## What changed from the 2009 version

The map, the game rules, the AI ideas and the behaviour parameters are mine, from 2009, and they are kept as they were.
In 2026 I reviewed the old code with an AI coding assistant (Claude Code), found the problems listed below,
and rewrote the code with it: I set the goals and the structure, checked every change, and tested the result.

The code was rewritten to fix real problems:

- **A race between threads.** The worker thread drew into the frame buffer while the UI thread was copying it
  to the screen, with only a plain `bool` flag between them. Now a mutex protects the state and only the UI thread draws.
- **Game logic read pixels from the screen buffer.** Line of sight and bullet collisions were checked with
  `GetPixel` against the wall colour. Now they use the map itself.
- **A\* could return a longer path than needed:** the heuristic overestimated diagonal moves and the search
  stopped as soon as the goal entered the open list. Now it uses the octile heuristic and stops when the goal is taken from the queue.
- **A memory leak:** waypoint nodes allocated with `new` were dropped without `delete` when a path was replaced.
  Now paths are plain `std::vector` values.
- **Coordinates mixed up:** after dodging, an attacker headed for a cell with row and column swapped; a pixel-to-cell
  conversion added the frame offset instead of subtracting it.
- **A hidden hit point:** an attacker lost an extra point of health every time it changed crossing (a trick to
  avoid repeating the decision). Now a threshold is used.
- **Global state:** all objects were globals linked with `extern`, and per-unit state was kept in `static` locals
  inside functions. Now the whole state lives in one `World` object, which is what makes the threading and the tests possible.
- **GDI handles** were created and deleted by hand in every frame. Now RAII wrappers release them and restore selections.
- **The old exe did not start** on current Windows: it was a Debug build that needs the Visual Studio 2008 debug runtime.

## Build and run

Visual Studio 2026 (v145 toolset), x64. Open `TacticalAISimulation.sln` and build. The Release build links the C++
runtime statically, so `TacticalAISimulation.exe` runs on any Windows 10/11 machine without extra files.

**Controls:** `Space` start · `R` new game (random target position) · `P` show/hide the plan (crossings and paths) · `Esc` exit.

**Tests:** the `Tests` project checks A\* (shortest cost, walls, blocked cells, no corner cutting) and line of sight,
then plays 200 full games without a window and checks that every game ends and that both teams can win.

## License

MIT, see [LICENSE](LICENSE).
