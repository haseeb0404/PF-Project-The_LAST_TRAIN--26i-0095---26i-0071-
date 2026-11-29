# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

**Course:** CS-1002: Programming Fundamentals (AI & DS)  
**Team Members:** Haseeb Anwar Mir (`26I-0071`) & Hamood Affan (`26I-0095`)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files (`main_core.cpp`, `simulator.cpp`, `physics.cpp`, `switches.cpp`, `level.cpp`, `logger.cpp`, `viewer_iface_core.cpp`, `util.cpp`).
- `data/`: Building map (`building.txt`), initial state (`initial-state.txt`), and deterministic test scripts (`test_victory_520.txt`, `test_victory_min.txt`, `test_defeat_energy.txt`, `test_defeat_time.txt`, `test_invalid_stress.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Console UI capture (`ConsoleUI.png`), control flowchart (`Flowchart.png`), and architecture diagram (`Project_Diagram.jpg`).

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

## Run & Determinism Verification
1. **Run the full 520/520 test script (Run 1) and save its summary report:**
   ```bash
   ./last_train < data/test_victory_520.txt
   cp out/game_summary.txt out/summary_run1.txt
   ```
2. **Run the exact same test script a second time (Run 2):**
   ```bash
   ./last_train < data/test_victory_520.txt
   ```
3. **Compare both outputs with `diff` to verify identical deterministic execution:**
   ```bash
   diff -u out/summary_run1.txt out/game_summary.txt
   rm -f out/summary_run1.txt
   ```
   An empty output (exit code `0`) confirms that repeated executions produce byte-identical scores, resource traces, and audit logs.

## Assumptions (Default Rule Resolutions)
| Rule | Default Behavior |
| :--- | :--- |
| Start Room | Player types floor (1–5) and room (1–4); any valid room of the 20 is accepted, and invalid out-of-range input re-prompts. (Note: starting in `F3-R2`, `F3-R3`, `F3-R4`, `F4-R3`, or `F4-R4` is trapped/unwinnable and ends in a loss; winning test scripts must avoid them.) |
| Lift 1 | Vertical movement only between R2 or R3 on Floor 1 and R2 or R3 on Floor 2 (no sideways jump). |
| Initial Time & Cap | Starts with `INITIAL_ENERGY = 100` and `INITIAL_TIME = 50` (configured in `include/config.h` and `data/initial-state.txt`), and Time is capped at `100` (`MAX_TIME = 100`) so the `+15` Observation Token bonus is not clipped. |
| Locked Door (F3-R1 to F3-R2) | Carrying the Master Key (`<`) in inventory automatically allows traversal at 0 extra key-use cost; no separate unlock command is required. |
| Clues (`4`, `2`, `7`) | Discovered via `inspect` in their respective rooms (`F3-R2`, `F4-R3`, `F5-R1`), awarding `+10` each, strictly once per clue. |
| Emergency Card (`$`) | Picking it up sets `emergencyTripsLeft = 3`. A trip is consumed only when using Lift 2 while it is not yet fully operational (before both Fuse `*` is installed and Lift Pass `(` is active). |
| Rescues | Requires `use` command in the target room with the prerequisite item (`%` for Passenger in `F4-R1`, `@` for Cat in `F3-R3`), costing 1 Energy and 1 Time and awarding `+100` immediately upon rescue. |
| Train Key (`^`) | Entering code `427` at the `F5-R1` cabinet awards `+30` for unlocking the cabinet, then `+10` for obtaining the key. It removes the cabinet `^` from `F5-R1` and adds the Train Key `^` directly into inventory. |
| Boarding (F5-R2) | Using the Train Key (`^`) at `F5-R2` costs 1 Energy and 1 Time, awards `+100` (`SCORE_PREPARE_TRAIN`), and ends the game as a win. The `+100` victory bonus (`SCORE_MISSION_VICTORY`) is added only if both the Passenger and Cat are already rescued/secured (bringing the maximum score to 520). |
| Resource Pickups | Subtract the 1 Energy and 1 Time pickup cost first, then add the item bonus (`+25` Energy Pack, `+15` Emergency Toolkit, `+15` Observation Token), then clamp to `[0, 100]`. |
| Cost Hits 0 on Finishing Action | If Energy or Time reaches `0` on the exact `use ^` boarding action at `F5-R2` that completes the mission, it counts as a win (running out of resources *before* completion fails the mission). |

## Working & Indexing Conventions
- **File Ownership:** Hamood Affan (`26I-0095`) owns `physics.cpp`, `switches.cpp`, `simulator.cpp`, `config.h`, `state.h`, and `clampInt`/`trimWhitespace`/`stringEquals` in `util.cpp`. Haseeb Anwar Mir (`26I-0071`) owns `level.cpp`, `logger.cpp`, `viewer_iface_core.cpp`, `main_core.cpp`, and `printHeader`/`clearScreen` in `util.cpp`.
- **1-Based Indexing Rule:** All variables, function parameters, and file contents (`savegame.txt`, `initial-state.txt`) use 1-based floor (`1..5`) and room (`1..4`) numbers (matching `main_core.cpp`). Subtract `1` (`[floor - 1][room - 1]`) only at the exact line where a C++ array is indexed, and never store a 0-based index in a variable passed between functions.