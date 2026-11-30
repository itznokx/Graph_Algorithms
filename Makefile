CXX := g++
CXXFLAGS_BASE := -std=c++17 -Wall -Wextra -O2 -MMD -MP
INCLUDES := -Isrc/lib/cpp -isystem third_party/raygui

LIBNAME := visualizer-lib
RAYLIB_INC := -isystem ./$(LIBNAME)/build/external/raylib-master/src/
RAYLIB_LIB := -L./$(LIBNAME)/build/external/raylib-master/src/ -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

BUILD_DIR := build

CORE_SRCS := $(wildcard src/lib/cpp/core/*.cpp)
ALGO_SRCS := $(wildcard src/lib/cpp/algo/*.cpp)
VIZ_HEADLESS_SRCS := $(wildcard src/lib/cpp/viz/apply.cpp src/lib/cpp/viz/player.cpp)
VIZ_GUI_SRCS := $(filter-out $(VIZ_HEADLESS_SRCS),$(wildcard src/lib/cpp/viz/*.cpp))
UI_HEADLESS_SRCS := $(wildcard src/lib/cpp/ui/graph_io.cpp)
UI_SRCS := $(wildcard src/lib/cpp/ui/*.cpp)
APP_SRCS := $(wildcard src/app/*.cpp)
TEST_SRCS := $(wildcard tests/*.cpp)

TEST_SRCS_ALL := $(CORE_SRCS) $(ALGO_SRCS) $(VIZ_HEADLESS_SRCS) $(UI_HEADLESS_SRCS) $(TEST_SRCS)
APP_SRCS_ALL := $(CORE_SRCS) $(ALGO_SRCS) $(VIZ_HEADLESS_SRCS) $(VIZ_GUI_SRCS) $(UI_SRCS) $(APP_SRCS)

TEST_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/obj/test/%.o,$(TEST_SRCS_ALL))
APP_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/obj/app/%.o,$(APP_SRCS_ALL))

TEST_DEPS := $(TEST_OBJS:.o=.d)
APP_DEPS := $(APP_OBJS:.o=.d)

.PHONY: all test app run clean

all: app

$(BUILD_DIR)/obj/test/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS_BASE) -Isrc/lib/cpp $< -c -o $@

$(BUILD_DIR)/obj/app/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS_BASE) $(INCLUDES) $(RAYLIB_INC) $< -c -o $@

$(BUILD_DIR)/test_runner: $(TEST_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS_BASE) $^ -o $@

$(BUILD_DIR)/app: $(APP_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS_BASE) $^ $(RAYLIB_LIB) -o $@

test: $(BUILD_DIR)/test_runner
	./$(BUILD_DIR)/test_runner

app: $(BUILD_DIR)/app

run: app
	./$(BUILD_DIR)/app

clean:
	rm -rf $(BUILD_DIR) output

-include $(TEST_DEPS) $(APP_DEPS)
