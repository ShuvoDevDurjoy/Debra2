# Compiler
CXX = g++
CC  = gcc

# Flags
CXXFLAGS = -Wall -std=c++17 -O2
CFLAGS   = -Wall -O2

# Platform-specific linker flags
ifeq ($(OS),Windows_NT)
    LDFLAGS = -lglfw3dll -lgdi32 -lopengl32 -luser32 -lkernel32 -lwinmm
else
    LDFLAGS = -lglfw -lGL -lpthread -ldl -lfreetype -lSDL2
endif

# Directories
INCLUDE_DIRS = -Iinclude -I/usr/include/freetype2
OBJ_DIR      = build
SRC_DIR      = src
LIB_DIR      = include/lib
GLAD_SRC     = include/glad.c
OUTPUT       = graph
TEST_PHASE1_BIN = test_phase1_bin
TEST_PHASE2_BIN = test_phase2_bin

# Find all cpp files recursively
SRC = $(shell find $(SRC_DIR) -name "*.cpp")
OBJ = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRC))
GLAD_OBJ = $(OBJ_DIR)/glad.o

# Default target
all: $(OUTPUT)

# Linking
$(OUTPUT): $(OBJ) $(GLAD_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ -L $(LIB_DIR) $(LDFLAGS) $(INCLUDE_DIRS)

# Test targets
$(TEST_PHASE1_BIN): $(filter-out $(OBJ_DIR)/main.o,$(OBJ)) $(GLAD_OBJ) tests/test_phase1.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDE_DIRS) -o $@ $^ -L $(LIB_DIR) $(LDFLAGS)

$(TEST_PHASE2_BIN): tests/test_phase2.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDE_DIRS) -o $@ $< -L $(LIB_DIR) $(LDFLAGS)

test_phase1: $(TEST_PHASE1_BIN)

test_phase2: $(TEST_PHASE2_BIN)

# Keep test target separate from the executable name to avoid Make cycles.

main1: $(filter-out build/main.o,$(OBJ)) $(GLAD_OBJ) main1.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDE_DIRS) -o $@ $^ -L $(LIB_DIR) $(LDFLAGS)

demo_all_features: $(filter-out build/main.o,$(OBJ)) $(GLAD_OBJ) demo_all_features.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDE_DIRS) -o $@ $^ -L $(LIB_DIR) $(LDFLAGS)

# Compile C++ source files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $< $(INCLUDE_DIRS)

# Compile GLAD
$(GLAD_OBJ): $(GLAD_SRC) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c -o $@ $< $(INCLUDE_DIRS)

# Ensure build directory exists
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Debug target
debug: CXXFLAGS += -DDEBUG -O0 -g
debug: clean all

# Clean target
clean:
	@echo Cleaning...
ifeq ($(OS),Windows_NT)
	@if exist $(OBJ_DIR) rmdir /s /q $(OBJ_DIR)
	@if exist $(OUTPUT).exe del /q $(OUTPUT).exe
else
	@rm -rf $(OBJ_DIR) $(OUTPUT)
endif
	@echo Cleaned!

.PHONY: all clean debug test_phase1 test_phase2
