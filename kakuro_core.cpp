/*
 * kakuro_core.cpp
 *
 * Core Kakuro board representation and solver logic extracted from
 * the original Qt-based application. This version removes all Qt
 * dependencies to create a standalone C++ solver/generator library.
 */

#include "kakuro_core.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <vector>
#include <cstring>
#include <functional>

// Constructor
KakuroBoard::KakuroBoard(int rows, int cols) : rows(rows), cols(cols) {
    std::srand(std::time(nullptr));

    // Initialize sumInNumCombo table
    initSumInNumCombos();

    // Create cell array
    makeNewCellArray(rows, cols);
}

// Destructor
KakuroBoard::~KakuroBoard() {
    // std::vector automatically cleans up
}

// Initialize the combination lookup table
void KakuroBoard::initSumInNumCombos() {
    bool done;
    int summy;

    for (int NUM = 0; NUM <= 9; NUM++) {
        for (int SUM = 0; SUM <= 45; SUM++) {
            if (NUM == 0 || SUM == 0)
                continue;

            if (9*NUM < SUM)
                continue;
            if (NUM > SUM)
                continue;

            // digits will hold 1, 2, .. , NUM
            // and will always be ascending order.
            // We will count up, carrying over when necessary.
            // This guarantees check of each combo
            // of NUM size with digits 1-9,
            // with the added ease of no repeat digits
            std::vector<int> digits;
            for (int i = 1; i <= NUM; i++) {
                digits.push_back(i);
            }
            // Decrease last digit because we will
            // increase it at the start of the while loop
            digits[NUM-1]--;

            done = false;
            while (!done) {

                // PHASE ONE
                // Increase to the next combo-set, with carry if needed

                // Get safe digit to increase
                int index = (NUM-1);
                while (index >= 0 && digits[index] >= 9-((NUM-1)-index)) {
                    index--;
                }
                // If there was no safe digit,
                // we've hit every combination and can break
                if (index < 0) {
                    done = true;
                    break;
                }
                // Increase the digit
                digits[index]++;
                // Put the rest of the set in increasing order
                for (int i = index+1; i < NUM; i++) {
                    digits[i] = digits[i-1]+1;
                }


                // Phase TWO
                // Check if it's a valid combo-set

                // Get sum of all of digits
                summy = 0;
                for (int i = 0; i < int(digits.size()); i++) {
                    summy += digits[i];
                }

                // If it's correct,
                if (summy == SUM) {
                    // ..add to final vector, if it's unique

                    bool dup = false;
                    // For every set already found that solves SUM in NUM
                    for (int i = 0; i < int(sumInNumCombo[SUM][NUM].size()); i++) {
                        // If the sets aren't the same size, they're not the same
                        if (sumInNumCombo[SUM][NUM][i].size() != digits.size()) {
                            continue;
                        }
                        // Check each number in the set and digits,
                        // and if they're different, they're different sets
                        for (int j = 0; j < int(digits.size()); j++) {
                            if (sumInNumCombo[SUM][NUM][i][j] != digits[j]) {
                                dup = false;
                                break;
                            }
                        }
                        if (!dup) break;
                    }

                    // Made it this far?
                    // It's a new combo-set, so add it to final vector
                    if (!dup) {
                        sumInNumCombo[SUM][NUM].push_back(digits);
                    }
                }

            } // end while(!done)
        } // end for SUM
    } // end for NUM

    for (int NUM = 0; NUM <= 9; NUM++) {
        for (int SUM = 0; SUM <= 45; SUM++) {
            sumInNumIsUnique[SUM][NUM] = (sumInNumCombo[SUM][NUM].size() == 1);
        }
    }
}

// Create a new cell array with given dimensions
void KakuroBoard::makeNewCellArray(int newRows, int newCols) {
    rows = newRows;
    cols = newCols;

    cells.clear();
    cells.resize(rows);
    for (int r = 0; r < rows; r++) {
        cells[r].resize(cols);
    }
}

// Clear board (remove all values but keep clues)
void KakuroBoard::clearBoard() {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].fixed)
                continue;

            cells[r][c].value = 0;
            for (int i = 0; i < 10; i++) {
                cells[r][c].notes[i] = false;
            }
        }
    }
}

// Reset board (clear everything)
void KakuroBoard::resetBoard() {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            cells[r][c] = KakuroCell();
        }
    }
}

// Get cell reference
KakuroCell& KakuroBoard::getCell(int row, int col) {
    return cells[row][col];
}

const KakuroCell& KakuroBoard::getCell(int row, int col) const {
    return cells[row][col];
}

// Main solve function
bool KakuroBoard::solve(bool useBruteForce) {
    clearBoard();
    giveMetaKnowledgeToCells();
    writeNotesFromIntersections();
    removeNotesFixedValues();

    bool solved;
    // Do as much as we can with logic
    solved = logicSolve(false);

    // Smart bruteforce
    if (!solved && useBruteForce) {
        solved |= smartBruteForceSolve();
    }

    return solved;
}

// Logic-based solver
bool KakuroBoard::logicSolve(bool lazy) {
    if (!hasEmptyCells()) {
        return checkSolved();
    }

    do {
        do {
            do {
                do {
                    do {
                        do {
                            do {
                            } while (writeCellsWithOneNoteAndRemoveDupNotes());
                        } while (adjustNotesByLogicalRange());
                    } while (updateClueCellCombos());
                } while (solveUniquesWithOneEmpty());
            } while (!lazy && solveCellsWithNecessaryValue());
        } while (!lazy && removeExtraNotesFromUniques());
    } while (!lazy && removeNotesNotInPossibleCombos());

    return checkSolved();
}

// Smart brute-force backtracking solver
bool KakuroBoard::smartBruteForceSolve() {
    if (!hasEmptyCells()) {
        return checkSolved();
    }

    CellPos cell;
    cell.row = -1;
    cell.col = -1;

    // Pick empty nonclue cell with lowest number of notes
    int noteCount, minNotes = 10;
    bool lowest = false;
    for (int r = 0; r < rows; r++) {
        if (lowest) break;
        for (int c = 0; c < cols; c++) {
            if (lowest) break;
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].value != 0)
                continue;

            noteCount = 0;
            for (int i = 1; i < 10; i++) {
                if (cells[r][c].notes[i]) {
                    noteCount++;
                    if (noteCount > minNotes)
                        break;
                }
            }
            if (noteCount < minNotes) {
                minNotes = noteCount;
                // Save the cell
                cell.row = r;
                cell.col = c;
                // Can't get a lower number of notes, so stop
                if (minNotes == 0) {
                    lowest = true;
                    return false;
                }
            }
        }
    }

    // Save board state
    std::vector<CellInfo> savedCellInfo = getCellsInfo();

    // Loop through the notes of the cell we picked
    for (int i = 1; i < 10; i++) {
        if (!cells[cell.row][cell.col].notes[i])
            continue;

        // Try a note on the cell we picked
        setCellValueAndEraseNeighborNoteDups(cell, i);

        // Attempt to solve
        bool solved = false;
        solved |= logicSolve(true);
        solved |= smartBruteForceSolve();
        if (solved) return true;

        // Undo the previous brute force, since it didn't work
        setCellsInfo(savedCellInfo);
    }

    return false;
}

