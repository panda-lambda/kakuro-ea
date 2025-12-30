# Makefile for Kakuro CLI solver and generator
# Requires standard C++11 compiler (g++, clang++, etc.)

CXX = g++
CXXFLAGS = -std=c++11 -O2 -Wall -Wextra
LDFLAGS =

# Source files
SOURCES = main_cli.cpp kakuro_core.cpp kakuro_io.cpp
OBJECTS = $(SOURCES:.cpp=.o)
EXECUTABLE = kakuro

# Default target
all: $(EXECUTABLE)

# Link
$(EXECUTABLE): $(OBJECTS)
	$(CXX) $(LDFLAGS) $(OBJECTS) -o $@
	@echo "Build complete: $(EXECUTABLE)"

# Compile
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Dependencies
main_cli.o: main_cli.cpp kakuro_core.h kakuro_io.h common.h
kakuro_core.o: kakuro_core.cpp kakuro_core.h common.h
kakuro_io.o: kakuro_io.cpp kakuro_io.h kakuro_core.h common.h

# Clean build artifacts
clean:
	rm -f $(OBJECTS) $(EXECUTABLE)
	@echo "Clean complete"

# Rebuild from scratch
rebuild: clean all

# Test targets
test-generate:
	./$(EXECUTABLE) generate 5 5 test_board.kak

test-solve:
	./$(EXECUTABLE) solve test_board.kak test_solution.kak

test-check:
	./$(EXECUTABLE) check test_board.kak

# Help
help:
	@echo "Kakuro Makefile"
	@echo "==============="
	@echo "Targets:"
	@echo "  all            - Build the kakuro executable (default)"
	@echo "  clean          - Remove build artifacts"
	@echo "  rebuild        - Clean and rebuild"
	@echo "  test-generate  - Generate a test 5x5 board"
	@echo "  test-solve     - Solve the test board"
	@echo "  test-check     - Check the test board for unique solution"
	@echo "  help           - Show this help message"

.PHONY: all clean rebuild test-generate test-solve test-check help
