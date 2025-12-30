/*
 * kakuro_io.h
 *
 * KAKString format I/O operations for Kakuro boards.
 * Extracted from the original Qt-based implementation and adapted
 * to use standard C++ strings instead of QString.
 *
 * KAKString Format:
 * "$ROWSx$COLS $CELLSIZE [cell data] t$HH:$MM:$SS"
 *
 * Cell data encoding:
 * - "-" or "0/0": Blank clue cell
 * - "$DOWNCLUE/$RIGHTCLUE": Clue cell with constraints
 * - "$VALUE": Non-clue cell value (0 if empty)
 * - "$VALUEn$NOTES": Cell with notes (e.g., "0n123" means notes 1,2,3)
 * - "$VALUEf": Fixed cell (cannot be edited)
 *
 * Example: "3x3 50 - 12/0 3/0 0/11 0 0n12 0/4 3 1f t00:01:15"
 */

#ifndef KAKURO_IO_H
#define KAKURO_IO_H

#include <string>
#include <vector>
#include "common.h"
#include "kakuro_core.h"

namespace KakuroIO {
    // Helper functions for parsing KAKStrings
    unsigned int getUInt(std::string& s);
    void removeSpaces(std::string& s);

    // Validation
    bool validateKAKString(const std::string& s);

    // Load/Save operations
    bool loadFromKAKString(KakuroBoard& board, const std::string& kakString);
    std::string saveToKAKString(const KakuroBoard& board, int seconds = 0);

    // Convert between CellInfo vector and KAKString
    std::vector<CellInfo> parseKAKString(const std::string& kakString,
                                         int& rows, int& cols,
                                         int& cellSize, int& seconds);
    std::string cellsInfoToKAKString(int rows, int cols, int cellSize,
                                     const std::vector<CellInfo>& info,
                                     int seconds = 0);

    // File I/O
    bool loadFromFile(KakuroBoard& board, const std::string& filename);
    bool saveToFile(const KakuroBoard& board, const std::string& filename,
                    int seconds = 0);
}

#endif // KAKURO_IO_H
