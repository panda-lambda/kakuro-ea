# Kakuro CLI - Command-Line Solver and Generator

This is the Qt-free command-line version of the Kakuro solver, extracted for EA development.

## What Was Done

The Qt GUI overhead has been removed and the core solver logic extracted into standalone C++ files:

### New Files Created

1. **kakuro_core.h / kakuro_core.cpp** (~1800 lines)
   - Core `KakuroBoard` class with solver and generator
   - No Qt dependencies - uses standard C++ (`std::vector`, `std::string`)
   - Contains all constraint propagation strategies
   - Includes `countSolutions()` method for uniqueness checking (critical for EA fitness)

2. **kakuro_io.h / kakuro_io.cpp** (~300 lines)
   - KAKString format parser/serializer
   - File I/O operations
   - No Qt dependencies

3. **main_cli.cpp** (~200 lines)
   - Simple command-line interface
   - Three commands: `solve`, `generate`, `check`

4. **Makefile**
   - Standard C++ build system (no qmake needed)

5. **This README**

### Original Qt Files (Untouched)

All the original Qt GUI files remain intact:
- mainwindow.{h,cpp}
- puzzleboard.{h,cpp}
- cell.{h,cpp}
- combohelperdialog.{h,cpp}
- main.cpp
- kakuro.pro
- resources.qrc
- res/ folder

## Building

```bash
# Option 1: Using Make
make

# Option 2: Manual compilation
g++ -std=c++11 -O2 -Wall main_cli.cpp kakuro_core.cpp kakuro_io.cpp -o kakuro

# On Windows with MSVC:
cl /EHsc /std:c++11 /O2 main_cli.cpp kakuro_core.cpp kakuro_io.cpp /Fe:kakuro.exe
```

## Usage

### Generate a Board
```bash
./kakuro generate 5 5 board.kak
```
Generates a 5x5 Kakuro board with a unique solution and saves it to `board.kak`.

### Solve a Board
```bash
./kakuro solve puzzle.kak solution.kak
```
Loads `puzzle.kak`, solves it, and saves the solution to `solution.kak`.

### Check for Unique Solution
```bash
./kakuro check puzzle.kak
```
Verifies that the puzzle has exactly one solution (important for EA fitness evaluation).

## For EA Development

The key components you'll need:

### 1. Board Representation
```cpp
#include "kakuro_core.h"

KakuroBoard board(rows, cols);
// Access cells: board.getCell(row, col)
// Each cell has: type, value, notes[], downClue, rightClue, etc.
```

### 2. Solution Counting (For Fitness Function)
```cpp
// Count solutions (stops at maxCount for efficiency)
int numSolutions = board.countSolutions(2);

if (numSolutions == 1) {
    // Valid puzzle with unique solution - good fitness!
}
```

### 3. Board Generation
```cpp
// The existing generator already creates boards with unique solutions
bool success = board.generateBoard(rows, cols);
```

### 4. Solver
```cpp
// Solve a board
bool solved = board.solve(true);  // true = use brute force if needed
```

### 5. I/O Operations
```cpp
#include "kakuro_io.h"

// Save board
KakuroIO::saveToFile(board, "myboard.kak");

// Load board
KakuroBoard board(1, 1);
KakuroIO::loadFromFile(board, "myboard.kak");
```

## Next Steps for EA Implementation

You mentioned you'll implement the EA yourself. Here's what you'll need:

1. **Chromosome Representation**
   - Decide how to encode a Kakuro board as a chromosome
   - Direct encoding: Store the full board state
   - Parametric encoding: Store generation parameters

2. **Fitness Function**
   - CRITICAL: Use `board.countSolutions(2)` to verify exactly 1 solution
   - Optional: Add difficulty metrics (solve time, logical steps needed)

3. **EA Operators**
   - **Crossover**: Swap regions between two parent boards
   - **Mutation**: Modify clue values, toggle clue positions
   - **Selection**: Tournament, roulette wheel, etc.

4. **Population Management**
   - Initialize population using `generateBoard()` or random boards
   - Evolve over generations
   - Use elitism to preserve best boards

## KAKString Format

The file format is simple text:

```
5x5 50 - 12/0 3/0 0/11 0 0n123 0/4 3 1f t00:01:15
```

- `5x5`: Board dimensions
- `50`: Cell size (pixels, for GUI - not used in CLI)
- `-`: Empty clue cell
- `12/0`: Clue cell (down=12, right=0)
- `0`: Empty non-clue cell
- `0n123`: Empty cell with notes 1,2,3
- `1f`: Fixed value 1
- `t00:01:15`: Timer (hours:minutes:seconds)

## Testing

```bash
# Generate a test board
make test-generate

# Solve it
make test-solve

# Check it has unique solution
make test-check
```

## Compilation Notes

- Requires C++11 or later
- No external dependencies beyond standard library
- Compiles on Linux, macOS, Windows (with appropriate compiler)
- ~2300 lines of code total (vs ~3800 with Qt GUI)

## What Wasn't Removed

The original Qt GUI code is still present and functional. You can still:
- Build the Qt version with `qmake kakuro.pro && make`
- Use the GUI for manual testing
- Compare CLI solver with GUI solver

The CLI version is completely independent - you can use it for EA development without touching the Qt code at all.

## Documentation

See [CLAUDE.md](CLAUDE.md) for complete architecture documentation, including:
- Detailed solver algorithm descriptions
- KAKString format specification
- Evolutionary algorithm design considerations
- Links to GA/ES educational materials in `slides/`
