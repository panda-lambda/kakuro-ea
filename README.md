# Kakuro CLI - Evolutionary Algorithm Development

Command-line Kakuro solver and generator, extracted and cleaned for EA-based board generation research.

## Overview

This repository contains a standalone C++ implementation of a Kakuro puzzle solver and generator. The Qt GUI has been removed to provide a clean codebase for implementing evolutionary algorithms to generate Kakuro boards with exactly one solution.

**Kakuro** is a Japanese puzzle game similar to Sudoku - a mathematical crossword puzzle. The goal is to fill cells with digits 1-9 (no duplicates in a group) so that each group sums to its clue value.

## Features

- **Constraint Satisfaction Solver** - 8+ propagation strategies with smart backtracking
- **Board Generator** - Creates valid Kakuro boards with unique solutions
- **Solution Counting** - Verify puzzles have exactly one solution (critical for EA fitness)
- **KAKString I/O** - Simple text-based board format
- **No Dependencies** - Pure C++11, no Qt or external libraries

## Building

### Windows (MinGW)
```bash
"C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" -std=c++11 -O2 -Wall -Wextra main_cli.cpp kakuro_core.cpp kakuro_io.cpp -o kakuro.exe
```

### Linux/macOS
```bash
g++ -std=c++11 -O2 -Wall -Wextra main_cli.cpp kakuro_core.cpp kakuro_io.cpp -o kakuro

# Or use make
make
```

## Usage

### Generate a Board
```bash
./kakuro generate 5 5 board.kak
```
Creates a 5×5 board with a unique solution.

### Solve a Puzzle
```bash
./kakuro solve puzzle.kak solution.kak
```

### Check Uniqueness
```bash
./kakuro check puzzle.kak
```
Verifies the puzzle has exactly one solution.

## Project Structure

```
kakuro/
├── kakuro_core.{h,cpp}   # Core board class and solver (~1800 lines)
├── kakuro_io.{h,cpp}     # KAKString format I/O (~300 lines)
├── main_cli.cpp          # Command-line interface (~200 lines)
├── common.h              # Shared type definitions
├── Makefile              # Build configuration
```

## For EA Development

The codebase is ready for implementing evolutionary algorithms:

### Key Classes

**KakuroBoard** - Main board representation
```cpp
#include "kakuro_core.h"

KakuroBoard board(rows, cols);
board.generateBoard(rows, cols);        // Generate initial board
int solutions = board.countSolutions(2); // Count solutions (fitness!)
bool solved = board.solve(true);        // Solve the board
```

### Critical Method for Fitness Function

```cpp
// Returns number of solutions (stops at maxCount for efficiency)
int numSolutions = board.countSolutions(2);

if (numSolutions == 1) {
    // Valid puzzle with unique solution ✓
    fitness = high_value;
} else {
    // Invalid - no solution or multiple solutions
    fitness = 0;
}
```

### Board Access

```cpp
// Access individual cells
KakuroCell& cell = board.getCell(row, col);

// Cell properties:
cell.type           // CLUE or NONCLUE
cell.value          // Current value (0-9)
cell.downClue       // Sum constraint (down)
cell.rightClue      // Sum constraint (right)
cell.notes[1-9]     // Candidate digits
```

### I/O Operations

```cpp
#include "kakuro_io.h"

// Save/load boards
KakuroIO::saveToFile(board, "myboard.kak");
KakuroIO::loadFromFile(board, "puzzle.kak");
```

## EA Implementation Roadmap

1. **Chromosome Representation**
   - Direct encoding: Store complete board state
   - Or parametric encoding: Store generation parameters

2. **Fitness Function** (CRITICAL)
   - Use `countSolutions(2)` to verify exactly 1 solution
   - Optional: Add difficulty metrics

3. **Genetic Operators**
   - **Crossover**: Swap rectangular regions between boards
   - **Mutation**: Modify clue values, toggle clue positions
   - **Selection**: Tournament, roulette wheel, ranking

4. **Population Management**
   - Initialize using `generateBoard()` or random boards
   - Evolve over generations
   - Use elitism to preserve best solutions


## KAKString Format

Simple text format for board serialization:

```
5x5 50 - 12/0 3/0 0/11 0 0n123 0/4 3 1f t00:01:15
```

- `5x5` - Board dimensions
- `50` - Cell size (legacy, ignored in CLI)
- `-` - Empty clue cell
- `12/0` - Clue cell (down=12, right=0)
- `0` - Empty playable cell
- `0n123` - Empty cell with notes 1,2,3
- `3` - Cell with value 3
- `1f` - Fixed value (cannot be edited)
- `t00:01:15` - Timer (optional)

## Requirements

- C++11 or later
- Standard library only (no external dependencies)
- ~2300 lines of code total

## License

This project is derived from [Kakuro by PaperMountainStudio](https://github.com/PaperMountainStudio/Kakuro).

- **Original work**: Copyright © 2016 PaperMountainStudio
- **License**: GNU General Public License v2.0 (see [LICENSE.txt](LICENSE.txt))

### What Changed

- Removed Qt GUI dependencies
- Extracted core solver logic to standalone C++ library
- Added comprehensive EA architecture documentation
- Designed backward generation approach for unique puzzle creation

All modifications are released under the same GPL v2 license as the original work.