// Count solutions (for generator to ensure uniqueness)
int KakuroBoard::smartBruteForceSolveCount(int& count, int maxCount) {
    if (!hasEmptyCells()) {
        if (checkSolved()) {
            count++;
        }
        return count;
    }

    if (count >= maxCount)
        return count;

    CellPos cell;
    cell.row = -1;
    cell.col = -1;

    // Pick empty nonclue cell with lowest number of notes
    int noteCount, minNotes = 10;
    bool lowest = false;
    for (int r = 0; r < rows; r++) {
        if (lowest) break;
        for (int c = 0; c < cols; c++) {
            if (lowest) break;
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].value != 0)
                continue;

            noteCount = 0;
            for (int i = 1; i < 10; i++) {
                if (cells[r][c].notes[i]) {
                    noteCount++;
                    if (noteCount > minNotes)
                        break;
                }
            }
            if (noteCount < minNotes) {
                minNotes = noteCount;
                cell.row = r;
                cell.col = c;
                if (minNotes == 0) {
                    lowest = true;
                    return count;
                }
            }
        }
    }

    // Save board state
    std::vector<CellInfo> savedCellInfo = getCellsInfo();

    // Loop through the notes of the cell we picked
    for (int i = 1; i < 10; i++) {
        if (!cells[cell.row][cell.col].notes[i])
            continue;

        // Try a note on the cell we picked
        setCellValueAndEraseNeighborNoteDups(cell, i);

        // Attempt to solve
        logicSolve(true);
        smartBruteForceSolveCount(count, maxCount);

        if (count >= maxCount) {
            setCellsInfo(savedCellInfo);
            return count;
        }

        // Undo the previous brute force
        setCellsInfo(savedCellInfo);
    }

    return count;
}

int KakuroBoard::countSolutions(int maxCount) {
    // Save current state
    std::vector<CellInfo> savedState = getCellsInfo();

    clearBoard();
    giveMetaKnowledgeToCells();
    writeNotesFromIntersections();
    removeNotesFixedValues();

    int count = 0;
    smartBruteForceSolveCount(count, maxCount);

    // Restore state
    setCellsInfo(savedState);

    return count;
}

// Check if board is solved correctly
bool KakuroBoard::checkSolved() const {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE) {
                if (cells[r][c].value == 0) {
                    return false;
                }
                continue;
            }

            int dClue = cells[r][c].downClue;
            int rClue = cells[r][c].rightClue;

            // Check down sum
            if (dClue && getValidDownSumFromCell({ r, c }) != dClue) {
                return false;
            }
            // Check right sum
            if (rClue && getValidRightSumFromCell({ r, c }) != rClue) {
                return false;
            }
        }
    }

    return true;
}

// Update combination possibilities for clue cells
bool KakuroBoard::updateClueCellCombos() {
    bool changed = false;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE)
                continue;
            if (cells[r][c].rightClue == 0 &&
                    cells[r][c].downClue == 0)
                continue;

            std::vector<std::vector<int>> rCombos = cells[r][c].rightCombos;
            std::vector<std::vector<int>> dCombos = cells[r][c].downCombos;

            // If a cell in this group is solved,
            // delete the combos that don't include the solved number
            // Right clue
            for (int c2 = c+1; c2 < cols; c2++) {
                if (cells[r][c2].type == CLUE)
                    break;
                int v = cells[r][c2].value;
                if (v == 0) continue;
                for (int i = 0; i < int(rCombos.size()); i++) {
                    bool found = false;
                    for (int j = 0; j < int(rCombos[i].size()); j++) {
                        if (rCombos[i][j] == v) {
                            found = true;
                            break;
                        }
                        if (rCombos[i][j] > v) {
                            break;
                        }
                    }
                    if (!found) {
                        rCombos.erase(rCombos.begin()+i);
                        i--;
                        changed = true;
                    }
                }
            }
            // Down clue
            for (int r2 = r+1; r2 < rows; r2++) {
                if (cells[r2][c].type == CLUE)
                    break;
                int v = cells[r2][c].value;
                if (v == 0) continue;
                for (int i = 0; i < int(dCombos.size()); i++) {
                    bool found = false;
                    for (int j = 0; j < int(dCombos[i].size()); j++) {
                        if (dCombos[i][j] == v) {
                            found = true;
                            break;
                        }
                        if (dCombos[i][j] > v) {
                            break;
                        }
                    }
                    if (!found) {
                        dCombos.erase(dCombos.begin()+i);
                        i--;
                        changed = true;
                    }
                }
            }

            // Delete combos that don't contain any of the cells notes
            // Right clue
            for (int c2 = c+1; c2 < cols; c2++) {
                if (cells[r][c2].type == CLUE)
                    break;
                if (cells[r][c2].value)
                    continue;

                // Get all of the notes for this cell
                std::vector<int> cellsNotes;
                for (int i = 1; i < 10; i++) {
                    if (cells[r][c2].notes[i]) {
                        cellsNotes.push_back(i);
                    }
                }

                // If the combo doesn't have any of this cells notes,
                // it's not possible, so remove it
                bool hasAnyOfCellsNotes = false;
                // For all combos,
                for (int i = 0; i < int(rCombos.size()); i++) {
                    // Check that at least one note is in the current combo
                    hasAnyOfCellsNotes = false;
                    for (int n = 0; n < int(cellsNotes.size()); n++) {
                        // For all numbers in the combo..
                        for (int j = 0; j < int(rCombos[i].size()); j++) {
                            // it has this note
                            if (rCombos[i][j] == cellsNotes[n]) {
                                hasAnyOfCellsNotes = true;
                                break;
                            }
                            // it didn't have this note
                            if (rCombos[i][j] > cellsNotes[n])
                                break;
                        }
                        if (hasAnyOfCellsNotes) break;
                    }
                    // If not, delete the combo
                    if (!hasAnyOfCellsNotes) {
                        rCombos.erase(rCombos.begin()+i);
                        i--;
                        changed = true;
                    }
                }
            }
            // Down clue
            for (int r2 = r+1; r2 < rows; r2++) {
                if (cells[r2][c].type == CLUE)
                    break;
                if (cells[r2][c].value)
                    continue;

                // Get all of the notes for this cell
                std::vector<int> cellsNotes;
                for (int i = 1; i < 10; i++) {
                    if (cells[r2][c].notes[i]) {
                        cellsNotes.push_back(i);
                    }
                }

                // If the combo doesn't have any of this cells notes,
                // it's not possible, so remove it
                bool hasAnyOfCellsNotes = false;
                // For all combos,
                for (int i = 0; i < int(dCombos.size()); i++) {
                    // Check that at least one note is in the current combo
                    hasAnyOfCellsNotes = false;
                    for (int n = 0; n < int(cellsNotes.size()); n++) {
                        // For all numbers in the combo..
                        for (int j = 0; j < int(dCombos[i].size()); j++) {
                            // it has this note
                            if (dCombos[i][j] == cellsNotes[n]) {
                                hasAnyOfCellsNotes = true;
                                break;
                            }
                            // it didn't have this note
                            if (dCombos[i][j] > cellsNotes[n])
                                break;
                        }
                        if (hasAnyOfCellsNotes) break;
                    }
                    // If not, delete the combo
                    if (!hasAnyOfCellsNotes) {
                        dCombos.erase(dCombos.begin()+i);
                        i--;
                        changed = true;
                    }
                }
            }

            // Set combos
            cells[r][c].rightCombos = rCombos;
            cells[r][c].downCombos = dCombos;
        }
    }

    return changed;
}

