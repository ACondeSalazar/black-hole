# Compiler and flags
CXX      := g++
CXXFLAGS := -std=c++20 -g -Iinclude -Iinclude/imgui -Iinclude/rlimgui 
LDFLAGS  := -Llib -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 

# Directories and output
SRC_DIR  := src
OBJ_DIR  := obj
BIN      := app

# Source files (including .cxx!)
SRC := \
    src/main.cpp \
    include/imgui/imgui.cpp \
    include/imgui/imgui_draw.cpp \
    include/imgui/imgui_widgets.cpp \
    include/imgui/imgui_tables.cpp \
    include/imgui/imgui_demo.cpp \
    include/rlimgui/rlImGui.cpp 

# Object files (support both .cpp and .cxx)
OBJ := $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(filter %.cpp,$(SRC))) \
       $(patsubst %.cxx, $(OBJ_DIR)/%.o, $(filter %.cxx,$(SRC)))

# Default target
all: $(BIN)

# Linking
$(BIN): $(OBJ)
	$(CXX) $^ -o $@ $(LDFLAGS)

# Compiling for .cpp and .cxx
$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: %.cxx
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Run and clean
.PHONY: all clean run

run: $(BIN)
	./$(BIN)

clean:
	rm -rf $(OBJ_DIR) $(BIN)
