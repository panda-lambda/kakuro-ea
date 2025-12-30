/*
 * kakuro_core.h
 *
 * Core Kakuro board representation and solver logic extracted from
 * the original Qt-based application. This version removes all Qt
 * dependencies to create a standalone C++ solver/generator library.
 *
 * The KakuroBoard class contains:
 * - Board state representation using KakuroCell structs
 * - Constraint satisfaction solver with 8 propagation strategies
 * - Smart brute-force backtracking solver
 * - Board generator with unique solution guarantee
 * - Precomputed combination lookup table (sumInNumCombo)
 */

#ifndef KAKURO_CORE_H
#define KAKURO_CORE_H

#include <vector>
#include <string>
#include "common.h"

// Simple cell structure replacing the Qt-based Cell class
struct KakuroCell {
    // Cell type: NONCLUE (playable) or CLUE (constraint)
    CellType type;

    // Current value (0-9, where 0 means empty)
    int value;

    // Whether this value is locked/fixed
    bool fixed;

    // Candidate digits for this cell
    // notes[0] is unused (legacy from Qt version)
    // notes[1-9] indicate whether digit is a candidate
    bool notes[10];

    // For CLUE cells: sum constraints
    // For NONCLUE cells: meta-knowledge about parent group
    int downClue;
    int rightClue;

    // Number of cells in each sum group this cell belongs to
    int numInDownSum;
    int numInRightSum;

    // Valid digit combinations for this cell's groups
    // (only populated for CLUE cells)
    std::vector<std::vector<int>> rightCombos;
    std::vector<std::vector<int>> downCombos;

    // Constructor
    KakuroCell() : type(NONCLUE), value(0), fixed(false),
                   downClue(0), rightClue(0),
                   numInDownSum(0), numInRightSum(0) {
        for (int i = 0; i < 10; i++) {
            notes[i] = false;
        }
    }
};

// Main Kakuro board class with solver and generator
class KakuroBoard {
public:
    // Constructors
    KakuroBoard(int rows = 3, int cols = 3);
    ~KakuroBoard();

    // Board manipulation
    void clearBoard();
    void resetBoard();

    // Solving
    bool solve(bool useBruteForce = true);
    bool checkSolved() const;
    int countSolutions(int maxCount = 2);  // For EA fitness function

    // Generation
    bool generateBoard(int rows, int cols);

    // Accessors
    int getRows() const { return rows; }
    int getCols() const { return cols; }
    KakuroCell& getCell(int row, int col);
    const KakuroCell& getCell(int row, int col) const;

    // Cell info vector (for I/O operations)
    std::vector<CellInfo> getCellsInfo() const;
    void setCellsInfo(const std::vector<CellInfo>& info);

    // Sum combination lookup
    const std::vector<std::vector<int>>& getSumCombo(int sum, int num) const {
        return sumInNumCombo[sum][num];
    }

    bool isSumUnique(int sum, int num) const {
        return sumInNumIsUnique[sum][num];
    }

private:
    // Board dimensions
    int rows, cols;

    // 2D array of cells
    std::vector<std::vector<KakuroCell>> cells;

    // Precomputed sum-to-combination lookup table
    // sumInNumCombo[S][N] = list of all ways to sum to S using N digits (1-9, no repeats)
    std::vector<std::vector<int>> sumInNumCombo[46][10];

    // Is the combination for this sum/num unique?
    bool sumInNumIsUnique[46][10];

    // Initialization
    void initSumInNumCombos();
    void makeNewCellArray(int newRows, int newCols);

    // Solving - main algorithms
    void putBackFixedValues();
    void giveMetaKnowledgeToCells();
    bool logicSolve(bool lazy);
    bool smartBruteForceSolve();
    int smartBruteForceSolveCount(int& count, int maxCount);

    // Solving - constraint propagation strategies
    bool updateClueCellCombos();
    bool writeNotesFromIntersections();
    void removeNotesFixedValues();
    bool writeCellsWithOneNoteAndRemoveDupNotes();
    bool adjustNotesByLogicalRange();
    bool solveUniquesWithOneEmpty();
    bool removeExtraNotesFromUniques();
    bool solveCellsWithNecessaryValue();
    bool removeNotesNotInPossibleCombos();

    // Helper functions
    void setCellValueAndEraseNeighborNoteDups(CellPos cell, int val);
    bool* getIntersectNotesForCell(CellPos pos) const;
    int getValidDownSumFromCell(CellPos pos) const;
    int getValidRightSumFromCell(CellPos pos) const;
    int getMinNoteForCell(CellPos pos) const;
    int getMaxNoteForCell(CellPos pos) const;
    bool hasEmptyCells() const;
    CellPos getFirstNonClueCell() const;

    // Board validation for generator
    bool isConnected() const;
    void floodFill(int row, int col, std::vector<std::vector<bool>>& visited) const;
};

#endif // KAKURO_CORE_H