// Write notes based on intersection of down and right combo possibilities
bool KakuroBoard::writeNotesFromIntersections() {
    bool changed = false;

    bool* possNotes;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].fixed)
                continue;

            possNotes = getIntersectNotesForCell({r, c});

            for (int i = 1; i < 10; i++) {
                if (possNotes[i] != cells[r][c].notes[i]) {
                    changed = true;
                }
                cells[r][c].notes[i] = possNotes[i];
            }

            delete [] possNotes;
        }
    }

    return changed;
}

// Remove notes for fixed values from neighbors
void KakuroBoard::removeNotesFixedValues() {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].fixed) {
                setCellValueAndEraseNeighborNoteDups({ r, c }, cells[r][c].value);
            }
        }
    }
}

// Write cells that have only one note and remove duplicate notes
bool KakuroBoard::writeCellsWithOneNoteAndRemoveDupNotes() {
    bool changed = false;
    int noteCount, val;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].value)
                continue;

            noteCount = 0;
            for (int i = 1; i < 10; i++) {
                if (cells[r][c].notes[i]) {
                    noteCount++;
                    val = i;
                    if (noteCount > 1)
                        break;
                }
            }
            // Only one note
            if (noteCount == 1) {
                // Set the cells value
                setCellValueAndEraseNeighborNoteDups({r, c}, val);
                changed = true;
            }
        }
    }
    return changed;
}

// Adjust notes by logical range
bool KakuroBoard::adjustNotesByLogicalRange() {
    bool changed = false;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE)
                continue;
            if (cells[r][c].downClue == 0
                    && cells[r][c].rightClue == 0)
                continue;

            // For every unsolved nonclue cell this clue cell has,
            // remove all notes less than
            // the clue - (sum of its row/col neighbors max notes),
            // and all notes higher than
            // the clue - (sum of its row/col neighbors min notes)

            // Row / right clue
            // Get min and max notes for each cell
            int maxNoteSum = 0, minNoteSum = 0;
            std::vector<int> minNotes, maxNotes;
            int cellMin, cellMax;

            if (cells[r][c].rightClue) {
                for (int c2 = c+1; c2 < cols; c2++) {
                    if (cells[r][c2].type == CLUE)
                        break;
                    minNotes.push_back(getMinNoteForCell({r, c2}));
                    maxNotes.push_back(getMaxNoteForCell({r, c2}));
                }
                for (int i = 0; i < int(minNotes.size()); i++) {
                    minNoteSum += minNotes[i];
                }
                for (int i = 0; i < int(maxNotes.size()); i++) {
                    maxNoteSum += maxNotes[i];
                }

                // For each unsolved cell (for right clue),
                // delete the notes not in the logical range
                for (int c2 = c+1; c2 < cols; c2++) {
                    if (cells[r][c2].type == CLUE)
                        break;
                    if (cells[r][c2].value)
                        continue;
                    cellMin = cells[r][c].rightClue
                            - (maxNoteSum - maxNotes[c2 - (c+1)]);
                    cellMax = cells[r][c].rightClue
                            - (minNoteSum - minNotes[c2 - (c+1)]);

                    // Remove the notes too low
                    for (int i = cellMin-1; i > 0; i--) {
                        if (i > 9) i = 9;
                        if (cells[r][c2].notes[i]) {
                            cells[r][c2].notes[i] = false;
                            changed = true;
                        }
                    }
                    // Remove the notes too high
                    for (int i = cellMax+1; i < 10; i++) {
                        if (i < 1) i = 1;
                        if (cells[r][c2].notes[i]) {
                            cells[r][c2].notes[i] = false;
                            changed = true;
                        }
                    }
                }
            }

            if (cells[r][c].downClue) {
                // Column / down clue
                // Get min and max notes for each cell
                maxNoteSum = minNoteSum = 0;
                minNotes.clear();
                maxNotes.clear();
                for (int r2 = r+1; r2 < rows; r2++) {
                    if (cells[r2][c].type == CLUE)
                        break;
                    minNotes.push_back(getMinNoteForCell({r2, c}));
                    maxNotes.push_back(getMaxNoteForCell({r2, c}));
                }
                for (int i = 0; i < int(minNotes.size()); i++) {
                    minNoteSum += minNotes[i];
                }
                for (int i = 0; i < int(maxNotes.size()); i++) {
                    maxNoteSum += maxNotes[i];
                }

                // For each unsolved cell (for down clue),
                // delete the notes not in the logical range
                for (int r2 = r+1; r2 < rows; r2++) {
                    if (cells[r2][c].type == CLUE)
                        break;
                    if (cells[r2][c].value)
                        continue;
                    cellMin = cells[r][c].downClue
                            - (maxNoteSum - maxNotes[r2 - (r+1)]);
                    cellMax = cells[r][c].downClue
                            - (minNoteSum - minNotes[r2 - (r+1)]);

                    // Remove the notes too low
                    for (int i = cellMin-1; i > 0; i--) {
                        if (i > 9) i = 9;
                        if (cells[r2][c].notes[i]) {
                            cells[r2][c].notes[i] = false;
                            changed = true;
                        }
                    }
                    // Remove the notes too high
                    for (int i = cellMax+1; i < 10; i++) {
                        if (i < 1) i = 1;
                        if (cells[r2][c].notes[i]) {
                            cells[r2][c].notes[i] = false;
                            changed = true;
                        }
                    }
                }
            }
        }
    }

    return changed;
}

// Solve uniques with one empty cell
bool KakuroBoard::solveUniquesWithOneEmpty() {
    bool changed = false;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE)
                continue;
            if (cells[r][c].downClue == 0 &&
                    cells[r][c].rightClue == 0)
                continue;

            // Down
            std::vector<std::vector<int>> dCombos = cells[r][c].downCombos;
            // Is there only one combo to solve this clue?
            if (dCombos.size() == 1) {
                // Get all the nums we need
                std::vector<int> numsLeft = dCombos[0];

                CellPos unsolvedCell = { -1, -1 };
                for (int r2 = r+1; r2 < rows; r2++) {
                    if (cells[r2][c].type == CLUE)
                        break;
                    int v = cells[r2][c].value;
                    // Solved nonclue
                    if (v) {
                        // Remove this num from our list
                        auto it = std::find(numsLeft.begin(), numsLeft.end(), v);
                        if (it != numsLeft.end()) {
                            numsLeft.erase(it);
                        }
                    }
                    else {
                        // Break on second empty cell
                        if (unsolvedCell.row != -1 ||
                                unsolvedCell.col != -1)
                            break;
                        // Save location of empty cell
                        unsolvedCell = { r2, c };
                    }
                }

                // Set if there was only a single empty cell
                if (numsLeft.size() == 1 && unsolvedCell.row != -1 && unsolvedCell.col != -1) {
                    setCellValueAndEraseNeighborNoteDups(unsolvedCell, numsLeft[0]);
                    changed = true;
                }
            }

            // Right
            std::vector<std::vector<int>> rCombos = cells[r][c].rightCombos;
            // Is there only one combo to solve this clue?
            if (rCombos.size() == 1) {
                // Get all the nums we need
                std::vector<int> numsLeft = rCombos[0];

                CellPos unsolvedCell = { -1, -1 };
                for (int c2 = c+1; c2 < cols; c2++) {
                    if (cells[r][c2].type == CLUE)
                        break;
                    int v = cells[r][c2].value;
                    // Solved nonclue
                    if (v) {
                        // Remove this num from our list
                        auto it = std::find(numsLeft.begin(), numsLeft.end(), v);
                        if (it != numsLeft.end()) {
                            numsLeft.erase(it);
                        }
                    }
                    else {
                        // Break on second empty cell
                        if (unsolvedCell.row != -1 ||
                                unsolvedCell.col != -1)
                            break;
                        // Save location of empty cell
                        unsolvedCell = { r, c2 };
                    }
                }

                // Set if there was only a single empty cell
                if (numsLeft.size() == 1 && unsolvedCell.row != -1 && unsolvedCell.col != -1) {
                    setCellValueAndEraseNeighborNoteDups(unsolvedCell, numsLeft[0]);
                    changed = true;
                }
            }
        }
    }

    return changed;
}

