/*
 * kakuro_io.cpp
 *
 * Implementation of KAKString I/O operations.
 * Adapted from the original Qt-based puzzleboard.cpp
 */

#include "kakuro_io.h"
#include <fstream>
#include <sstream>
#include <cctype>

namespace KakuroIO {

unsigned int getUInt(std::string& s) {
    unsigned int x = 0;

    if (s.empty()) return 0;

    if (s[0] < '0' || s[0] > '9')
        return 0;

    x = s[0] - '0';
    s.erase(0, 1);

    while (!s.empty() && s[0] >= '0' && s[0] <= '9') {
        x *= 10;
        x += (s[0] - '0');
        s.erase(0, 1);
    }

    return x;
}

void removeSpaces(std::string& s) {
    while (!s.empty() && s[0] == ' ') {
        s.erase(0, 1);
    }
}

bool validateKAKString(const std::string& kakString) {
    std::string s = kakString;

    // Minimum KAK: "1x1 1 -"
    if (s.size() < 8)
        return false;

    // Make sure it doesn't contain illegal characters
    for (char c = '!'; c < '~'; c++) {
        if (c == '(' || c == ')' || c == ':' ||
            c == '-' || (c >= '0' && c <= '9') ||
            c == 'x' || c == '/' || c == 'n' ||
            c == 't' || c == 'f' || c == ' ') {
            continue;
        }
        if (s.find(c) != std::string::npos)
            return false;
    }

    // Make sure it starts with NUMxNUM
    int r = getUInt(s);
    if (s.empty() || s[0] != 'x')
        return false;
    s.erase(0, 1);
    int c = getUInt(s);
    if (!(r && c))
        return false;

    return true;
}

std::vector<CellInfo> parseKAKString(const std::string& kakString,
                                     int& rows, int& cols,
                                     int& cellSize, int& seconds) {
    std::string s = kakString;
    std::vector<CellInfo> cellsInfo;

    // Set the board size
    rows = getUInt(s);
    // Remove the 'x'
    s.erase(0, 1);
    cols = getUInt(s);
    removeSpaces(s);
    cellSize = getUInt(s);
    removeSpaces(s);

    int v;
    CellInfo c;

    // Get cells until we have enough, hit time 't', or run out of string
    while (!s.empty() && s[0] != 't' && cellsInfo.size() < (size_t)(rows * cols)) {
        // Clear CellInfo
        for (int i = 0; i < 10; i++) {
            c.notes[i] = false;
        }
        c.valueOrClues[0] = c.valueOrClues[1] = 0;
        c.fixed = false;

        // Empty clue
        if (s[0] == '-') {
            s.erase(0, 1);
            c.type = CLUE;
            cellsInfo.push_back(c);
        }
        // Non-empty clue or nonclue
        else if (s[0] != ' ') {
            // Get number
            v = getUInt(s);

            // Non-empty clue
            if (!s.empty() && s[0] == '/') {
                c.type = CLUE;
                c.valueOrClues[0] = v;
                // Remove slash
                s.erase(0, 1);
                // Get right clue
                c.valueOrClues[1] = getUInt(s);
                cellsInfo.push_back(c);
            }
            // Nonclue
            else if (s.empty() || s[0] == ' ' || s[0] == 'n' || s[0] == 'f') {
                c.type = NONCLUE;
                c.valueOrClues[0] = v;

                // If there are notes, get them
                if (!s.empty() && s[0] == 'n') {
                    // Remove the 'n'
                    s.erase(0, 1);

                    // Set c.notes
                    while (!s.empty() && s[0] != ' ') {
                        if (s[0] >= '1' && s[0] <= '9') {
                            v = s[0] - '0';
                            c.notes[v] = true;
                        }
                        s.erase(0, 1);
                    }
                }
                else if (!s.empty() && s[0] == 'f') {
                    // Remove the 'f'
                    s.erase(0, 1);
                    c.fixed = true;
                }

                cellsInfo.push_back(c);
            }
        }

        if (!s.empty()) {
            removeSpaces(s);
        }
    }

    removeSpaces(s);

    // Get the time
    seconds = 0;
    if (!s.empty() && s[0] == 't') {
        s.erase(0, 1);
        seconds = 3600 * getUInt(s);
        if (!s.empty()) s.erase(0, 1); // Remove ':'
        seconds += 60 * getUInt(s);
        if (!s.empty()) s.erase(0, 1); // Remove ':'
        seconds += getUInt(s);
    }

    // Adjust if we have too many or too few cells
    if (cellsInfo.size() != (size_t)(rows * cols)) {
        // Add empty cells if needed
        if (cellsInfo.size() < (size_t)(rows * cols)) {
            CellInfo emptyCell;
            emptyCell.type = NONCLUE;
            emptyCell.valueOrClues[0] = 0;
            for (int i = 0; i < 10; i++)
                emptyCell.notes[i] = false;
            emptyCell.fixed = false;

            while (cellsInfo.size() < (size_t)(rows * cols)) {
                cellsInfo.push_back(emptyCell);
            }
        }
        // Delete extra cells
        else {
            cellsInfo.erase(cellsInfo.begin() + rows * cols, cellsInfo.end());
        }
    }

    return cellsInfo;
}

std::string cellsInfoToKAKString(int rows, int cols, int cellSize,
                                 const std::vector<CellInfo>& info,
                                 int seconds) {
    std::ostringstream ss;

    ss << rows << "x" << cols << " " << cellSize << " ";

    for (size_t i = 0; i < info.size(); i++) {
        if (info[i].type == CLUE) {
            int dClue = info[i].valueOrClues[0];
            int rClue = info[i].valueOrClues[1];
            if (dClue || rClue) {
                ss << dClue << "/" << rClue << " ";
            }
            else {
                ss << "- ";
            }
        }
        else if (info[i].type == NONCLUE) {
            int v = info[i].valueOrClues[0];
            ss << v;

            // Does it have any notes?
            bool hasAnyNotes = false;
            for (int n = 1; n < 10; n++) {
                if (info[i].notes[n]) {
                    hasAnyNotes = true;
                    break;
                }
            }

            if (hasAnyNotes) {
                ss << 'n';
                // Add each noted number
                for (int n = 1; n < 10; n++) {
                    if (info[i].notes[n])
                        ss << n;
                }
            }
            else if (info[i].fixed) {
                ss << 'f';
            }

            ss << " ";
        }
    }

    // Add time
    int hours = seconds / 3600;
    int mins = (seconds % 3600) / 60;
    int secs = seconds % 60;

    ss << "t";
    if (hours < 10) ss << "0";
    ss << hours << ":";
    if (mins < 10) ss << "0";
    ss << mins << ":";
    if (secs < 10) ss << "0";
    ss << secs;

    return ss.str();
}

bool loadFromKAKString(KakuroBoard& board, const std::string& kakString) {
    if (!validateKAKString(kakString))
        return false;

    int rows, cols, cellSize, seconds;
    std::vector<CellInfo> cellsInfo = parseKAKString(kakString, rows, cols,
                                                      cellSize, seconds);

    // Create new board with correct dimensions
    board = KakuroBoard(rows, cols);
    board.setCellsInfo(cellsInfo);

    return true;
}

std::string saveToKAKString(const KakuroBoard& board, int seconds) {
    std::vector<CellInfo> cellsInfo = board.getCellsInfo();
    return cellsInfoToKAKString(board.getRows(), board.getCols(),
                                50, // Default cell size for CLI
                                cellsInfo, seconds);
}

bool loadFromFile(KakuroBoard& board, const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open())
        return false;

    std::string kakString;
    std::getline(file, kakString);
    file.close();

    return loadFromKAKString(board, kakString);
}

bool saveToFile(const KakuroBoard& board, const std::string& filename,
                int seconds) {
    std::ofstream file(filename);
    if (!file.is_open())
        return false;

    file << saveToKAKString(board, seconds) << std::endl;
    file.close();

    return true;
}

} // namespace KakuroIO
