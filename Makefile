# ============================
# Project
# ============================
PROJECT := coup
SRC_DIR := src
BUILD_DIR := build
BIN_DIR := bin
SHADER_DIR := shaders

# ============================
# OS detection
# ============================
UNAME_S := $(shell uname -s)

# ============================
# Vulkan SDK Path (macOS)
# Override: make VULKAN_SDK=/path/to/VulkanSDK/...
# ============================
VULKAN_SDK ?= $(HOME)/VulkanSDK/1.4.335.0/macOS

# ============================
# Homebrew prefix (macOS)
# ============================
BREW_PREFIX := $(shell brew --prefix 2>/dev/null)

# ============================
# Compiler
# ============================
CXX := clang++
CXXFLAGS := -std=c++20 -Wall -Wextra -O2

# ============================
# Includes
# ============================
INCLUDES := \
	-I$(SRC_DIR) \
	-Iexternal \
	-Iexternal/stb

# ============================
# Libraries
# ============================
LIBS :=
RPATH_FLAG :=
RUN_ENV :=

# ============================
# Platform-specific config
# ============================
ifeq ($(UNAME_S),Darwin)
	CXXFLAGS += -DMACOS
	INCLUDES += -I$(BREW_PREFIX)/include -I$(VULKAN_SDK)/include
	LIBS += -L$(BREW_PREFIX)/lib -lglfw -L$(VULKAN_SDK)/lib -lvulkan
	RPATH_FLAG := -Wl,-rpath,$(VULKAN_SDK)/lib
	RUN_ENV := DYLD_LIBRARY_PATH=$(VULKAN_SDK)/lib:$$DYLD_LIBRARY_PATH
endif

ifeq ($(UNAME_S),Linux)
	CXXFLAGS += -DLINUX
	LIBS += -lglfw -lvulkan
endif

ifeq ($(OS),Windows_NT)
	CXXFLAGS += -DWINDOWS
	PROJECT := coup.exe
	LIBS += -lglfw3 -lvulkan-1
endif

# ============================
# Source Files
# ============================
SRCS := $(shell find $(SRC_DIR) -name "*.cpp")
OBJS := $(SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)

# ============================
# Targets
# ============================
all: shaders $(BIN_DIR)/$(PROJECT)

$(BIN_DIR)/$(PROJECT): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(OBJS) -o $@ $(LIBS) $(RPATH_FLAG)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# ============================
# Shaders
# ============================
shaders:
	@mkdir -p $(SHADER_DIR)/compiled
	glslc $(SHADER_DIR)/sprite.vert -o $(SHADER_DIR)/compiled/sprite.vert.spv
	glslc $(SHADER_DIR)/sprite.frag -o $(SHADER_DIR)/compiled/sprite.frag.spv
	glslc $(SHADER_DIR)/triangle.vert -o $(SHADER_DIR)/compiled/triangle.vert.spv
	glslc $(SHADER_DIR)/triangle.frag -o $(SHADER_DIR)/compiled/triangle.frag.spv


# ============================
# Clean
# ============================
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

# ============================
# Run
# ============================
run: all
	$(RUN_ENV) ./$(BIN_DIR)/$(PROJECT)

.PHONY: all shaders clean run