// Remove extra notes from uniques
bool KakuroBoard::removeExtraNotesFromUniques() {
    bool changed = false;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE)
                continue;
            if (cells[r][c].downClue == 0 &&
                    cells[r][c].rightClue == 0)
                continue;

            std::vector<std::vector<int>> cellNotes;

            // Right clue
            std::vector<std::vector<int>> rCombos = cells[r][c].rightCombos;
            // Is there only one possible combo?
            if (rCombos.size() == 1) {
                // Get all of the notes for every cell
                for (int c2 = c + 1; c2 < cols; c2++) {
                    if (cells[r][c2].type == CLUE)
                        break;
                    cellNotes.push_back(std::vector<int>());
                    for (int i = 1; i < 10; i++) {
                        if (cells[r][c2].notes[i]) {
                            cellNotes[c2 - (c+1)].push_back(i);
                        }
                    }
                }

                // If there was ever a case where there were N
                // cells with ONLY the same N notes, we can safely
                // remove those notes from other cells
                int count = 0;
                for (int i = 0; i < int(cellNotes.size()); i++) {
                    count = 0;
                    // Count times these notes match another cells notes
                    for (int j = 0; j < int(cellNotes.size()); j++) {
                        if (cellNotes[i] == cellNotes[j]) {
                            count++;
                        }
                    }
                    // If there were the same number of matching cells
                    // as there are notes on the cells
                    if (count > 1 && count == int(cellNotes[i].size())) {
                        // Remove those notes from other cells
                        for (int c2 = c + 1; c2 < cols; c2++) {
                            if (cells[r][c2].type == CLUE)
                                break;
                            if (cellNotes[c2 - (c+1)] != cellNotes[i]) {
                                for (int n = 0; n < int(cellNotes[i].size()); n++) {
                                    if (cells[r][c2].notes[cellNotes[i][n]]) {
                                        cells[r][c2].notes[cellNotes[i][n]] = false;
                                        changed = true;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Down clue
            std::vector<std::vector<int>> dCombos = cells[r][c].downCombos;
            // Is there only one possible combo?
            if (dCombos.size() == 1) {
                cellNotes.clear();
                // Down clue
                // Get all of the notes for every cell
                for (int r2 = r + 1; r2 < rows; r2++) {
                    if (cells[r2][c].type == CLUE)
                        break;
                    cellNotes.push_back(std::vector<int>());
                    for (int i = 1; i < 10; i++) {
                        if (cells[r2][c].notes[i]) {
                            cellNotes[r2 - (r+1)].push_back(i);
                        }
                    }
                }

                // If there was ever a case where there were N
                // cells with ONLY the same N notes, we can safely
                // remove those notes from other cells
                int count = 0;
                for (int i = 0; i < int(cellNotes.size()); i++) {
                    count = 0;
                    // Count times these notes match another cells notes
                    for (int j = 0; j < int(cellNotes.size()); j++) {
                        if (cellNotes[i] == cellNotes[j]) {
                            count++;
                        }
                    }
                    // If there were the same number of matching cells
                    // as there are notes on the cells
                    if (count > 1 && count == int(cellNotes[i].size())) {
                        // Remove those notes from other cells
                        for (int r2 = r + 1; r2 < rows; r2++) {
                            if (cells[r2][c].type == CLUE)
                                break;
                            if (cellNotes[r2 - (r+1)] != cellNotes[i]) {
                                for (int n = 0; n < int(cellNotes[i].size()); n++) {
                                    if (cells[r2][c].notes[cellNotes[i][n]]) {
                                        cells[r2][c].notes[cellNotes[i][n]] = false;
                                        changed = true;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return changed;
}

// Solve cells with necessary values
bool KakuroBoard::solveCellsWithNecessaryValue() {
    bool changed = false;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE)
                continue;
            if (cells[r][c].downClue == 0 &&
                    cells[r][c].rightClue == 0)
                continue;

            std::vector<bool> necessary(10, true);
            int timesSeen[10];
            CellPos cell[10];

            // Right clue
            if (cells[r][c].rightClue) {
                std::vector<std::vector<int>> rCombos = cells[r][c].rightCombos;

                // Figure out which numbers are in every combo
                // For every number,
                for (int n = 1; n < 10; n++) {
                    // look in every combo,
                    bool found = false;
                    for (int i = 0; i < int(rCombos.size()); i++) {
                        found = false;
                        // and check to make sure the number is in the combo
                        for (int j = 0; j < int(rCombos[i].size()); j++) {
                            if (rCombos[i][j] == n) {
                                found = true;
                                break;
                            }
                            if (rCombos[i][j] > n) {
                                break;
                            }
                        }
                        // If it wasn't in a combo, it's not necessary
                        if (!found) {
                            necessary[n] = false;
                        }
                    }
                }

                // Set cells that are the only ones with necessary values
                bool hasAnyNecessaries = false;
                for (int n = 1; n < 10; n++) {
                    if (necessary[n]) {
                        hasAnyNecessaries = true;
                        break;
                    }
                }
                if (hasAnyNecessaries) {
                    // Count occurences of each note
                    for (int i = 0; i < 10; i++) {
                        timesSeen[i] = 0;
                    }
                    for (int c2 = c+1; c2 < cols; c2++) {
                        if (cells[r][c2].type == CLUE)
                            break;

                        int v = cells[r][c2].value;

                        if (v == 0) {
                            for (int i = 1; i < 10; i++) {
                                if (cells[r][c2].notes[i]) {
                                    timesSeen[i]++;
                                    if (timesSeen[i] == 1) {
                                        cell[i] = { r, c2 };
                                    }
                                }
                            }
                        }
                    }

                    // Set necessary vales
                    for (int i = 1; i < 10; i++) {
                        if (timesSeen[i] == 1 &&
                                necessary[i] == true) {
                            setCellValueAndEraseNeighborNoteDups(cell[i], i);
                            changed = true;
                        }
                    }
                }
            }

            // Down clue
            if (cells[r][c].downClue) {
                std::vector<std::vector<int>> dCombos = cells[r][c].downCombos;
                for (int i = 0; i < 10; i++) {
                    necessary[i] = true;
                    cell[i] = { -1, -1 };
                }
                // Figure out which numbers are in every combo
                // For every number,
                for (int n = 1; n < 10; n++) {
                    // look in every combo,
                    bool found = false;
                    for (int i = 0; i < int(dCombos.size()); i++) {
                        found = false;
                        // and check to make sure the number is in the combo
                        for (int j = 0; j < int(dCombos[i].size()); j++) {
                            if (dCombos[i][j] == n) {
                                found = true;
                                break;
                            }
                            if (dCombos[i][j] > n) {
                                break;
                            }
                        }
                        // If it wasn't in a combo, it's not necessary
                        if (!found) {
                            necessary[n] = false;
                        }
                    }
                }

                // Set cells that are the only ones with necessary values
                bool hasAnyNecessaries = false;
                for (int n = 1; n < 10; n++) {
                    if (necessary[n]) {
                        hasAnyNecessaries = true;
                        break;
                    }
                }
                if (hasAnyNecessaries) {
                    // Count occurences of each note
                    for (int i = 0; i < 10; i++) {
                        timesSeen[i] = 0;
                    }
                    for (int r2 = r+1; r2 < rows; r2++) {
                        if (cells[r2][c].type == CLUE)
                            break;

                        int v = cells[r2][c].value;
                        if (v == 0) {
                            for (int i = 1; i < 10; i++) {
                                if (cells[r2][c].notes[i]) {
                                    timesSeen[i]++;
                                    if (timesSeen[i] == 1) {
                                        cell[i] = { r2, c };
                                    }
                                }
                            }
                        }
                    }

                    // Set necessary vales
                    for (int i = 1; i < 10; i++) {
                        if (timesSeen[i] == 1 &&
                                necessary[i] == true) {
                            setCellValueAndEraseNeighborNoteDups(cell[i], i);
                            changed = true;
                        }
                    }
                }
            }
        }
    }

    return changed;
}

// Remove notes not in possible combos
bool KakuroBoard::removeNotesNotInPossibleCombos() {
    bool changed = false;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE)
                continue;
            if (cells[r][c].rightClue == 0 &&
                    cells[r][c].downClue == 0)
                continue;

            std::vector<std::vector<int>> rCombos = cells[r][c].rightCombos;
            std::vector<std::vector<int>> dCombos = cells[r][c].downCombos;

            // Right clue
            // For this clue cells row
            for (int c2 = c+1; c2 < cols; c2++) {
                if (cells[r][c2].type == CLUE)
                    break;
                if (cells[r][c2].value)
                    continue;
                // For every note in this unsolved cell,
                for (int n = 1; n < 10; n++) {
                    if (!cells[r][c2].notes[n])
                        continue;
                    // If the note isn't in any of the possible combos, remove it
                    bool foundInAnyCombo = false;
                    for (int i = 0; i < int(rCombos.size()); i++) {
                        bool found = false;
                        for (int j = 0; j < int(rCombos[i].size()); j++) {
                            if (rCombos[i][j] == n) {
                                found = true;
                                break;
                            }
                            if (rCombos[i][j] > n) {
                                break;
                            }
                        }
                        if (found) {
                            foundInAnyCombo = true;
                            break;
                        }
                    }
                    if (!foundInAnyCombo) {
                        cells[r][c2].notes[n] = false;
                        changed = true;
                    }
                }
            }

            // Down clue
            // For this clue cells col
            for (int r2 = r+1; r2 < rows; r2++) {
                if (cells[r2][c].type == CLUE)
                    break;
                if (cells[r2][c].value)
                    continue;
                // For every note in this unsolved cell,
                for (int n = 1; n < 10; n++) {
                    if (!cells[r2][c].notes[n])
                        continue;
                    // If the note isn't in any of the possible combos, remove it
                    bool foundInAnyCombo = false;
                    for (int i = 0; i < int(dCombos.size()); i++) {
                        bool found = false;
                        for (int j = 0; j < int(dCombos[i].size()); j++) {
                            if (dCombos[i][j] == n) {
                                found = true;
                                break;
                            }
                            if (dCombos[i][j] > n) {
                                break;
                            }
                        }
                        if (found) {
                            foundInAnyCombo = true;
                            break;
                        }
                    }
                    if (!foundInAnyCombo) {
                        cells[r2][c].notes[n] = false;
                        changed = true;
                    }
                }
            }

            cells[r][c].rightCombos = rCombos;
            cells[r][c].downCombos = dCombos;
        }
    }

    return changed;
}

// Helper: Give meta-knowledge to cells
void KakuroBoard::giveMetaKnowledgeToCells() {
    // Give clues their numInDownSum/numInRightSum and combos,
    // and give nonclues their downClue and rightClue
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE)
                continue;

            cells[r][c].numInDownSum = 0;
            // Give nonclue cells in this column this clues downClue
            for (int r2 = r+1; r2 < rows; r2++) {
                if (cells[r2][c].type == CLUE)
                    break;
                cells[r2][c].downClue = cells[r][c].downClue;
                cells[r][c].numInDownSum = cells[r][c].numInDownSum+1;
            }

            cells[r][c].numInRightSum = 0;
            // Give nonclue cells in this row this clues rightClue
            for (int c2 = c+1; c2 < cols; c2++) {
                if (cells[r][c2].type == CLUE)
                    break;
                cells[r][c2].rightClue = cells[r][c].rightClue;
                cells[r][c].numInRightSum = cells[r][c].numInRightSum+1;
            }

            cells[r][c].rightCombos = sumInNumCombo[cells[r][c].rightClue]
                    [cells[r][c].numInRightSum];
            cells[r][c].downCombos = sumInNumCombo[cells[r][c].downClue]
                    [cells[r][c].numInDownSum];
        }
    }

    // Go back and give nonclues their numInDownSum and numInRightSum
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == CLUE)
                continue;

            // Find clue above cell, set current cells
            // numInDownSum to the clues numInDownSum
            cells[r][c].numInDownSum = 0;
            for (int r2 = r-1; r2 >= 0; r2--) {
                if (cells[r2][c].type == NONCLUE)
                    continue;
                cells[r][c].numInDownSum = cells[r2][c].numInDownSum;
                break;
            }
            // Find clue to the left of cell, set current cells
            // numInRightSum to the clues numInRightSum
            cells[r][c].numInRightSum = 0;
            for (int c2 = c-1; c2 >= 0; c2--) {
                if (cells[r][c2].type == NONCLUE)
                    continue;
                cells[r][c].numInRightSum = cells[r][c2].numInRightSum;
                break;
            }
        }
    }
}

// Helper: Get intersection of possible notes for a cell
bool* KakuroBoard::getIntersectNotesForCell(CellPos pos) const {
    const KakuroCell& cell = cells[pos.row][pos.col];
    bool *possible = new bool[10];

    // Get possible down and right combos
    std::vector<std::vector<int>> possDownCombos = sumInNumCombo[cell.downClue][cell.numInDownSum];
    std::vector<std::vector<int>> possRightCombos = sumInNumCombo[cell.rightClue][cell.numInRightSum];

    bool possDownNums[10];
    bool possRightNums[10];
    for (int i = 0; i < 10; i++) {
        possDownNums[i] = false;
        possRightNums[i] = false;
    }

    // If there was a down clue
    if (cell.downClue > 0) {
        // Get possible down numbers
        for (int i = 0; i < int(possDownCombos.size()); i++) {
            for (int j = 0; j < int(possDownCombos[i].size()); j++) {
                possDownNums[possDownCombos[i][j]] = true;
            }
        }
    }
    // If there wasn't a down clue
    else {
        // Set 1-9 to possible
        for (int i = 1; i < 10; i++) {
            possDownNums[i] = true;
        }
    }

    // If there was a right clue
    if (cell.rightClue > 0) {
        // Get possible right numbers
        for (int i = 0; i < int(possRightCombos.size()); i++) {
            for (int j = 0; j < int(possRightCombos[i].size()); j++) {
                possRightNums[possRightCombos[i][j]] = true;
            }
        }
    }
    // If there wasn't a right clue
    else {
        // Set 1-9 to possible
        for (int i = 1; i < 10; i++) {
            possRightNums[i] = true;
        }
    }

    // Get the intersection of possible down and right numbers
    for (int i = 0; i < 10; i++) {
        possible[i] = possDownNums[i] & possRightNums[i];
    }
    return possible;
}

// Helper: Set cell value and erase neighbor note duplicates
void KakuroBoard::setCellValueAndEraseNeighborNoteDups(CellPos cell, int val) {
    int r = cell.row, c = cell.col;

    cells[r][c].value = val;
    for (int i = 0; i < 10; i++) {
        cells[r][c].notes[i] = false;
    }
    if (!cells[r][c].fixed) {
        cells[r][c].notes[val] = true;
    }

    // Remove dup notes on this cells row and col
    for (int r2 = r-1; r2 >= 0; r2--) {
        if (cells[r2][c].type == CLUE)
            break;
        cells[r2][c].notes[val] = false;
    }
    for (int r2 = r+1; r2 < rows; r2++) {
        if (cells[r2][c].type == CLUE)
            break;
        cells[r2][c].notes[val] = false;
    }
    for (int c2 = c-1; c2 >= 0; c2--) {
        if (cells[r][c2].type == CLUE)
            break;
        cells[r][c2].notes[val] = false;
    }
    for (int c2 = c+1; c2 < cols; c2++) {
        if (cells[r][c2].type == CLUE)
            break;
        cells[r][c2].notes[val] = false;
    }
}

// Helper: Get valid down sum from cell
int KakuroBoard::getValidDownSumFromCell(CellPos pos) const {
    int sum = 0, v;
    bool used[10];
    for (int i = 0; i < 10; i++)
        used[i] = 0;

    for (int r = pos.row+1; r < rows; r++) {
        if (cells[r][pos.col].type == CLUE) break;
        v = cells[r][pos.col].value;
        // Can't repeat numbers
        if (used[v])
            return -1;
        used[v] = true;
        sum += v;
    }

    return sum;
}

// Helper: Get valid right sum from cell
int KakuroBoard::getValidRightSumFromCell(CellPos pos) const {
    int sum = 0, v;
    bool used[10];
    for (int i = 0; i < 10; i++)
        used[i] = 0;

    for (int c = pos.col+1; c < cols; c++) {
        if (cells[pos.row][c].type == CLUE) break;
        v = cells[pos.row][c].value;
        // Can't repeat numbers
        if (used[v])
            return -1;
        used[v] = true;
        sum += v;
    }

    return sum;
}

// Helper: Get minimum note for a cell
int KakuroBoard::getMinNoteForCell(CellPos pos) const {
    if (cells[pos.row][pos.col].value) {
        return cells[pos.row][pos.col].value;
    }
    for (int i = 1; i < 10; i++) {
        if (cells[pos.row][pos.col].notes[i]) {
            return i;
        }
    }
    return 10;
}

// Helper: Get maximum note for a cell
int KakuroBoard::getMaxNoteForCell(CellPos pos) const {
    if (cells[pos.row][pos.col].value) {
        return cells[pos.row][pos.col].value;
    }
    for (int i = 9; i > 0; i--) {
        if (cells[pos.row][pos.col].notes[i]) {
            return i;
        }
    }
    return 0;
}

// Helper: Check if there are empty cells
bool KakuroBoard::hasEmptyCells() const {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].value == 0)
                return true;
        }
    }

    return false;
}

