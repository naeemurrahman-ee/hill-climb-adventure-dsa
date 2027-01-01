# Hill Climb Adventure — LinkedIn Post Kit

Everything here was built from your **Hill Climb Adventure (EE-203 DSA Lab Project)** source and its shipped playable build.
Post the slides in order; the caption is ready to copy-paste.

## Folder map

| Path | What it is |
|---|---|
| `ready_to_post/01_cover.png … 07_takeaways.png` | **Use these.** Seven 1200×1200 (1:1) slides made for the LinkedIn feed — cover, gameplay, data structures, architecture, benchmarks, testing proof and takeaways. Square format shows uncropped on both desktop and mobile. |
| `HillClimbAdventure_LinkedIn_Carousel.pdf` | The same 7 slides as a square PDF (7 pages, 900×900 pt) — upload as a **Document** post for a swipeable carousel. |
| `originals/` | All **43 PNGs** + `capture_report.txt` + `selftest_output.txt` from the scripted `--capture` / `--selftest` verification runs of the playable build. Use them if you want to post directly or drop extras in a comment. |
| `extras/` | `benchmark_sort_runtime.png` (log-log chart), `benchmark_results.csv`, `benchmark_console.txt`, `benchmark.cpp`, `capture_report.txt`, `selftest_output.txt`, `all_43_captures_contact_sheet.png`, and a ready-to-share `playable/HillClimbAdventure-playable-win64.zip`. |
| `_source/` | `slides.html` + `benchmark_chart.html` + `render.ps1` + `benchmark.cpp` + the embedded font. Edit and re-run `powershell -ExecutionPolicy Bypass -File _source\render.ps1` to rebuild the chart, PNGs and PDF. |

## How to post

1. **Photo post (easiest):** upload `ready_to_post/01_cover.png` → `07_takeaways.png` in that order. Square images display fully on phone and desktop.
2. **Document / carousel post (recommended):** upload `HillClimbAdventure_LinkedIn_Carousel.pdf` as a document — the 7 square pages become a swipeable carousel with page numbers in the corner.
3. Paste the caption below. The GitHub repo link is already filled in: https://github.com/naeemurrahman-ee/hill-climb-adventure-dsa (or move it to the first comment if you prefer).
4. Optional: tag your university / course page and your lab instructor.

---

## Caption — main version (copy-paste)

I built a physics hill-climbing racer for my Data Structures & Algorithms lab — and wrote every core data structure from scratch. 🏔️

It's called **Hill Climb Adventure**: seven vehicles, six procedural worlds, and real rigid-body physics with SFML + Box2D, all in C++17.

The part I'm proudest of is what's under the hood. **No `std::queue`, `std::stack`, `std::map`, `std::priority_queue` or `std::sort` in the game logic** — everything lives in a hand-written `include/DSA.h`:

🔹 **Queue** → drains Box2D crash and pickup events every 60 Hz step
🔹 **Priority queue** (binary min-heap) → schedules game-over summaries, low-fuel warnings and tips
🔹 **Linked list** → live HUD toast feed
🔹 **Stack** → menu back-history and the per-run stunt streak
🔹 **Hash map** (separate chaining + rehash) → vehicle configs, stats, unlocks and upgrade levels
🔹 **Spatial hash grid** → 8 m cells narrow collectible queries to the vehicle's neighbourhood
🔹 **Graph + BFS** → branching world unlock map and shortest routes
🔹 **Merge + insertion sort** → top-30 leaderboard; achievements list
🔹 **Binary search + dynamic array** → terrain segment lookup in O(log n)

Then I measured it on 50,000 run records: Merge Sort took **5.62 ms** vs **731.71 ms** for Insertion Sort (≈130× faster). 1,000 hash lookups took **0.18 ms** vs 135.60 ms by linear scan, and 1,000 binary searches over 100,000 terrain segments took **0.12 ms** vs 21.79 ms. Seeing Big-O show up as real milliseconds was the best part.

It ships with **114 self-test checks** (all passing) and one `--capture` command that plays the game automatically and writes **43 screenshots + a metrics report** — every screenshot in this post came from that run. The verification autopilot finishes Clover Hills in all 7 vehicles and completes Whisperwoods and Frostpeak Pass; it can't finish the steepest courses on its own, which is my honest to-do list.

Swipe through for the game, the architecture and the benchmarks →

What would you build to practise data structures? 👇

🔗 Code, report & benchmark data: https://github.com/naeemurrahman-ee/hill-climb-adventure-dsa

#DataStructures #Algorithms #CPlusPlus #GameDevelopment #ComputerScience #StudentProject

---

## Caption — short version

Small project, big lesson in why data structures matter. 🏔️

I built **Hill Climb Adventure** — a 2D physics racer in C++17 + SFML + Box2D where a queue drains gameplay events, a min-heap schedules timers, a spatial hash grid finds pickups, a hash map stores unlocks and upgrades, BFS maps the world route, and merge sort ranks the leaderboard. All written from scratch.

At 50,000 run records, Merge Sort ran in **5.62 ms** vs **731.71 ms** for Insertion Sort — Big-O you can actually see.

114 self-test checks pass, and one scripted capture pass produced all 43 screenshots in this post.

Swipe through for the game, architecture and benchmarks →

What would you have built? 👇

🔗 Code + full report: https://github.com/naeemurrahman-ee/hill-climb-adventure-dsa

#DataStructures #Algorithms #CPlusPlus #GameDev #ComputerScience

---

## Alt text (accessibility — paste into LinkedIn's "Alt text" box)

