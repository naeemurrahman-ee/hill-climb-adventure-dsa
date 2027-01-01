# Hill Climb Adventure — Setup Guide for a Fresh PC

This guide takes a Windows 11 PC with **nothing installed except VS Code** (or literally nothing) to a running copy of Hill Climb Adventure.

There are two ways to play — pick one:

| Option | What you need | Time | Result |
| --- | --- | --- | --- |
| **A. Just play** | `HillClimbAdventure-playable-win64.zip` only. No installs, no compiler. | 1 minute | Unzip and double-click the exe |
| **B. Build it yourself in VS Code** | `HillClimbAdventure-source.zip` + the MSYS2 toolchain + VS Code | 15–30 minutes | You compile the game from source and can edit/debug it |

Both zips contain the same game. Option B is what to follow if you want to open the project in VS Code, change code, or rebuild it.

---

## Option A — Just play (no installs)

1. Download `HillClimbAdventure-playable-win64.zip` from the [latest GitHub release](https://github.com/naeemurrahman-ee/hill-climb-adventure-dsa/releases/latest) (or take it from `docs/linkedin/extras/playable/` in the repo) and extract it to a folder you can write to, e.g. `C:\Games\HillClimbAdventure`. You should see:
   ```
   HillClimbAdventure.exe
   openal32.dll
   libwinpthread-1.dll (and possibly libgcc_s_seh-1.dll / libstdc++-6.dll)
   assets\        (sounds, font, icon)
   README.md
   ```
2. Double-click **`HillClimbAdventure.exe`**.
   - If Windows SmartScreen says "Windows protected your PC", click **More info → Run anyway** (the exe is an unsigned locally built program).
3. Click **PLAY** (or press `Enter`) and drive.

| Action | Input |
| --- | --- |
| Accelerate | `D` / `→` or hold the on-screen **GAS** pedal |
| Brake / reverse | `A` / `←` or hold the on-screen **BRAKE** pedal |
| Pause / resume | `Esc` or `P` (or the pause button in the HUD) |
| Restart | `R` while paused or on game over |
| Fullscreen | `F11` |

Your progress saves automatically to `save\profile.sav` inside the game folder. Delete that file to reset your profile.

> Keep all the files together in the same folder — the exe needs `openal32.dll`, the MinGW DLLs and the `assets` folder beside it.

---

## Option B — Build from source in VS Code

### What gets installed

| Tool | Why | Where it ends up |
| --- | --- | --- |
| MSYS2 (MinGW-w64) | C++ compiler, CMake, make, Git, linker | `C:\msys64` |
| VS Code + C/C++ extension | Editor, build/run tasks, IntelliSense | already installed / Microsoft extension |
| gdb (optional) | `F5` debugging in VS Code | `C:\msys64\mingw64\bin\gdb.exe` |

Internet is needed **once**, on the first build, to download SFML 2.6.2 and Box2D v2.4.1 and compile them from source.

### Step 1 — Install MSYS2

1. Go to **https://www.msys2.org/** and download the installer (`msys2-x86_64-....exe`).
2. Run it and click Next through the wizard. **Leave the installation folder as `C:\msys64`** — the project's `.vscode` files assume this path.
3. Finish the installer. Do not launch anything yet.

### Step 2 — Install the compiler and build tools

Open **MSYS2 MINGW64** from the Start menu (blue icon — **not** "MSYS2 MSYS", "UCRT64" or "CLANG64").

Type this and press Enter:

```bash
pacman -Syu
```

If it asks you to close the window (it often does the first time), close it, reopen **MSYS2 MINGW64**, and run the same command again. Repeat until it finishes updating.

Now install the toolchain:

```bash
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-make mingw-w64-x86_64-git mingw-w64-x86_64-gdb
```

- When asked `Proceed with installation? [Y/n]`, press **Enter**.
- This downloads several hundred MB and takes a few minutes.
- **Important:** install `mingw-w64-x86_64-git` (not plain `git`). The MinGW build of Git lands in `C:\msys64\mingw64\bin`, which is the folder we put on PATH in the next step, so CMake can find it when downloading SFML/Box2D.
- `mingw-w64-x86_64-gdb` is optional — only needed for `F5` debugging. You may leave it out and add `gdb` later.

### Step 3 — Add the MinGW tools to the Windows PATH

VS Code runs its build tasks in normal PowerShell, so Windows must know where `cmake`, `g++` and `mingw32-make` live.

**Easy way:** open **PowerShell** (Start → type *PowerShell* → Enter) and paste this line:

```powershell
$p = [Environment]::GetEnvironmentVariable('Path','User'); if ($p -notlike '*msys64\mingw64\bin*') { [Environment]::SetEnvironmentVariable('Path', "$p;C:\msys64\mingw64\bin", 'User') }
```

**Or via the Windows UI:** Start → *"Edit the system environment variables"* → **Environment Variables…** → under *User variables* select **Path** → **Edit…** → **New** → enter `C:\msys64\mingw64\bin` → OK on all dialogs.

Now **close and reopen PowerShell** and check:

```powershell
cmake --version
g++ --version
mingw32-make --version
git --version
```

Each command must print a version line (for example `C:\msys64\mingw64\bin\cmake.exe`). If one says "not recognized", the PATH entry wasn't picked up — reopen the terminal (and, if needed, sign out and back in).

### Step 4 — Prepare VS Code

1. If VS Code isn't installed yet, get it from **https://code.visualstudio.com/** (tick **"Add to PATH"** in the installer).
2. Open VS Code. In the Extensions view (**`Ctrl+Shift+X`**), search for **C/C++**, install the one by **Microsoft** (extension ID `ms-vscode.cpptools`).
3. No other extension is required. You do **not** need CMake Tools.

### Step 5 — Open the game folder

1. Extract `HillClimbAdventure-source.zip` to a simple path, for example `C:\Games\HillClimbAdventure`.
   - The folder must directly contain `CMakeLists.txt`, `src`, `include`, `assets`, `tools`, `.vscode`, `README.md`.
   - The `build` folder is intentionally **not** included — CMake creates it on the first build and nothing from the author's PC is reused.
2. In VS Code: **File → Open Folder…** → select `C:\Games\HillClimbAdventure` (the folder with `CMakeLists.txt`, not its parent).
3. If asked *"Do you trust the authors of the files in this folder?"* → **Yes, I trust the authors**.

### Step 6 — Build (first time: several minutes)

Press **`Ctrl+Shift+B`**. This runs the default task **"CMake: Build (MinGW Debug)"**, which first configures (creates the `build` folder and downloads SFML 2.6.2 + Box2D v2.4.1 from GitHub) and then compiles everything.

- **The first build takes about 5–15 minutes** depending on your PC and internet connection. Leave it running.
- When it finishes, the terminal shows lines such as `Copying game assets beside executable`, `Copying openal32.dll`, `Copying libwinpthread-1.dll`, and the task ends with exit code 0.
- If you prefer the menu: **Terminal → Run Task… → CMake: Build (MinGW Debug)**.

### Step 7 — Run the game

**Terminal → Run Task… → "Run: Hill Climb Adventure"** (this builds if needed, then opens the game window).

The window **Hill Climb Adventure** opens at 1280×720. Click **PLAY** or press `Enter`.

- `D` / `→` or on-screen **GAS** pedal: accelerate
- `A` / `←` or on-screen **BRAKE** pedal: brake / reverse
- `Esc` / `P`: pause; `R`: restart while paused or on game over; `F11`: fullscreen

Progress is saved to `build\save\profile.sav`. Delete that file to reset your profile.

### Optional checks

| VS Code task | What it does |
| --- | --- |
| **Run: DSA Self-Test** | Prints `DSA self-test: 114 / 114 checks passed`. |
| **Run: Scripted Capture Verification** | Runs an automated ~30 s verification pass (needs a visible window) and writes 43 screenshots + `capture_report.txt` into `build\capture\`. |

### Optional: F5 debugging

If you installed `mingw-w64-x86_64-gdb`, open the **Run and Debug** panel, pick **Debug Game (MinGW gdb)** and press **`F5`**. It builds, launches the game under gdb and stops on breakpoints. Without gdb, `F5` will report a missing debugger — just use the run task instead.

---

## Plan B: build from a terminal (without VS Code tasks)

If you prefer the command line, open a fresh **PowerShell** and run:

```powershell
cd C:\Games\HillClimbAdventure
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j 4
.\build\HillClimbAdventure.exe
```

---

## Troubleshooting

| Problem | Fix |
| --- | --- |
| VS Code task says `cmake` / `g++` / `mingw32-make` / `git` "not recognized" | The PATH from Step 3 isn't visible to VS Code. Fully close every VS Code window and reopen it. Confirm `where.exe cmake` in a new PowerShell prints `C:\msys64\mingw64\bin\cmake.exe`, and `where.exe git` finds a git. If you installed plain `git` instead of `mingw-w64-x86_64-git`, add `C:\msys64\usr\bin` to PATH as well. |
| `pacman -Syu` says to close the terminal | Close the MSYS2 window, reopen **MSYS2 MINGW64**, run `pacman -Syu` again until it completes. |
| You installed MSYS2 somewhere other than `C:\msys64` | Easiest is to reinstall MSYS2 to `C:\msys64`. Otherwise update `compilerPath` and `miDebuggerPath` in `.vscode\c_cpp_properties.json` and `.vscode\launch.json`, and put your own `bin` folder on PATH. |
| Configure/build errors about Visual Studio, MSVC or the generator | Delete the `build` folder and run `Ctrl+Shift+B` again. The tasks already pass `-G "MinGW Makefiles"` — never configure a second time with a different generator. |
| "CMakeCache.txt directory is different" or a build copied from another PC | Delete the `build` folder and build again. |
| First build looks stuck on "Fetching SFML/box2d" or times out | It is downloading sources from GitHub. Check your internet/proxy, delete `build`, try again. |
| `F5` fails: "miDebuggerPath does not exist" | Install `mingw-w64-x86_64-gdb` in MSYS2 MINGW64 (Step 2), or just use the run task — no debugger is needed to play. |
| No sound | Make sure `openal32.dll` and `assets\sounds\` are in `build\` (the build copies them). If your PC has no audio device the game still runs silently. |
| Task terminal is not visible | Press `` Ctrl+` `` or use **View → Terminal**. |
| Antivirus / Defender warns about the new exe | It's a freshly compiled local program; allow it. |

---

## How the 15–30 minutes break down

| Step | Approx. time |
| --- | --- |
| Download + install MSYS2 | 2–4 min |
| `pacman -Syu` + install toolchain packages | 3–8 min |
| PATH, VS Code, C/C++ extension | 2 min |
| First configure (download SFML + Box2D) and compile | 5–15 min |
| Later incremental builds | seconds |