// Helper: Get first non-clue cell
CellPos KakuroBoard::getFirstNonClueCell() const {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].fixed)
                continue;
            return { r, c };
        }
    }
    return { -1, -1 };
}

// Helper: Put back fixed values
void KakuroBoard::putBackFixedValues() {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == CLUE)
                continue;
            if (cells[r][c].fixed) {
                for (int n = 1; n < 10; n++) {
                    cells[r][c].notes[n] = false;
                }
            }
        }
    }
}

// Get cells info
std::vector<CellInfo> KakuroBoard::getCellsInfo() const {
    std::vector<CellInfo> info;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            CellInfo cellInfo;
            cellInfo.type = cells[r][c].type;
            cellInfo.fixed = cells[r][c].fixed;

            if (cells[r][c].type == CLUE) {
                cellInfo.valueOrClues[0] = cells[r][c].downClue;
                cellInfo.valueOrClues[1] = cells[r][c].rightClue;
            } else {
                cellInfo.valueOrClues[0] = cells[r][c].value;
                cellInfo.valueOrClues[1] = 0;
            }

            for (int i = 0; i < 10; i++) {
                cellInfo.notes[i] = cells[r][c].notes[i];
            }

            info.push_back(cellInfo);
        }
    }

    return info;
}

// Set cells info
void KakuroBoard::setCellsInfo(const std::vector<CellInfo>& info) {
    int index = 0;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (index >= int(info.size()))
                return;

            cells[r][c].type = info[index].type;
            cells[r][c].fixed = info[index].fixed;

            if (info[index].type == CLUE) {
                cells[r][c].downClue = info[index].valueOrClues[0];
                cells[r][c].rightClue = info[index].valueOrClues[1];
                cells[r][c].value = 0;
            } else {
                cells[r][c].value = info[index].valueOrClues[0];
                cells[r][c].downClue = 0;
                cells[r][c].rightClue = 0;
            }

            for (int i = 0; i < 10; i++) {
                cells[r][c].notes[i] = info[index].notes[i];
            }

            index++;
        }
    }
}

