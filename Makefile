CC        := gcc
CXX       := g++
CFLAGS    := -Wall -Wextra -Wpedantic -std=c11 -Iinclude
CXXFLAGS  := -Wall -Wextra -Wpedantic -std=c++17 -Iinclude
TEST_LIBS := -lgtest -lgtest_main -pthread

BUILD     := build
TARGET    := $(BUILD)/maintenance_tracker
TEST_BIN  := $(BUILD)/run_tests

SRC       := $(wildcard src/*.c)
OBJ       := $(patsubst src/%.c,$(BUILD)/%.o,$(SRC))
LIB_OBJ   := $(filter-out $(BUILD)/main.o,$(OBJ))
TEST_SRC  := $(wildcard tests/*.cpp)
TEST_OBJ  := $(patsubst tests/%.cpp,$(BUILD)/%.o,$(TEST_SRC))

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $^ -o $@

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/%.o: tests/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TEST_BIN): $(LIB_OBJ) $(TEST_OBJ)
	$(CXX) $^ -o $@ $(TEST_LIBS)

$(BUILD):
	mkdir -p $(BUILD)

run: all
	./$(TARGET)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD)

-include $(OBJ:.o=.d) $(TEST_OBJ:.o=.d)
