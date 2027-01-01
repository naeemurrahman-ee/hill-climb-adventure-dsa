# Hill Climb Adventure

An original 2D physics hill-climbing racing game written in C++17 with **SFML 2.6.2** and **Box2D 2.4.1**, built for Windows 11 with MinGW-w64 + CMake + VS Code.

Drive seven very different machines across six hand-tuned procedural worlds. Manage throttle, brake, pitch and fuel; collect coins, land flips, unlock new courses through a branching route map, buy upgrades and chase records. Everything you see and hear is generated from scratch for this project: the terrain and artwork are drawn procedurally at runtime, and the sound effects, music and app icon are synthesized by `tools/generate_assets.js`.

The game ships with its own hand-written data-structure and algorithm library (`include/DSA.h`), and those structures are genuinely used by the gameplay, UI, persistence and verification code (see [DSA usage map](#dsa-usage-map)).

> **Setting up a clean PC or sending the game to a friend?** Follow **[`SETUP_FOR_FRIEND.md`](SETUP_FOR_FRIEND.md)** for a click-by-click guide (installs MSYS2 + VS Code build/run tasks, or use the ready-to-play zip). Prebuilt packages are in `dist/` (generated locally, not tracked): `HillClimbAdventure-source.zip` (source, no build output) and `HillClimbAdventure-playable-win64.zip` (exe + DLLs + assets, no installs needed). In this repo, the ready-to-run Windows build is also available at [`docs/linkedin/extras/playable/HillClimbAdventure-playable-win64.zip`](docs/linkedin/extras/playable/HillClimbAdventure-playable-win64.zip).

> **Download the ready-to-play Windows build:** [`HillClimbAdventure-playable-win64.zip`](https://github.com/naeemurrahman-ee/hill-climb-adventure-dsa/releases/latest/download/HillClimbAdventure-playable-win64.zip) (16 MB) from the [latest release](https://github.com/naeemurrahman-ee/hill-climb-adventure-dsa/releases/latest). Unzip it and run `HillClimbAdventure.exe` — no installs needed.

---

## Features

- **Real rigid-body vehicle physics (Box2D 2.4)**: chassis, sprung wheels, suspension travel, tyre grip/friction, torque-driven acceleration, braking/reverse, wheelies and pitch control in the air, landings, collisions and a driver head sensor that triggers a wipeout when it touches the terrain.
- **Procedural terrain and worlds**: noise-based hill chains built per environment and stored as a Box2D chain shape, with finish flag, decorations, fuel cans and coin arcs. Six environments each have their own palette, background layers and effects.
- **7 vehicles**: Trail Jeep, Dust Rider (motocross bike), Monster Mutt (monster truck), Vortex GT (sports car), Old Faithful (tractor), Iron Tortoise (tank) and Thunder Hauler (racing truck). Each has distinct mass, torque, top speed, grip, wheel sizes, suspension, fuel tank, driver pose, artwork and upgrades.
- **6 environments**: Clover Hills (countryside), Sunscar Dunes (desert), Whisperwoods (forest), Frostpeak Pass (snow mountains), Cinder Ridge (volcano) and Luna Basin (moon, 0.44 G). Each has unique terrain, colours, parallax scenery and effects (snowfall, aurora, embers, falling ash, stars, planet, lava glow, day/dusk/night moods).
- **Progression and economy**: coins, distance rewards, flip bonuses, completion bonus, vehicle showroom, per-vehicle upsells (see below), branching environment unlock route graph, 7 achievements and a top-30 all-time leaderboard.
- **Complete UI flow**: main menu, garage/vehicle select, upgrade shop, courses map, records room, settings, gameplay HUD, pause menu, game-over / course-complete summary. Mouse-driven menus with hover/press states, keyboard shortcuts, toasts and confirmations.
- **Presentation**: 1280x720 virtual canvas with aspect-correct letterboxing in a resizable window, smooth camera follow with look-ahead, zoom and screen shake, animated driver (head bobbing, arm, body lean), rotating wheels and suspension, dust/smoke/spark/ember particles, coin and fuel bursts, floating score popups, parallax mountains/clouds/ridges and cross-fading music.
- **Audio**: synthesized 16-bit WAVs for engine loop (pitch/volume follows RPM and throttle), music (menu + race with crossfade), and effects for coin, fuel, crash, flip, land, jump, low fuel, click, purchase, upgrade, unlock, back and win. Falls back silently if no audio device is available (`--no-audio` or missing `openal32.dll`).
- **Robustness**: fixed 60 Hz physics timestep with accumulator, safe restart from pause and game over, persistent profile save, graceful behaviour if the profile file is missing/corrupt.
- **Verification tools built in**: `--selftest` (114 DSA checks) and `--capture <dir>` (scripted render/playthrough pass saving screenshots and a metrics report).

---

## System requirements

| Item | Requirement |
| --- | --- |
| Operating system | Windows 10 or 11, 64-bit (verified on Windows 11 Pro) |
| Processor | 64-bit x64 CPU (verified on Intel Core i5-8350U @ 1.70 GHz) |
| Memory | 4 GB RAM or more — the game itself uses about 86 MB at the main menu |
| Graphics | OpenGL-capable GPU with current drivers (verified on Intel UHD Graphics 620; no dedicated GPU needed) |
| Display | 1280×720 or larger; the game renders to a 1280×720 canvas and letterboxes into any resizable window (`F11` for fullscreen) |
| Audio | Any Windows audio output device; optional — audio can be disabled with `--no-audio` and the game still runs |
| Storage | About 35 MB for the playable build after unzipping (16 MB zip); about 90 MB for this repo including `docs/linkedin/`; allow a few hundred MB more for `build/` when compiling SFML and Box2D |
| Runtime | None for the playable build — the executable, DLLs and assets are bundled. No internet connection is needed to play |

Verified configuration: Windows 11 Pro 64-bit, Intel Core i5-8350U @ 1.70 GHz, Intel UHD Graphics 620, 1920×1080 display. On this machine `--selftest` reports 114 / 114 checks passed, `--capture` produces 43 PNGs, and the main menu uses about 86 MB of RAM. To compile the game yourself, see [Build requirements](#build-requirements) below.

## Build requirements

| Item | Notes |
| --- | --- |
| Windows 11 | 64-bit |
| MSYS2 MinGW-w64 toolchain | `gcc`/`g++` 13+ (C++17), `mingw32-make`, `cmake` on `PATH`. The verified setup uses `C:/msys64/mingw64/bin`. |
| CMake | 3.20 or newer |
| Git | Needed by CMake `FetchContent` to download SFML and Box2D on the first configure. In MSYS2 install `mingw-w64-x86_64-git` so `git` lands in `C:\msys64\mingw64\bin` on your PATH. `CMakeLists.txt` also searches `C:/msys64/mingw64/bin`, `C:/msys64/usr/bin` and `C:/Program Files/Git/cmd`, so an MSYS2 `git` package (`/usr/bin`) or Git for Windows works too. |
| Internet access (first configure only) | Downloads SFML 2.6.2 and Box2D v2.4.1 sources. They are then kept under `build/_deps/`. |
| VS Code + C/C++ extension | Optional; `.vscode/` contains ready tasks and debug configurations. |
| Node.js | Optional; only needed to regenerate audio/icon with `node tools/generate_assets.js`. All generated assets are already included in `assets/`. |

> Use a **MinGW Makefiles** build. Do not mix with a Visual Studio/MSVC build directory; SFML and Box2D are compiled from source with the same MinGW compiler as the game.
>
> VS Code debugging (`F5`) additionally needs `gdb.exe` in `C:/msys64/mingw64/bin` (`pacman -S mingw-w64-x86_64-gdb` in an MSYS2 terminal). Building and running do not require gdb.

---

## Build and Run

From the project root in PowerShell:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j 4
```

The first configure/build fetches and compiles SFML 2.6.2 (graphics, window, audio, system) and Box2D 2.4.1 as static libraries, so it takes several minutes. Later builds are incremental and quick.

Run the game:

```powershell
.\build\HillClimbAdventure.exe
```

The executable and its runtime files are placed directly in `build/`:

- `HillClimbAdventure.exe`
- `assets/` (copied automatically after each link: sounds, font, icon)
- `openal32.dll` (SFML's static audio needs it beside the exe)
- MinGW runtime DLLs (`libwinpthread-1.dll`, `libgcc_s_seh-1.dll`, `libstdc++-6.dll`), copied automatically after each link from the compiler's `bin` directory. The exe is linked with `-static-libgcc -static-libstdc++` but still imports `libwinpthread-1.dll`.

Because the post-build step copies every DLL the executable needs, `build\HillClimbAdventure.exe` runs even when `C:\msys64\mingw64\bin` is **not** on `PATH` — you can double-click it or copy the exe, the four DLLs and `assets/` to another folder/PC. (Verified with `PATH` reduced to `C:\Windows\System32;C:\Windows`.)

### Sharing / distribution zips

`dist/` (ignored by Git via `.gitignore`) holds two ready-to-send packages, both with a top-level `HillClimbAdventure/` folder inside the zip:

| Zip | Contents | For |
| --- | --- | --- |
| `HillClimbAdventure-source.zip` | `.vscode/`, `assets/`, `include/`, `src/`, `tools/`, `CMakeLists.txt`, `README.md`, `SETUP_FOR_FRIEND.md`, `.gitignore` — **no `build/` folder** | Sending the project to someone who will build it with VS Code. They follow `SETUP_FOR_FRIEND.md`. |
| `HillClimbAdventure-playable-win64.zip` | `HillClimbAdventure.exe`, `openal32.dll`, `libwinpthread-1.dll`, `libgcc_s_seh-1.dll`, `libstdc++-6.dll`, `assets/`, `README.md`, `HOW_TO_PLAY.txt` — no save files or screenshots | Sending a play-ready game to someone who wants **zero installs** (unzip → double-click the exe). |

Never put the local `build/` folder in a zip: its CMake cache and dependency build trees contain absolute paths from the machine that built it. To recreate the zips, build first (`cmake --build build -j 4`), then zip the items listed above.

To do a clean rebuild from scratch, delete `build/` and run configure again (this re-downloads and recompiles the dependencies).

### Command-line options

```
HillClimbAdventure.exe [--profile <dir>] [--capture <dir>] [--no-audio] [--no-vsync] [--selftest]
```

| Option | Effect |
| --- | --- |
| `--profile <dir>` | Use `<dir>/save/profile.sav` instead of `<exe dir>/save/profile.sav` for this run. Keeps tests isolated from your real profile. |
| `--capture <dir>` | Run the scripted verification pass (menus, purchases, autopilot runs, crash run, fuel-out run, reload check), save PNG screenshots and `capture_report.txt` into `<dir>`, then exit with code 0. Needs a real window/display. |
| `--no-audio` | Disable audio loading/playback. |
| `--no-vsync` | Disable vertical sync; the game then limits itself to 60 FPS. |
| `--selftest` | Run the DSA unit-test suite and exit (0 on success). |

### DSA self-test

```powershell
.\build\HillClimbAdventure.exe --selftest
```

Output: `DSA self-test: 114 / 114 checks passed`, exit code 0.

### Scripted verification capture

```powershell
Remove-Item -Recurse -Force build\capture, build\test_profile -ErrorAction SilentlyContinue
.\build\HillClimbAdventure.exe --capture build\capture --profile build\test_profile
Get-Content build\capture\capture_report.txt
```

Takes roughly 20–30 seconds, plays in its own window, and produces 43 PNGs plus a report covering: menu screens, garage (owned/locked), upgrade purchases, unlockable/locked/after-unlock course views, records (empty), settings, live gameplay, pause, game over summary, records after a run, a full-gas crash run, autopilot completion runs for every environment and every vehicle, a fuel-exhaustion run, a restart-from-pause regression check, and a persistence reload through a fresh `GameManager`. The profile directory it uses is throwaway (`build/test_profile`).

---

## Controls

| Action | Input |
| --- | --- |
| Accelerate | `D` or `Right Arrow`, or hold the on-screen **GAS** pedal (bottom-right) |
| Brake / reverse | `A` or `Left Arrow`, or hold the on-screen **BRAKE** pedal (bottom-left) |
| Pause / resume | `Esc` or `P` in a run (or click the pause button in the HUD) |
| Resume from pause menu | `Enter` / `Space`, `Esc` / `P`, or click **RESUME** |
| Restart run | `R` while paused or on the game-over screen, `Enter`/`Space` on game over, or the pause menu's **RESTART RUN** button |
| Fullscreen toggle | `F11` (also in Settings) |
| Start from main menu | `Enter` / `Space`, or click **PLAY** |
| Menus | Mouse click; `Esc` or the back arrow to leave a sub-screen |

In the air, braking rotates the vehicle backwards (nose up) and accelerating rotates it forwards (nose down), which is how you land flips and level out.

Tips: be gentle on steep downhills, release the gas in the air to bring the nose down, grab fuel cans before the tank empties (a fuel can restores 38% of the tank), and avoid landing on the driver's head — the head sensor touching terrain is a wipeout.

---

## Game Systems

### Vehicles

| Vehicle | Type | Price | Top speed* | Fuel tank | Character |
| --- | --- | ---: | ---: | ---: | --- |
| Trail Jeep | Jeep | Free (owned) | 88 km/h | 100 L | Balanced handling; the starting all-rounder |
| Dust Rider | Motocross bike | 650 | 101 km/h | 80 L | Light, best acceleration and the easiest flips |
| Monster Mutt | Monster truck | 1,600 | 77 km/h | 105 L | Huge wheels, long plush suspension, rides over bumps |
| Vortex GT | Sports car | 2,200 | 122 km/h | 85 L | Fastest top speed; low and stiff, best on smooth hills |
| Old Faithful | Tractor | 1,300 | 67 km/h | 110 L | Monster torque and grip, slow but steady |
| Iron Tortoise | Tank | 3,200 | 56 km/h | 130 L | Very heavy, very stable, nearly unstoppable |
| Thunder Hauler | Racing truck | 4,200 | 108 km/h | 100 L | Fast, long jumps and sure-footed landings |

\* Base top speed at upgrade level 0; engine upgrades raise it.

Each vehicle has its own drawn body style, colours, driver pose, wheel layout, mass, engine torque, grip, suspension settings and fuel burn, and is rendered in the garage, upgrade shop and race with its own artwork.

### Environments

| Environment | Theme | Length | Unlock cost | Unlock requires | Highlights |
| --- | --- | ---: | ---: | --- | --- |
| Clover Hills | Countryside | 1,100 m | Free | — | Sunny green hills, clouds, trees, flowers; the starting course |
| Sunscar Dunes | Desert | 1,300 m | 250 | Clover Hills | Sweeping dunes, mesas, blazing sky |
| Whisperwoods | Forest | 1,250 m | 350 | Clover Hills | Misty emerald forest, tall pines, denser foliage |
| Frostpeak Pass | Snow mountains | 1,350 m | 700 | Sunscar Dunes **or** Whisperwoods | Snowfields, snowfall, aurora, cold palette |
| Cinder Ridge | Volcano | 1,400 m | 1,200 | Frostpeak Pass | Dark volcanic rock, ember-filled sky, glowing lava hazards |
| Luna Basin | Moon | 1,500 m | 1,800 | Cinder Ridge | 0.44 G gravity, huge floaty jumps, craters, stars and a planet in the sky |

Unlock rules follow the branch graph shown on the Courses screen (`Clover Hills → Sunscar Dunes / Whisperwoods → Frostpeak Pass → Cinder Ridge → Luna Basin`). A course can be unlocked once at least one predecessor is unlocked and you can pay its coin cost. The Courses panel shows the shortest route from Clover Hills (computed with BFS on the graph) and the best distance/reward for each course.

Each environment defines terrain amplitude/frequency/roughness, gravity, fuel spacing, seed and a full palette used by the sky, sun, clouds, mountains, ground, dust, fog, UI accents and effects.

### Upgrades

Each vehicle has three permanent upgrade lines, each up to level 5:

| Upgrade | Effect per level |
| --- | --- |
| Engine | +16% torque and +5.5% top speed |
| Suspension | +6% stiffness, +12% damping and +5% suspension travel |
| Fuel System | +12% fuel tank capacity |

Cost for the next level = `round(vehicle base cost × (1 + 0.65 × current level)) + 20 × current level`. Base costs range from 120 (Trail Jeep) to 320 (Iron Tortoise). Upgrades are saved per vehicle and apply to every run with that vehicle. Setting any upgrade to level 5 earns the **Master Tuner** badge.

### Runs, scoring and rewards

- **Finish**: reach the flag before crashing or running dry → *Course Conquered!* with a +300 coin completion bonus.
- **Crash**: the driver's head sensor touches terrain → wipeout → run ends.
- **Out of fuel**: the engine dies; once the vehicle is stuck, the run ends.
- **Coins**: coin pickups are worth 10 coins each (floating `+N` popups batch nearby pickups).
- **Flips**: every full 360° of air rotation earns a flip bonus: 60 coins for the first flip and +20 extra for each additional flip in the same jump. A complete flip also unlocks **High Flyer**.
- **Distance bonus**: 2 coins per whole metre of distance.
- **Total rewards** = coins collected + flip bonuses + distance bonus + completion bonus. Rewards are added to your wallet and shown in the game-over summary along with distance, coins, flip bonuses, distance bonus, completion bonus and a **NEW BEST!** tag when applicable.
- **Leaderboard**: every finished run becomes an entry (distance, reward, course, vehicle, completed flag), ranked by distance (newest first on ties), kept to the top 30 and saved.
- **Achievements** (7): First 100 Metres, High Flyer, Coin Collector (earn 100 total coins), Globe Trotter (unlock 3 environments), Fleet Owner (own 3 vehicles), Master Tuner (take any upgrade to level 5), Course Master (complete any course).

### Saving

Progress is stored as plain text at `<profile dir or exe dir>/save/profile.sav` (by default `build/save/profile.sav`). It records the wallet, selected vehicle/environment, settings, owned vehicles, unlocked environments, upgrade levels, stats and leaderboard. Delete the `save` folder (or run with `--profile <other dir>`) to reset progress.

---

## DSA usage map

All structures and algorithms live in `include/DSA.h` (header-only templates plus non-template helpers), with tests in `src/DSA.cpp` and `include/SelfTest.h`. They are used by the game, not just demonstrated in tests:

| Structure / algorithm | Where it is used |
| --- | --- |
| **DynamicArray** | Terrain height profile and segment lookup data, particles, collectibles, leaderboard entries, vehicle/environment registries, achievements, BFS route output. Contiguous storage with growth, insert/erase, iteration, bounds checks. |
| **LinkedList** | Live HUD toast feed (`Game::toasts_`): O(1) push at back, pop at front when over the visible limit, `forEach` to expire/advance life, `removeIf` to drop dead toasts; a parallel view list is passed to the HUD renderer. |
| **Stack** | Menu navigation history (`nav_`): open a sub-screen pushes the previous screen, back pops it. Also `stuntHistory_`, a per-run stack of recent stunt labels used for the "Stunt streak xN" toast. |
| **Queue** | Gameplay event queue (`Game::gameEvents_`): the Box2D contact listener enqueues `Crash` events, pickup detection enqueues `CoinPickup`/`FuelPickup`, and the game loop drains them each fixed step. Circular buffer that grows by doubling. Also used internally by the Graph's BFS. |
| **PriorityQueue** | Timed event scheduler (`scheduler_`, binary min-heap ordered by due time): schedules delayed game-over summaries after crashes/finishes/fuel-out, repeating low-fuel warning ticks and contextual gameplay tips; due events are popped each fixed step. |
| **HashMap** | Vehicle and environment configs, owned vehicles, unlocked environments, upgrade levels (keyed per vehicle/type), player stats and achievement flags. Separate-chaining hash table with automatic rehash. |
| **SpatialHashGrid** | Broad-phase for collectibles: pickups are inserted into uniform grid cells at generation time and queried with an AABB around the vehicle each step to find nearby coins/fuel cans (the small grid is rebuilt per run and cleared). |
| **Graph** | Environment progression network. Used for prerequisite checks when unlocking (`hasEdge`), the Courses screen's BFS `shortestPath` route display, and validation in the self-tests. |
| **Linear search** (`linearFind`) | Courses screen locates the focused course in its route list to show how many legs it sits from Clover Hills. |
| **Binary search** (`lowerBoundIndex`) | `Terrain::segmentAt(x)` finds the terrain segment for a world x-coordinate in O(log n). |
| **Merge sort** (`mergeSort`) | Leaderboard ranking: stable bottom-up merge sort with an insertion-sort cutoff for small runs, by distance descending then timestamp descending. Used both on run finalization and after loading a save. |
| **Insertion sort** (`insertionSort`) | Achievements list on the Records screen: unlocked badges first, preserving definition order inside each group. |
| **Procedural noise / RNG** (`Rng`, `hash01`, value noise helpers in `Common.h` / `Terrain.cpp`) | Deterministic terrain generation per environment seed, decorations, clouds, collectible layout and particle variation. |

`--selftest` exercises every structure and algorithm above, including randomized comparisons of the spatial hash against brute force and merge-sort ordering checks.

---

## VS Code workflow

The `.vscode/` folder is ready to use:

- **`.vscode/tasks.json`**
  - `CMake: Configure (MinGW Debug)` — runs the configure command.
  - `CMake: Build (MinGW Debug)` — default build task (`Ctrl+Shift+B`), configures first, then `cmake --build build -j 4`, with a GCC problem matcher.
  - `Run: Hill Climb Adventure` — builds then launches the game.
  - `Run: DSA Self-Test` — builds then runs `--selftest`.
  - `Run: Scripted Capture Verification` — builds then runs the fresh-profile `--capture` pass and prints the report.
- **`.vscode/launch.json`** — gdb debug configurations for the game, the self-test and the capture pass (requires `C:/msys64/mingw64/bin/gdb.exe`).
- **`.vscode/c_cpp_properties.json`** — MinGW-w64 GCC x64, C++17, include paths for `include`, SFML and Box2D headers under `build/_deps`, `SFML_STATIC` define.
- **`.vscode/settings.json`** — file associations, compiler path, encoding and formatting preferences.

Command Palette → **Tasks: Run Task** is the quickest way to build/run without remembering commands. If your MSYS2 is installed elsewhere, adjust `compilerPath` / `miDebuggerPath` in `.vscode/` and make sure `gcc`, `g++`, `cmake` and `mingw32-make` are on your `PATH`.

---

## Verification summary

On the development machine (Windows 11, MSYS2 MinGW-w64, CMake 4.5, MinGW Makefiles, no warnings with `-Wall -Wextra -Wpedantic`):

- **Build**: `cmake --build build -j 4` succeeds with exit code 0 and no compiler warnings.
- **Portable runtime**: the post-build step copies `openal32.dll`, `libwinpthread-1.dll`, `libgcc_s_seh-1.dll` and `libstdc++-6.dll` beside the exe. With `PATH` reduced to `C:\Windows\System32;C:\Windows`, `--selftest` returns `114 / 114 checks passed` and `--capture` renders all 43 PNGs with exit code 0.
- **Clean source-zip build**: `dist/HillClimbAdventure-source.zip` was extracted into a fresh empty folder (no `build/`), then configured and built from scratch (downloading and compiling SFML + Box2D): configure exit 0, full build exit 0 in 268 s, 0 compiler warnings, all four DLLs and assets copied. The resulting exe passes `--selftest` (114/114) with `PATH` stripped to `C:\Windows\System32;C:\Windows`.
- **Playable zip**: `dist/HillClimbAdventure-playable-win64.zip` was extracted to a fresh folder and run there with the stripped `PATH`: `--selftest` → 114/114 and `--capture` → 43 PNGs, exit 0, empty stdout/stderr.
- **Self-test**: `HillClimbAdventure.exe --selftest` → `114 / 114 checks passed`.
- **Scripted capture** (`--capture`, fresh profile): exit code 0, empty stdout/stderr, 43 PNGs + report. Highlights:
  - Upgrade purchase and unlock bookkeeping update the wallet and unlock flags as expected.
  - Scripted full-throttle run crashes at 116.7 m, shows the game-over summary and records the run; leaderboard entries persist.
  - Autopilot completes Clover Hills in the Trail Jeep (1,100 m, 3,657 frames, 6,030 total rewards), completes Clover Hills in all seven vehicles, completes Countryside/Forest/Snow runs, and reaches partial distances in the harder environments (e.g. Desert 1,163 m, Moon 1,073 m, Volcano 880 m).
  - Fuel exhaustion while idling ends the run and shows the summary; restarting from the pause menu rebuilds the world cleanly (4 bodies before and after); reloading the profile through a fresh `GameManager` restores wallet, runs, unlocked environments, leaderboard and upgrade levels.
  - Screenshots were visually inspected for every menu, HUD, pause, game-over and environment/vehicle variant.
- **Real-window input test**: a PowerShell/Win32 harness launched the actual window and drove it with synthesized mouse clicks, held on-screen pedals and keyboard input while capturing client-area screenshots. Verified: clicking GARAGE → UPGRADES → COURSES → RECORDS → SETTINGS → back → PLAY; holding `D` from standstill (10 m, 36 km/h within 1.5 s); holding the on-screen GAS pedal (53 m, 69 km/h, 160 coins collected, fuel dropping); `Esc` opens the pause panel; clicking RESUME resumes; pause → RESTART RUN restarts at 2 m / 0 coins; pause → MAIN MENU returns to the menu; EXIT closes the process with code 0.

Notes and honest caveats:

- The built-in autopilot is a capture/verification helper, not a playing AI. It completes gentle and medium courses reliably but does not finish the steepest environments (Desert end, Volcano, Moon) on its own; those are tuned to be completed by hand with throttle/brake control.
- `build/live_test.ps1` and `build/live_shots/` are throwaway test helper/evidence inside the generated `build/` directory, not part of the game source (a clean rebuild removes them).
- `gdb` was not installed in the verified environment, so the F5 debug configurations were validated only as JSON and build prerequisites; installing `mingw-w64-x86_64-gdb` enables them.

---

## Benchmarks

`benchmarks/benchmark.cpp` is a standalone harness that includes the real `include/DSA.h` (no game or SFML code) and times the library's containers and algorithms on the same inputs. On the development machine (Intel Core i5-8350U, Windows 11, g++ 16.2.0 `-O3`, median of 3–7 trials):

| Experiment | Custom DSA | Baseline | Speed-up |
| --- | ---: | ---: | ---: |
| Merge Sort vs Insertion Sort, 50,000 run records | 5.62 ms | 731.71 ms | ≈ 130× |
| HashMap lookup, 1,000 lookups over 50,000 keys | 0.1845 ms | 135.60 ms (linear scan) | ≈ 735× |
| Binary search, 1,000 lookups over 100,000 terrain segments | 0.1221 ms | 21.79 ms (linear scan) | ≈ 178× |
| SpatialHashGrid, 2,000 box queries over 5,000 collectibles | 4.20 ms | 32.86 ms (brute force) | 7.8× |

Raw results are in `benchmarks/benchmark_results.csv` and `benchmarks/benchmark_console.txt`. These are micro-benchmarks of the data structures, not FPS measurements; absolute times will vary by machine. Rebuild and rerun from the repo root:

```powershell
g++ -std=c++17 -O3 -I include benchmarks\benchmark.cpp -o benchmarks\benchmark.exe
.\benchmarks\benchmark.exe benchmarks\benchmark_results.csv
```

## LinkedIn post kit & captures

`docs/linkedin/` contains a ready-to-post LinkedIn carousel built from this project:

- `ready_to_post/` — seven 1200×1200 slides (cover, game, data structures, architecture, benchmarks, testing proof, takeaways)
- `HillClimbAdventure_LinkedIn_Carousel.pdf` — the same seven pages as a square PDF carousel
- `POST_CAPTION.md` — copy-paste caption (long + short), alt text for every slide, posting steps
- `originals/` — all 43 screenshots, `capture_report.txt` and `selftest_output.txt` from the scripted verification runs
- `extras/` — benchmark chart/CSV/log, contact sheet, and a ready-to-run Windows build (`extras/playable/`)
- `_source/` — `slides.html`, `benchmark_chart.html`, `render.ps1` and `benchmark.cpp` to reproduce the slides and benchmark data

## Assets and originality

- All vehicle artwork, terrain, backgrounds, UI widgets, particles and icons are drawn procedurally in C++ at runtime (SFML shapes/vertices); there are no third-party sprite assets.
- `assets/sounds/*.wav` and `assets/images/icon.png` are original, synthesized from scratch by `tools/generate_assets.js` (Node.js, no dependencies). Run `node tools/generate_assets.js` to regenerate them.
- `assets/fonts/LilitaOne-Regular.ttf` is the Lilita One typeface by Juan Montoreano, licensed under the SIL Open Font License 1.1; the license text is included at `assets/fonts/OFL.txt`.
- No trademarks, names, sounds or artwork from existing hill-climb games or any other franchise are used.

## License

This project (code and original assets) is released under the [MIT License](LICENSE).

The bundled **Lilita One** font (`assets/fonts/LilitaOne-Regular.ttf`) is by Juan Montoreano and is licensed under the SIL Open Font License 1.1 — see [`assets/fonts/OFL.txt`](assets/fonts/OFL.txt). The benchmark chart and LinkedIn slides embed the same font; its license is also kept at `docs/linkedin/_source/LilitaOne-OFL.txt`.

---

## Project structure

```
.
├── CMakeLists.txt              # C++17, FetchContent SFML 2.6.2 + Box2D v2.4.1, static links, asset & DLL copy
├── README.md
├── SETUP_FOR_FRIEND.md         # step-by-step first-time setup on a clean PC (MSYS2 + VS Code, or just play)
├── LICENSE                     # MIT license (code and original assets)
├── .gitignore                  # build/, build_*/, dist/, *.log
├── .vscode/                    # tasks.json, launch.json, c_cpp_properties.json, settings.json
├── assets/
│   ├── fonts/                  # LilitaOne-Regular.ttf + OFL.txt
│   ├── images/icon.png
│   └── sounds/                 # synthesized music, engine loop, SFX
├── include/
│   ├── DSA.h                   # custom data structures & algorithms (header-only templates)
│   ├── SelfTest.h              # self-test entry declaration
│   ├── Common.h                # vectors/math helpers, RNG, noise, constants, shared types
│   ├── Game.h                  # game loop, state machine, input, capture script
│   ├── GameManager.h           # vehicles, environments, upgrades, graph, save/load, leaderboard
│   ├── Physics.h               # Box2D world wrapper, contact listener, fixture user data tags
│   ├── Vehicle.h               # sprung chassis + wheels, engine, fuel, crash sensor
│   ├── VehicleArt.h            # procedural vehicle/driver drawing
│   ├── Terrain.h               # procedural terrain, decorations, pickups data
│   ├── Background.h            # parallax sky/mountains/weather per environment
│   ├── Effects.h               # particles and floating popups
│   ├── AudioManager.h          # music crossfade, pooled SFX, engine loop
│   ├── Camera.h                # follow, zoom, look-ahead, shake
│   ├── GraphicsUtil.h          # rounded rects, gradients, shapes, text helpers
│   └── UI.h                    # immediate-mode UI + all screens and HUD drawing
├── src/                        # implementations (+ main.cpp, DSA.cpp self-tests)
├── tools/generate_assets.js    # original audio/icon generator
├── benchmarks/                 # standalone DSA micro-benchmark harness, results and console log
├── docs/linkedin/              # LinkedIn post kit: slides, PDF, caption, captures, extras, sources
├── dist/                       # generated share packages (source zip + playable win64 zip); not in source zip
└── build/                      # generated locally: CMake cache, dependencies, exe, runtime DLLs/assets, capture output
```

### Architecture in brief

- **`Game`** owns the window, the SFML render texture at the virtual 1280x720 canvas (scaled and letterboxed to the window), the fixed-step loop, the immediate-mode `UI` hot-region input, game state machine and the action handlers. Menus, gameplay, pause and summaries are all screens inside this loop.
- **`PhysicsWorld`** wraps Box2D; a `ContactListener` queues `Crash` events when the head sensor touches terrain. Fixture user data uses small `FixtureTag` structs (Ground/Chassis/Wheel/Head) to identify contacts safely.
- **`Vehicle`** builds the chassis body, two wheel bodies with wheel joints (spring/damper/travel from the vehicle config and suspension upgrades), applies engine torque, brakes, traction and air pitch control, tracks fuel and detects ground contact via ray casts for audio/particles.
- **`Terrain`** deterministically generates the height profile from the environment seed (sum of sine/noise octaves plus roughness), builds the Box2D chain, decorations and finish gate.
- **`GameManager`** is pure data/domain logic: construction of the 7 vehicles, 6 environments, progression graph and achievement definitions; economy (buy vehicle, unlock course, buy upgrade), run finalization, achievements, leaderboard sorting and profile save/load.
- **`Effects`, `Background`, `Camera`, `AudioManager`, `VehicleArt`, `GraphicsUtil`, `UI`** are rendering/presentation subsystems driven by game state each frame.

---

## Troubleshooting

| Problem | Fix |
| --- | --- |
| `cmake : command not found` / compiler not found | Add MSYS2 MinGW `bin` (e.g. `C:\msys64\mingw64\bin`) to `PATH` or run from an MSYS2 MinGW shell, then configure with `-G "MinGW Makefiles"`. |
| First configure fails: "git not found" / "Failed to clone" | Install `mingw-w64-x86_64-git` in MSYS2 MINGW64 (or add `C:\msys64\usr\bin` to PATH if you have MSYS2's plain `git`). CMake also searches `C:/msys64/mingw64/bin`, `C:/msys64/usr/bin` and `C:/Program Files/Git/cmd` automatically. See `SETUP_FOR_FRIEND.md`. |
| Exe on another PC reports missing `libwinpthread-1.dll` | Ship the exe together with `openal32.dll`, `libwinpthread-1.dll`, `libgcc_s_seh-1.dll`, `libstdc++-6.dll` and `assets/` (or just send `dist/HillClimbAdventure-playable-win64.zip`). A fresh build copies them automatically. |
| Configure/build errors about MSVC or Visual Studio generators | Delete `build/`, then run the exact configure command above with `-G "MinGW Makefiles"`. |
| First build appears slow | It is compiling SFML + Box2D from source; subsequent builds are incremental. |
| No sound | `openal32.dll` must be beside the exe (CMake copies it automatically). If no audio device exists, the game continues silently. Try `--no-audio` to confirm audio is the cause. |
| `F5` debug fails with "miDebuggerPath does not exist" | Install gdb: `pacman -S mingw-w64-x86_64-gdb` in MSYS2, or edit `.vscode/launch.json` to your gdb path. Use the tasks to run without debugging. |
| Window appears small/large or letterboxed | The game renders to a 1280x720 virtual canvas and letterboxes into any window size/ratio; resize the window or press `F11` for fullscreen. |
| Save/capture folder paths | Relative `--profile` / `--capture` paths resolve against the current working directory. The default save is `<exe dir>/save/profile.sav`. |
| Need a fresh profile | Delete `build/save/profile.sav` or launch with `--profile build/any_other_dir`. |
