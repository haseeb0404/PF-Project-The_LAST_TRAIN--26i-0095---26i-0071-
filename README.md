# THE LAST TRAIN — Procedural C++17 Console Simulation

**Course:** CS-1002: Programming Fundamentals (AI & DS) — FAST-NUCES Islamabad  
**Instructor:** Mr. Sohail Abbas  
**Team Members:** Hamood Affan (`26I-0095`) & Haseeb Anwar Mir (`26I-0071`)

---

## 1. How the Project Works

**THE LAST TRAIN** is a terminal-based emergency evacuation and resource-management game written strictly in **procedural C++17** (using primitive types `int`, `char`, `bool` and multi-dimensional parallel arrays—with **zero** `struct`, `class`, `sscanf`, or `sstream` constructs).

### Simulation Architecture & Data Flow
1. **Initialization (`main_core.cpp`, `level.cpp`):**
   - `loadBuildingMap()` parses `data/building.txt` into 1-based parallel arrays (`horizontalConn[5][3]`, `roomEntities[5][4][5]`, and `entityCounts[5][4]`) representing a 5-floor, 20-room facility (`F1-R1` through `F5-R4`).
   - `loadInitialState()` loads starting parameters from `data/initial-state.txt` and `include/config.h`: **Energy = 100**, **Starting Time = 50** (both capped at `100`), **Score = 0**, and an inventory capacity of `10` items.
   - `validateStartingRoom()` runs a Breadth-First Search (`BFS`) over the 20-room graph to verify starting-room reachability before entering the simulation loop.
2. **Command Loop & Mechanics (`simulator.cpp`, `physics.cpp`, `switches.cpp`):**
   - Each turn renders the player's HUD (`viewer_iface_core.cpp`), reads and tokenizes input using bounds-checked character loops, updates state, clamps Energy and Time to `[0, 100]`, and records every action in a dynamically allocated session log (`new char[500][256]`).
   - **Victory Condition:** Unlock the Security Cabinet (`code 427` in `F5-R1`) to obtain the Train Key (`^`), travel to the Train Platform (`F5-R2`), and execute `use ^` before Energy or Time reaches `0`. Rescuing both the Injured Passenger (`!`) and Stranded Cat (`~`) awards the full-mission bonus for a maximum score of **`520 / 520`**.
   - **Defeat Condition:** Energy or Time drops to `0` before boarding the train at `F5-R2`.
3. **Persistence & Reporting (`logger.cpp`):**
   - `save` writes the complete 29-line game snapshot to `out/savegame.txt`; `load` validates every line into temporary buffers before updating live state.
   - When a mission ends (victory or defeat), `writeGameSummaryReport()` and `appendAuditLog()` write the final outcome, objectives checklist, and command-by-command resource trace to `out/game_summary.txt`, then `delete[]` frees the dynamic action log.

### Repository Structure
```text
PF-Project-TheLastTrain-26I-0095-26I-0071/
├── CMakeLists.txt          # CMake build configuration
├── README.md               # Build, gameplay, and testing documentation
├── include/                # Procedural headers (config.h, state.h, level.h, simulator.h,
│                           # physics.h, switches.h, logger.h, util.h, viewer_iface.h)
├── src/core/               # C++17 implementations (main_core.cpp, simulator.cpp, physics.cpp,
│                           # switches.cpp, level.cpp, logger.cpp, viewer_iface_core.cpp, util.cpp)
├── data/                   # Facility layout (building.txt), initial state (initial-state.txt),
│                           # and 5 deterministic test scripts (test_*.txt)
├── out/                    # Generated savegame.txt and game_summary.txt reports
└── docs/                   # ConsoleUI.png, Flowchart.png, and Project_Diagram.jpg
```

---

## 2. How to Compile and Run

> **Important:** Always run the compiled executable from the **project root directory** so relative paths (`data/...` and `out/...`) resolve properly.

### Option A: Compile Directly with `g++` (Recommended)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

### Option B: Compile with CMake
```bash
cmake -B build
cmake --build build
./build/last_train
```

---

## 3. How to Use (Play) the Game

