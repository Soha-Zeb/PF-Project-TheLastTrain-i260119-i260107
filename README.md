# The Last Train

Programming Fundamentals semester project — FAST-NUCES

**Group members:** Nayab Idrees (i260107) and Soha Zeb (i260119)

The Last Train is a console game written in C++. You explore a building with five floors and four rooms on each floor. The goal is to rescue an injured passenger and a cat, find the Train Key, and prepare the train before your energy or time runs out.

The rooms contain useful items, clues and obstacles. Some routes are straightforward, while others need a key or a working lift. Choosing where to go and what to collect matters because each valid action uses resources.

## Building and running

You need a C++ compiler that supports C++17. Open a terminal in the project folder, where the `src`, `include` and `data` folders are located.

Compile with:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

Then run:

```bash
./last_train
```

In Git Bash on Windows, you can use `./last_train.exe`. These commands also work in a Linux terminal or GitHub Codespaces.

Run the executable from the project folder. The game looks for its input files in `data/` and writes its output to `out/`, so both folders need to be present.

## Playing the game

At the opening menu, choose **1** to start a new game or **2** to load a saved game. For a new game, enter a starting floor and room when prompted.

The dashboard shows your location, energy, time, score and inventory. During the game, use the following options:

| Option | Action |
| --- | --- |
| 1 | Move to another room by entering its floor and room number |
| 2 | Inspect the current room for items and clues |
| 3 | Collect an item by entering its symbol |
| 4 | Use an item from your inventory |
| 5 | Enter the cabinet code |
| 6 | View the building map |
| 7 | View the objectives |
| 8 | Save the current game |
| 9 | Save and quit |
| 0 | Quit without saving |

Movement follows the building's doors, windows, stairs and lifts. You cannot move through a wall or jump directly to an unconnected room. The locked door requires the Master Key, and Lift 2 needs either normal operation or an emergency card with trips remaining.

Inspecting rooms helps you find the cabinet clues. Other items are used for the rescues, lift repair and train preparation. The game ends in defeat if energy or time reaches zero before the mission is completed.

## Source files

Headers are in `include/`, and the implementation files are in `src/core/`.

| File | Purpose |
| --- | --- |
| `main_core.cpp` | Starts the program, loads the input files and handles the opening menu |
| `level.cpp` | Reads the building and initial state, provides room and entity names, and validates the starting room |
| `physics.cpp` | Checks movement connections, manages inventory and updates resources |
| `switches.cpp` | Handles conditions for doors, lifts, rescues and the cabinet |
| `simulator.cpp` | Runs the game loop and processes the player's actions |
| `logger.cpp` | Saves and loads game state and writes the final report |
| `viewer_iface_core.cpp` | Displays the dashboard, rooms, map and objectives |
| `util.cpp` | Provides shared input, string and formatting helpers |

`include/config.h` contains resource limits, action costs and array capacities. `include/state.h` defines the symbols and objective identifiers used across the program.

The game state uses primitive variables and fixed-size arrays for the inventory, room contents, connections and objective flags. The gameplay code does not explicitly allocate memory with `new` or `delete`.

## Input and output files

| Location | Contents |
| --- | --- |
| `data/building.txt` | Building layout and room entities |
| `data/initial-state.txt` | Starting resources and initial state settings |
| `data/test_invalid.txt` | invalid input for tesing |
| `data/test_resume.txt` | input test for resuming and resuming |
| `data/test_save.txt` | input test for saving |
| `data/test_win.txt` | input test for saving |
| `out/savegame.txt` | The saved game snapshot |
| `out/game_summary.txt` | The result, resources, score and objective checklist from a completed game |
| `docs/` | Project diagrams and screenshots |

The game uses one save slot. Saving again replaces the previous snapshot. A save includes your location, resources, inventory, objectives, emergency trips and remaining room contents.

The original implementation also saves the final state when a game ends. Copy `out/savegame.txt` elsewhere before running tests if you want to keep an earlier save.

## Testing

The test files supply the same inputs you would normally type at the keyboard. Run them from the project folder using a Bash terminal:

```bash
./last_train < data/test_win.txt
./last_train < data/test_invalid.txt
```

These cover a winning route, invalid actions and a losing run. To test saving and resuming, run these in order:

```bash
./last_train < data/test_save.txt
./last_train < data/test_resume.txt
```

To keep a record of a run:

```bash
./last_train < data/test_lose.txt > out/test_lose_output.txt
```

The game has no random events. To check that the same starting state and commands produce the same result, run the new-game winning test twice and compare both the console output and summary:

```bash
./last_train < data/test_win.txt > out/run1.txt
cp out/game_summary.txt out/summary1.txt
./last_train < data/test_win.txt > out/run2.txt
diff out/run1.txt out/run2.txt
diff out/summary1.txt out/game_summary.txt
```

If `diff` prints nothing, the compared files are identical. Keep the map, initial state and program settings unchanged between the two runs.