// Flood fill helper for connectivity check
void KakuroBoard::floodFill(int row, int col, std::vector<std::vector<bool>>& visited) const {
    if (row < 0 || row >= rows || col < 0 || col >= cols)
        return;

    if (visited[row][col] || cells[row][col].type == CLUE)
        return;

    visited[row][col] = true;

    floodFill(row - 1, col, visited);
    floodFill(row + 1, col, visited);
    floodFill(row, col - 1, visited);
    floodFill(row, col + 1, visited);
}

// Check if all non-clue cells are connected
bool KakuroBoard::isConnected() const {
    std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));

    // Find first non-clue cell
    int startR = -1, startC = -1;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE) {
                startR = r;
                startC = c;
                break;
            }
        }
        if (startR != -1) break;
    }

    if (startR == -1) return false; // No non-clue cells

    // Flood fill from first non-clue cell
    floodFill(startR, startC, visited);

    // Check if all non-clue cells were visited
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (cells[r][c].type == NONCLUE && !visited[r][c])
                return false;
        }
    }

    return true;
}

// Generate a new Kakuro board
bool KakuroBoard::generateBoard(int newRows, int newCols) {
    rows = newRows;
    cols = newCols;

    std::vector<CellInfo> cellsInfo;
    bool makeNewBoard;

    do {
        makeNewBoard = false;

        // PHASE ONE
        // Create a board with only blank clues and empty nonclues
        // so that the nonclues are completely connected,
        // every clue group size is >= 2 and <= 9
        bool contiguous;
        do {
            cellsInfo.clear();

            // Phase One: Part 1
            // Make board with blank clues and empty nonclues,
            // with moderate regard in limiting clue group size

            // Keeps track of last row and col we placed a clue cell
            int lastRow = 0, lastCol = 0;
            for (int r = 0; r < rows; r++) {
                for (int c = 0; c < cols; c++) {
                    CellInfo info;
                    for (int i = 0; i < 10; i++) {
                        info.notes[i] = 0;
                    }

                    int rand100 = std::rand()%100+1;
                    int nonClueChance = 70+std::rand()%30;
                    // Make row 0 and col 0 all clues
                    if (r == 0 || c == 0) {
                        nonClueChance = 0;
                    }
                    else {
                        if (lastRow == r && c > 1) {
                            // Don't do CLUE NONCLUE CLUE,
                            // because that's a right-clue group of size 1
                            if (cellsInfo[r*cols+c-1].type == NONCLUE &&
                                    cellsInfo[r*cols+c-2].type == CLUE) {
                                nonClueChance = 100;
                            }
                            // Don't make right clue groups of size > 9
                            else if (lastCol == c - 10) {
                                nonClueChance = 0;
                            }
                        }

                        // Figure out the last row that had a clue in this col
                        int lastRowInColWithClue = -1;
                        for (int i = r*cols+c-cols; i >= 0; i -= cols) {
                            if (cellsInfo[i].type == CLUE) {
                                lastRowInColWithClue = i/cols;
                                break;
                            }
                        }

                        // Don't make down-clue groups of size > 9
                        if (lastRowInColWithClue == r - 10 && r > 1) {
                            nonClueChance = 0;
                        }

                        // Don't leave down-clue groups of size 1
                        // on the second-to-last row
                        if (lastRowInColWithClue >= rows - 2 &&
                                r == rows - 1) {
                            nonClueChance = 0;
                        }
                        // Don't leave right-clue groups of size 1
                        // on the second-to-last col
                        if (lastCol >= cols - 2 && c == cols - 1) {
                            nonClueChance = 0;
                        }
                    }

                    // Make a clue
                    if (rand100 > nonClueChance) {
                        info.type = CLUE;
                        lastRow = r;
                        lastCol = c;
                    }
                    // Make a nonclue
                    else {
                        info.type = NONCLUE;
                    }

                    // Add to our CellInfo vector
                    info.valueOrClues[0] = 0;
                    info.valueOrClues[1] = 0;
                    info.fixed = 0;
                    cellsInfo.push_back(info);
                }
            }

            // Phase One: Part 2
            // Fix the (hopefully minimal) occurences of
            // CLUE NONCLUE CLUE, AKA clue groups of size 1

            bool changed = true;
            // Keep checking until there were no changes
            while (changed) {
                changed = false;

                // For every clue,
                for (int r = 0; r < rows; r++) {
                    for (int c = 0; c < cols; c++) {
                        int index = r*cols+c;

                        if (cellsInfo[index].type == NONCLUE)
                            continue;
                        // Loop in all 4 directions (if in bounds),
                        // patching up all NONCLUE CLUE patterns
                        for (int dir = UP; dir <= LEFT; dir++) {
                            if (dir == UP && r < 2) continue;
                            if (dir == RIGHT && c >= cols - 2) continue;
                            if (dir == DOWN && r >= rows - 2) continue;
                            if (dir == LEFT && c < 2) continue;

                            int offset;
                            switch (dir) {
                            case UP:
                                offset = -cols;
                                break;
                            case RIGHT:
                                offset = 1;
                                break;
                            case DOWN:
                                offset = cols;
                                break;
                            case LEFT:
                                offset = -1;
                                break;
                            }
                            // Fill in the middle NONCLUE
                            if (cellsInfo[index+offset].type == NONCLUE &&
                                    cellsInfo[index+2*offset].type == CLUE) {
                                cellsInfo[index+offset].type = CLUE;
                                changed = true;
                            }
                        }
                    }
                }
            }

            // Phase One: Part Three
            // Check that nonclues are completely connected.
            // If they're not, say "screw it" and generate a new board

            // Find the first nonclue
            int firstNonClue = 0;
            for (int i = 0; i < int(cellsInfo.size()); i++) {
                if (cellsInfo[i].type == CLUE)
                    continue;
                firstNonClue = i;
                break;
            }

            // Flood-fill from the first nonclue
            std::vector<bool> filled(cellsInfo.size(), 0);
            std::vector<bool> clues;
            for (int i = 0; i < int(cellsInfo.size()); i++) {
                clues.push_back(cellsInfo[i].type);
            }

            // Flood fill helper (inline version for generation)
            std::function<void(int)> floodFillGen = [&](int index) -> void {
                if (index < 0 || index >= rows*cols)
                    return;
                if (filled[index] || clues[index])
                    return;
                filled[index] = true;
                if (index%cols != 0)
                    floodFillGen(index-1);
                if (index%cols != cols-1)
                    floodFillGen(index+1);
                if (index/cols != 0)
                    floodFillGen(index-cols);
                if (index/cols != rows-1)
                    floodFillGen(index+cols);
            };

            floodFillGen(firstNonClue);

            // If there was a discrepancy between the flood filled
            // and the real bool-boards, generate a new board
            contiguous = true;
            for (int i = 0; i < int(filled.size()); i++) {
                if (!filled[i] != clues[i]) {
                    contiguous = false;
                    break;
                }
            }

            // A check for smaller boards...is it all clues? Regen if so
            if (contiguous) {
                bool hasNonClues = false;
                for (int i = 0; i < int(cellsInfo.size()); i++) {
                    if (cellsInfo[i].type == NONCLUE) {
                        hasNonClues = true;
                        break;
                    }
                }
                if (!hasNonClues)
                    contiguous = false;
            }

        } while (!contiguous);

        // PHASE TWO
        // Place numbers on all of the nonclues in a legal fashion,
        // and then get the clues from the numbers we placed.

        bool makeNewClues = false;
        int tries = 0;
        do {
            if (tries > (rows+cols)/2) {
                makeNewBoard = true;
                break;
            }
            tries++;
            makeNewClues = false;

            // Phase Two: Part One
            // Start filling in nonclues as legally as possible.

            for (int i = 0; i < int(cellsInfo.size()); i++) {
                cellsInfo[i].valueOrClues[0] = 0;
                cellsInfo[i].valueOrClues[1] = 0;
                cellsInfo[i].fixed = 0;
            }

            bool quit = false, restart = false;

            for (int r = 0; r < rows; r++) {
                if (quit) break;
                // If we contradicted and need to restart
                if (restart) {
                    restart = false;
                    r = -1;
                    for (int i = 0; i < int(cellsInfo.size()); i++) {
                        cellsInfo[i].valueOrClues[0] = 0;
                    }
                    continue;
                }
                for (int c = 0; c < cols; c++) {
                    if (restart || quit) break;
                    int index = r*cols+c;

                    if (cellsInfo[index].type == NONCLUE)
                        continue;

                    // Numbers possible for the clues column
                    std::vector<int> numsLeftCol;
                    numsLeftCol.clear();
                    for (int i = 1; i < 10; i++) {
                        numsLeftCol.push_back(i);
                    }
                    // Shuffle!
                    for (int i = 8; i >= 1; i--) {
                        int j = std::rand()%(i+1);
                        int temp = numsLeftCol[i];
                        numsLeftCol[i] = numsLeftCol[j];
                        numsLeftCol[j] = temp;
                    }

                    // Place numbers on the clues column
                    for (int r2 = r+1; r2 < rows; r2++) {
                        if (restart || quit) break;
                        if (cellsInfo[r2*cols+c].type == CLUE)
                            break;

                        // Numbers possible for this current cell
                        std::vector<int> numsLeft = numsLeftCol;

                        // Erase numbers already used on row
                        for (int c2 = c-1; c2 >= 0; c2--) {
                            if (cellsInfo[r2*cols+c2].type == CLUE)
                                break;
                            if (cellsInfo[r2*cols+c2].valueOrClues[0] == 0)
                                continue;

                            auto it = std::find(numsLeft.begin(), numsLeft.end(),
                                              cellsInfo[r2*cols+c2].valueOrClues[0]);
                            if (it != numsLeft.end()) {
                                numsLeft.erase(it);
                            }
                        }
                        for (int c2 = c+1; c2 < cols; c2++) {
                            if (cellsInfo[r2*cols+c2].type == CLUE)
                                break;
                            if (cellsInfo[r2*cols+c2].valueOrClues[0] == 0)
                                continue;

                            auto it = std::find(numsLeft.begin(), numsLeft.end(),
                                              cellsInfo[r2*cols+c2].valueOrClues[0]);
                            if (it != numsLeft.end()) {
                                numsLeft.erase(it);
                            }
                        }

                        // If we still have a number to use, use it
                        if (numsLeft.size()) {
                            int v = numsLeft[0];
                            // Erase number from the possible nums left for the col
                            auto it = std::find(numsLeftCol.begin(), numsLeftCol.end(), v);
                            if (it != numsLeftCol.end()) {
                                numsLeftCol.erase(it);
                            }
                            // Place the number
                            cellsInfo[r2*cols+c].valueOrClues[0] = v;
                        }
                        // Otherwise, placing numbers like this didn't work
                        else {
                            restart = true;
                            break;
                        }
                    }
                }
            }

            // Phase Two: Part Two
            // Count up the numbers we filled the nonclues with,
            // and update our clues with the sums

            // Make clues
            for (int r = 0; r < rows; r++) {
                for (int c = 0; c < cols; c++) {
                    if (cellsInfo[r*cols+c].type == NONCLUE) {
                        cellsInfo[r*cols+c].notes[cellsInfo[r*cols+c].valueOrClues[0]] = 1;
                        continue;
                    }
                    int dSum = 0;
                    for (int r2 = r+1; r2 < rows; r2++) {
                        if (cellsInfo[r2*cols+c].type == CLUE)
                            break;
                        dSum += cellsInfo[r2*cols+c].valueOrClues[0];
                    }
                    cellsInfo[r*cols+c].valueOrClues[0] = dSum;

                    int rSum = 0;
                    for (int c2 = c+1; c2 < cols; c2++) {
                        if (cellsInfo[r*cols+c2].type == CLUE)
                            break;
                        rSum += cellsInfo[r*cols+c2].valueOrClues[0];
                    }
                    cellsInfo[r*cols+c].valueOrClues[1] = rSum;
                }
            }

            // PHASE THREE
            // Now that we have a working Kakuro board,
            // we need it to have a unique solution.

            // Set the board with this info
            setCellsInfo(cellsInfo);
            giveMetaKnowledgeToCells();

            // Try logic solve only
            bool solved = solve(false);

            // Do a little foresight -- are there a lot of notes?
            // If so, just make some new clues to save time
            int noteCount = 0, unsolvedCellCount = 0;
            for (int r = 0; r < rows; r++) {
                for (int c = 0; c < cols; c++) {
                    if (cells[r][c].type == CLUE)
                        continue;
                    if (cells[r][c].value)
                        continue;

                    unsolvedCellCount++;
                    for (int n = 1; n < 10; n++) {
                        if (cells[r][c].notes[n]) {
                            noteCount++;
                        }
                    }
                }
            }
            if (noteCount > 8*unsolvedCellCount) {
                makeNewClues = true;
                continue;
            }

            // Keep fixing unsolved cells to possible values
            while (!solved) {
                bool quit = false;
                // Find the cell with the least number of notes
                int minNotes = 10, note = 0;
                CellPos cell = { -1, -1 };
                for (int r = 0; r < rows; r++) {
                    if (quit) break;
                    for (int c = 0; c < cols; c++) {
                        if (quit) break;
                        if (cells[r][c].type == CLUE)
                            continue;
                        if (cells[r][c].value)
                            continue;
                        if (cells[r][c].fixed)
                            continue;

                        int noteCount = 0, lastNote = 0;
                        for (int n = 1; n < 10; n++) {
                            if (cells[r][c].notes[n]) {
                                noteCount++;
                                if (noteCount > minNotes)
                                    break;
                                lastNote = n;
                            }
                        }
                        // We broke something, can't be solved anymore
                        if (noteCount == 0 || noteCount == 1) {
                            makeNewClues = true;
                            quit = true;
                            break;
                        }
                        if (noteCount < minNotes) {
                            minNotes = noteCount;
                            cell = { r, c };
                            note = lastNote;
                        }
                        if (minNotes == 2)
                            break;
                    }
                }
                if (cell.row == -1 || cell.col == -1 ||
                        cells[cell.row][cell.col].fixed)
                    makeNewClues = true;
                if (makeNewClues)
                    break;

                // Fix that cell to one of its notes
                cells[cell.row][cell.col].value = note;
                cells[cell.row][cell.col].fixed = true;
                for (int n2 = 1; n2 < 10; n2++) {
                    cells[cell.row][cell.col].notes[n2] = false;
                }

                // Try to solve again
                solved = solve(false);
            }

            // Unique solution! Get info
            clearBoard();
            cellsInfo = getCellsInfo();

        } while (makeNewClues);

    } while (makeNewBoard);

    // Set the final generated board
    setCellsInfo(cellsInfo);
    makeNewCellArray(rows, cols);
    setCellsInfo(cellsInfo);
    giveMetaKnowledgeToCells();

    return true;
}