1. **Choose a Starting Room:**
   When launched, the program prompts:
   ```text
   Enter your starting room (in this order :floor room), e.g. 3 2:
   ```
   Enter a floor (`1–5`) and room (`1–4`) separated by a space (for example, `4 2` or `1 2`).  
   *(Note: Rooms `F3-R2`, `F3-R3`, `F3-R4`, `F4-R3`, and `F4-R4` cannot reach the Train Platform (`F5-R2`) if chosen as the starting room.)*

2. **In-Game Commands (Case-Insensitive):**

| Command | Example | Description |
| :--- | :--- | :--- |
| `move <floor> <room>` | `move 3 1` | Move to a connected room, staircase (`S1`–`S3`), or lift (`L1`, `L2`). |
| `inspect` | `inspect` | Search the current room for hidden clue digits (`4`, `2`, `7`). |
| `collect <symbol>` | `collect *` | Pick up an item in the current room into your inventory (`max 10`). |
| `use <symbol>` | `use %` | Use an inventory item in the current room (e.g., `%`, `@`, `*`, `^`). |
| `code <digits>` | `code 427` | Enter the 3-digit combination at the Security Cabinet in `F5-R1`. |
| `map` | `map` | Display the 5-floor ASCII building map showing `[YOU]`. |
| `status` | `status` | Display the mission objectives completion checklist. |
| `save` | `save` | Save current progress to `out/savegame.txt`. |
| `load` | `load` | Restore progress from `out/savegame.txt`. |
| `help` | `help` | Reprint the command reference list. |
| `quit` | `quit` | Exit the game immediately. |

3. **Map & Item Symbols Reference:**
   - **Connections & Movement Costs:**
     - `D` Ordinary Door (`-2 Energy, -1 Time`)
     - `W` Window (`-3 Energy, -2 Time`)
     - `L` Locked Door (`F3-R1` $\leftrightarrow$ `F3-R2`, `-2 Energy, -1 Time`, requires Master Key `<`)
     - `#` Solid Wall (impassable)
     - `S1`–`S3` Staircases (`R1` vertical between Floors 1–2, 2–3, and 4–5, `-3 Energy, -2 Time`)
     - `L1` Lift 1 (`F1`/`F2` `R2`–`R3`, `-4 Energy, -3 Time`)
     - `L2` Lift 2 (`F2`/`F4`/`F5` `R4`, `-4 Energy, -3 Time`, requires the Fuse installed and the Lift Pass, or the Emergency Card for up to 3 trips)
   - **Key Items:** `<` Master Key (`F1-R2`) | `*` Fuse (`F3-R2`) | `(` Lift Pass (`F3-R4`) | `$` Emergency Card (`F4-R2`, up to 3 Lift 2 trips) | `%` Medical Kit (`F4-R2`, rescues `!` in `F4-R1`) | `@` Cat Carrier (`F5-R3`, secures `~` in `F3-R3`) | `^` Cabinet / Train Key (`F5-R1`, used at `F5-R2`).
   - **Resource Pickups:** `)` Energy Pack (`+25 Energy`, `F1-R4`) | `\` Emergency Toolkit (`+15 Energy`, `F2-R3`) | `&` Observation Token (`+15 Time`, `F5-R4`).

---

## 4. How to Test the Project

### A. Run All 5 Automated Test Scenarios
Five deterministic input scripts are provided in `data/` to verify every win, loss, and error-handling path:

```bash
# 1. Full Victory (520 / 520 points — rescues Passenger & Cat, all clues, save/load, boards train)
./last_train < data/test_victory_520.txt

# 2. Minimum Victory (220 / 520 points — unlocks cabinet and boards train directly)
./last_train < data/test_victory_min.txt

# 3. Energy Exhaustion Defeat (DEFEAT — Energy reaches 0/100)
./last_train < data/test_defeat_energy.txt

# 4. Time Exhaustion Defeat (DEFEAT — Time reaches 0/100)
./last_train < data/test_defeat_time.txt

# 5. Invalid Input & Edge-Case Stress Test (rejects bad commands/args cleanly, exits on quit)
./last_train < data/test_invalid_stress.txt
```
After any completed run, inspect the generated report and save file:
```bash
cat out/game_summary.txt
cat out/savegame.txt
```

### B. Verify Deterministic Execution (`diff` Check)
Run the full `520/520` test script twice in a row and compare `out/game_summary.txt`:
```bash
./last_train < data/test_victory_520.txt
cp out/game_summary.txt out/summary_run1.txt