1. **Cover:** Dark navy title slide reading "HILL CLIMB ADVENTURE — A 2D physics racer built in C++ with every core data structure written from scratch". Two tilted gameplay screenshots (a Sunscar Dunes desert run and a Luna Basin moon run) sit on the right, with floating tags "Queue<GameEvent> → rules", "SpatialHashGrid → pickups" and "Graph + BFS → unlock route". Stats read 7 vehicles, 6 procedural worlds and 114 self-test checks, above six world thumbnails: Clover Hills, Sunscar Dunes, Whisperwoods, Frostpeak Pass, Cinder Ridge and Luna Basin.
2. **The game:** A 2×2 grid of captioned screenshots. 01 DRIVE: the Trail Jeep mid-air over Sunscar Dunes; 02 CONQUER: a "Course Conquered!" summary for Clover Hills showing 1,100 m and +6,030 rewards; 03 UPGRADE: the Upgrade Shop with Engine, Suspension and Fuel System lines for the Trail Jeep; 04 UNLOCK: the Expedition Map route graph with Sunscar Dunes selected for 250 coins. A key strip at the bottom lists D → gas, A ← brake, P pause, R restart, F11 fullscreen.
3. **Data structures:** Ten cards, each pairing a hand-written structure with its role and Big-O: Dynamic Array (O(1) index), Linked List (O(1) ends), Stack, Queue, Priority Queue (O(log n)), Hash Map (O(1) avg), Spatial Hash Grid, Graph + BFS (O(V + E)), Merge + Insertion Sort (O(n log n)) and Binary + Linear Search (O(log n)).
4. **Architecture:** A four-layer diagram: SFML 2.6.2 front end → physics, state and scoring → hand-written data structures, with a gameplay flow (Input + Box2D → Queue<GameEvent> → Rules + Grid → PriorityQueue → LinkedList) and a progression flow (profile.sav → HashMap → Graph + BFS → Merge Sort → Courses/Records) → proof layer (114 self-test checks, a scripted capture producing 43 PNGs, and benchmarks).
5. **Benchmarks:** Three stat cards: Merge Sort 5.62 ms vs 731.71 ms for Insertion Sort (≈130× faster at 50,000 run records), hash map 0.1845 ms vs 135.60 ms for a linear scan (≈735×), and binary search 0.1221 ms vs 21.79 ms (≈178×). Below them, a white log-log chart plots leaderboard ranking time against number of runs, with Insertion Sort climbing to 731.71 ms and Merge Sort staying at 5.62 ms at 50,000 records.
6. **Testing:** Three proof cards beside a terminal excerpt. The cards read "114 / 114 self-test checks pass", "--capture scripted verification pass — 43 PNGs + capture_report.txt" and "7 / 7 vehicles finish Clover Hills". The terminal shows the selftest result, a crash run at 116.7 m, autopilot results for all seven vehicles, completed Forest and Snow runs, a pause/restart check and reload counts of 16 runs and 6 environments.
7. **Takeaways:** Three lessons — pick the structure that fits the access pattern; Big-O stops being abstract when you measure it; tests turn a demo into a product — followed by the question "What would you build to practise data structures?" and four stat tiles: 7 vehicles, 6 worlds, 114 self-test checks, 43 screenshots.

---

## Notes

- **Where every number comes from:** the game facts (7 vehicles, 6 worlds, costs, controls, scoring rules, DSA usage) are from the project's `README.md` and source (`src/` + `include/`); the test and gameplay numbers are from the actual verification runs of the shipped playable build (`--selftest --no-audio` → `114 / 114 checks passed`, exit 0; `--capture` → 43 PNGs + `capture_report.txt`, exit 0), saved in `originals/`.
- **Benchmarks:** `_source/benchmark.cpp` is a standalone harness that includes the project's real `include/DSA.h` and times the actual structures/algorithms. Environment: Intel Core i5-8350U @ 1.70 GHz, Windows 11 Pro, g++ 16.2.0, `-O3`, median of 3–7 trials on the same input per pair. The numbers are micro-benchmarks of the data structures, not FPS measurements, and will vary on another machine — recompile and re-run to refresh: compile `benchmark.cpp` against the project's `include/` folder (`g++ -std=c++17 -O3 -I <project-root>\include benchmark.cpp -o benchmark.exe`), run `.\benchmark.exe benchmark_results.csv`, then update the data in `benchmark_chart.html` and re-run `render.ps1`. From the repo copy (`docs/linkedin/_source`) the include path is `..\..\..\include`.
- **Repo is live:** https://github.com/naeemurrahman-ee/hill-climb-adventure-dsa — the caption links are already filled in above. This kit is published inside the repo under `docs/linkedin/` (playable build under `extras/playable/`), alongside the game source and `benchmarks/`.
- **Autopilot caveat:** the built-in autopilot is a capture/verification helper, not a playing AI. It finishes Clover Hills in all seven vehicles and completes Whisperwoods (1,250 m) and Frostpeak Pass (1,350 m), but it does not finish Sunscar Dunes, Cinder Ridge or Luna Basin — those are tuned to be completed by hand. The slides and caption say so explicitly.
- **Playable build:** `extras/playable/HillClimbAdventure-playable-win64.zip` is the project's shipped Windows build (unzip → double-click `HillClimbAdventure.exe`, no installs). You can offer it in the comments if people want to try the game.
- **Rebuild the slides:** edit `_source/slides.html` (or `benchmark_chart.html`) and run `powershell -ExecutionPolicy Bypass -File _source\render.ps1`. It uses headless Chrome (falls back to Edge) and rewrites the 7 PNGs, the chart and the PDF. The embedded font is Lilita One (SIL OFL 1.1; license in `_source/LilitaOne-OFL.txt`).
- **Other project folders are untouched:** the Magic Tiles kit in `../LinkedIn_Post/` was not modified.
- Suggested posting time: Tue–Thu morning (9–11 am) tends to work well for project posts. Reply to every comment in the first hour.
