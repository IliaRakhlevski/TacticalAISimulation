# Tactical AI Simulation

*AI course project · 2009 · rewritten in modern C++ in 2026 with an AI coding assistant*

A Windows desktop simulation in C++17 with Win32 and GDI. Two AI teams of three units fight on a 2D map:
the **red** team defends a blinking target, the **blue** team tries to capture it.
Units find their way with A\*, see each other only in a straight line not blocked by walls, and shoot.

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

## Architecture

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