./last_train < data/test_victory_520.txt
diff -u out/summary_run1.txt out/game_summary.txt
rm -f out/summary_run1.txt
```
An empty output from `diff -u` (exit code `0`) confirms 100% deterministic state transitions, scoring, and audit logging.

### C. Verify Memory Safety (AddressSanitizer & UBSan)
Compile with sanitizers enabled to confirm zero memory leaks, buffer overflows, or undefined behavior:
```bash
g++ -std=c++17 -g -Wall -Wextra -fsanitize=address,undefined -Iinclude src/core/*.cpp -o lt_asan
./lt_asan < data/test_victory_520.txt | tail -n 8
rm -f lt_asan
```

---

## 5. Design Rules & Assumptions

### Gameplay & Implementation Decisions
- **Initial Resources & Caps:** Simulation starts with `INITIAL_ENERGY = 100` and `INITIAL_TIME = 50` (configured in `include/config.h` and `data/initial-state.txt`). Both are clamped to `[0, 100]` (`MAX_ENERGY = 100`, `MAX_TIME = 100`) so the `+15` Observation Token bonus is not clipped.
- **Boarding & Partial vs. Full Victory:** Boarding with the Train Key (`use ^` at `F5-R2`) ends the mission as a win (`+100` points), even if the Injured Passenger or Stranded Cat is still behind. The `+100` full-mission bonus (`SCORE_MISSION_VICTORY`) applies only if both are rescued/secured (reaching `520 / 520`).
- **Finishing-Action Resource Rule:** If Energy or Time hits `0` on the exact `use ^` action at `F5-R2` that completes the mission, it counts as a victory; running out of Energy or Time on any prior turn results in defeat.
- **Instant Resource Pickups:** Used-up items (Energy Pack `)`, Emergency Toolkit `\`, Observation Token `&`) still pay the pickup cost (`-1 Energy, -1 Time`) before applying their bonus and clamping to `[0, 100]`.
- **Lift 1 Connectivity:** Lift 1 (`L1`) allows movement from `R2` or `R3` on Floor 1 to `R2` or `R3` on Floor 2 (and vice versa).
- **Clue Discovery:** Clue digits (`4`, `2`, `7`) are found using `inspect` in their respective rooms (`F3-R2`, `F4-R3`, `F5-R1`), awarding `+10` each once.
- **Key Handling:** The Train Key (`^`) goes directly into the inventory when the cabinet unlocks (`code 427` in `F5-R1`), and the Master Key (`<`) has no `use` step (carrying it automatically unlocks door `L` between `F3-R1` and `F3-R2`).
- **Action Log Capacity:** The dynamically allocated action log holds at most `500` commands (`MAX_ACTIONS = 500`).
- **Report Generation on Exit:** Typing `quit` exits immediately and writes no report to `out/game_summary.txt` (only a win or a loss generates the summary report).
- **Resuming a Saved Game:** To resume a save from `out/savegame.txt`, first enter a valid starting room at the initial prompt, then type `load`.

## Git Release Tag

After completing and committing the final project, create and push the release tag using:

```bash
git tag -a v1.0.26I-0095.26I-0071 -m "Final release v1.0"
git push origin v1.0.26I-0095.26I-0071
```

To verify that the tag was created successfully:

```bash
git tag
```

**Release Tag:** `v1.0.26I-0095.26I-0071`

### Indexing & Module Ownership
- **1-Based Grid Convention:** All floor (`1..5`) and room (`1..4`) parameters and file records use 1-based numbering; `1` is subtracted (`[floor - 1][room - 1]`) only at array-indexing sites.
- **Module Ownership:**
  - **Hamood Affan (`26I-0095`):** `physics.cpp`, `switches.cpp`, `simulator.cpp`, `config.h`, `state.h`, and string/clamp helpers in `util.cpp`.
  - **Haseeb Anwar Mir (`26I-0071`):** `level.cpp`, `logger.cpp`, `viewer_iface_core.cpp`, `main_core.cpp`, and display helpers in `util.cpp`.

