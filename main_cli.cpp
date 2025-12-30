/*
 * main_cli.cpp
 *
 * Command-line interface for Kakuro solver and generator.
 * This is a simple test program - the EA generator will be added separately.
 */

#include <iostream>
#include <string>
#include <cstring>
#include "kakuro_core.h"
#include "kakuro_io.h"

void printUsage(const char* progName) {
    std::cout << "Kakuro Solver and Generator (CLI)\n";
    std::cout << "Usage:\n";
    std::cout << "  " << progName << " solve <input.kak> [output.kak]\n";
    std::cout << "  " << progName << " generate <rows> <cols> <output.kak>\n";
    std::cout << "  " << progName << " check <input.kak>\n";
    std::cout << "\nCommands:\n";
    std::cout << "  solve    - Solve a Kakuro puzzle from file\n";
    std::cout << "  generate - Generate a new Kakuro board with unique solution\n";
    std::cout << "  check    - Check if a puzzle has a unique solution\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << progName << " generate 5 5 board.kak\n";
    std::cout << "  " << progName << " solve puzzle.kak solution.kak\n";
    std::cout << "  " << progName << " check puzzle.kak\n";
}

void printBoard(const KakuroBoard& board) {
    for (int r = 0; r < board.getRows(); r++) {
        for (int c = 0; c < board.getCols(); c++) {
            const KakuroCell& cell = board.getCell(r, c);

            if (cell.type == CLUE) {
                if (cell.downClue || cell.rightClue) {
                    std::cout << " [" << cell.downClue << "\\" << cell.rightClue << "] ";
                } else {
                    std::cout << "  ###  ";
                }
            } else {
                if (cell.value > 0) {
                    std::cout << "   " << cell.value << "   ";
                } else {
                    std::cout << "   .   ";
                }
            }
        }
        std::cout << "\n";
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    std::string command = argv[1];

    if (command == "solve") {
        if (argc < 3) {
            std::cerr << "Error: Missing input file\n";
            printUsage(argv[0]);
            return 1;
        }

        std::string inputFile = argv[2];
        std::string outputFile = (argc >= 4) ? argv[3] : "";

        std::cout << "Loading puzzle from: " << inputFile << "\n";

        KakuroBoard board(1, 1);
        if (!KakuroIO::loadFromFile(board, inputFile)) {
            std::cerr << "Error: Could not load file: " << inputFile << "\n";
            return 1;
        }

        std::cout << "Board size: " << board.getRows() << "x" << board.getCols() << "\n";
        std::cout << "\nOriginal board:\n";
        printBoard(board);

        std::cout << "\nSolving...\n";
        bool solved = board.solve(true);

        if (solved) {
            std::cout << "Solved!\n\n";
            printBoard(board);

            if (!outputFile.empty()) {
                if (KakuroIO::saveToFile(board, outputFile)) {
                    std::cout << "\nSolution saved to: " << outputFile << "\n";
                } else {
                    std::cerr << "Error: Could not save to file: " << outputFile << "\n";
                    return 1;
                }
            }
        } else {
            std::cout << "Could not solve the puzzle (no solution or error)\n";
            return 1;
        }

    } else if (command == "generate") {
        if (argc < 5) {
            std::cerr << "Error: Missing parameters\n";
            printUsage(argv[0]);
            return 1;
        }

        int rows = std::atoi(argv[2]);
        int cols = std::atoi(argv[3]);
        std::string outputFile = argv[4];

        if (rows < 3 || rows > 20 || cols < 3 || cols > 20) {
            std::cerr << "Error: Board size must be between 3x3 and 20x20\n";
            return 1;
        }

        std::cout << "Generating " << rows << "x" << cols << " board...\n";

        KakuroBoard board(rows, cols);
        if (!board.generateBoard(rows, cols)) {
            std::cerr << "Error: Board generation failed\n";
            return 1;
        }

        std::cout << "Board generated!\n\n";
        printBoard(board);

        // Verify it has exactly one solution
        std::cout << "\nVerifying unique solution...\n";
        int numSolutions = board.countSolutions(2);
        std::cout << "Number of solutions: " << numSolutions << "\n";

        if (numSolutions != 1) {
            std::cerr << "Warning: Generated board does not have exactly one solution!\n";
        }

        if (KakuroIO::saveToFile(board, outputFile)) {
            std::cout << "Board saved to: " << outputFile << "\n";
        } else {
            std::cerr << "Error: Could not save to file: " << outputFile << "\n";
            return 1;
        }

    } else if (command == "check") {
        if (argc < 3) {
            std::cerr << "Error: Missing input file\n";
            printUsage(argv[0]);
            return 1;
        }

        std::string inputFile = argv[2];

        std::cout << "Loading puzzle from: " << inputFile << "\n";

        KakuroBoard board(1, 1);
        if (!KakuroIO::loadFromFile(board, inputFile)) {
            std::cerr << "Error: Could not load file: " << inputFile << "\n";
            return 1;
        }

        std::cout << "Board size: " << board.getRows() << "x" << board.getCols() << "\n\n";
        printBoard(board);

        std::cout << "\nChecking for solutions...\n";
        int numSolutions = board.countSolutions(3);

        if (numSolutions == 0) {
            std::cout << "Result: No solutions found\n";
        } else if (numSolutions == 1) {
            std::cout << "Result: Exactly ONE solution (unique puzzle) ✓\n";
        } else {
            std::cout << "Result: Multiple solutions found (" << numSolutions << "+)\n";
        }

    } else {
        std::cerr << "Error: Unknown command: " << command << "\n";
        printUsage(argv[0]);
        return 1;
    }

    return 0;
}
