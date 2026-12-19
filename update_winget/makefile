
# ========================
# Project configuration
# ========================
TARGET_BASE := update_winget
CC  := gcc
CXX := g++

SRC_DIR      := src
OBJ_BASE_DIR := obj
BIN_DIR      := bin

# Custom include directories, libraries and flags
INCLUDE_DIRS :=
LIB_DIRS     :=
CUSTOM_LIBS  :=
CUSTOM_FLAGS :=

# ========================
# Language standards
# ========================
C_STD   ?= c17
CXX_STD ?= c++17

# ========================
# Configurable warning flags
# ========================
WALL      ?= true
WERROR    ?= true
WEXTRA    ?= true
WPEDANTIC ?= false
WSHADOW   ?= false

WARNING_FLAGS := $(if $(filter true,$(WALL)),-Wall) \
                 $(if $(filter true,$(WERROR)),-Werror) \
                 $(if $(filter true,$(WEXTRA)),-Wextra) \
                 $(if $(filter true,$(WPEDANTIC)),-Wpedantic) \
                 $(if $(filter true,$(WSHADOW)),-Wshadow)

STD_FLAGS     := -std=$(C_STD)
CXX_STD_FLAGS := -std=$(CXX_STD)

# ========================
# OS detection
# ========================
ifeq ($(OS),Windows_NT)
    PLATFORM := Windows
else
    UNAME_S := $(shell uname -s)

    ifeq ($(UNAME_S),Linux)
        PLATFORM := Linux
    else ifeq ($(UNAME_S),Darwin)
        PLATFORM := macOS
    else
        PLATFORM := Unknown
    endif
endif

ifeq ($(PLATFORM),Unknown)
    $(error Unsupported platform: $(UNAME_S))
endif

# ========================
# Build configuration
# ========================
MODE ?= release

OBJ_DIR := $(OBJ_BASE_DIR)/$(PLATFORM)/$(MODE)

ifeq ($(PLATFORM),Windows)
    SHELL := cmd.exe
    TARGET := $(BIN_DIR)/$(TARGET_BASE).exe
    TARGET_NATIVE := $(BIN_DIR)\$(TARGET_BASE).exe

    MKDIR_OBJ  = if not exist "$(OBJ_DIR)" mkdir "$(OBJ_DIR)"
    MKDIR_BIN  = if not exist "$(BIN_DIR)" mkdir "$(BIN_DIR)"
    RM_TARGET  = if exist "$(TARGET_NATIVE)" del /q "$(TARGET_NATIVE)"
    RUN_CMD    = "$(CURDIR)/$(TARGET)"
    BLANK_CMD  = echo.
else
    TARGET := $(BIN_DIR)/$(TARGET_BASE)

    MKDIR_OBJ  = mkdir -p "$(OBJ_DIR)"
    MKDIR_BIN  = mkdir -p "$(BIN_DIR)"
    RM_TARGET  = rm -f "$(TARGET)"
    RUN_CMD    = "$(CURDIR)/$(TARGET)"
    BLANK_CMD  = echo
endif

# ========================
# Include and library paths
# ========================
INCLUDES := -Iinclude $(addprefix -I,$(INCLUDE_DIRS))
LIB_PATHS := $(addprefix -L,$(LIB_DIRS))
LDFLAGS   := $(LIB_PATHS) $(CUSTOM_LIBS)

# ========================
# Build modes
# ========================
ifeq ($(MODE),debug)
    CFLAGS   := $(STD_FLAGS) $(WARNING_FLAGS) $(CUSTOM_FLAGS) -Og -g -D_DEBUG
    CXXFLAGS := $(CXX_STD_FLAGS) $(WARNING_FLAGS) $(CUSTOM_FLAGS) -Og -g -D_DEBUG
else ifeq ($(MODE),release)
    CFLAGS   := $(STD_FLAGS) $(WARNING_FLAGS) $(CUSTOM_FLAGS) -O2 -DNDEBUG
    CXXFLAGS := $(CXX_STD_FLAGS) $(WARNING_FLAGS) $(CUSTOM_FLAGS) -O2 -DNDEBUG
else
    $(error Invalid MODE '$(MODE)'. Use debug or release)
endif

# ========================
# Source discovery
# ========================
C_SOURCES   := $(wildcard $(SRC_DIR)/*.c)
CPP_SOURCES := $(wildcard $(SRC_DIR)/*.cpp)

C_OBJECTS   := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(C_SOURCES))
CPP_OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(CPP_SOURCES))

OBJECTS := $(C_OBJECTS) $(CPP_OBJECTS)
DEPS    := $(OBJECTS:.o=.d)

# Use C++ linker if C++ sources exist
ifeq ($(strip $(CPP_SOURCES)),)
    LINKER := $(CC)
else
    LINKER := $(CXX)
endif

# ========================
# Targets
# ========================
.PHONY: all build debug release run debug-run clean clean-output purge help info build-info

all: build

build: build-info $(TARGET)

debug:
	@$(MAKE) MODE=debug build

release:
	@$(MAKE) MODE=release build

run: build
	@$(BLANK_CMD)
	@echo Running $(TARGET)...
	@$(RUN_CMD)

debug-run: debug
	@$(BLANK_CMD)
	@echo Running debug $(TARGET)...
	@$(RUN_CMD)

# ========================
# Information
# ========================
info:
	@$(BLANK_CMD)
	@echo ============================
	@echo Platform: $(PLATFORM)
	@echo C Standard: $(C_STD)
	@echo C++ Standard: $(CXX_STD)
	@echo Warning Flags: $(WARNING_FLAGS)
	@echo Build Mode: $(MODE)
	@echo ============================

build-info:
	@$(BLANK_CMD)
	@echo ============================
	@echo Build Mode: $(MODE)
	@echo Platform: $(PLATFORM)
	@echo C Standard: $(C_STD)
	@echo C++ Standard: $(CXX_STD)
	@echo Object Dir: $(OBJ_DIR)
	@echo ============================

# ========================
# Linking
# ========================
$(TARGET): $(OBJECTS) | $(BIN_DIR)
	@$(BLANK_CMD)
	@echo Linking...
	$(LINKER) $(OBJECTS) $(LDFLAGS) -o "$@"
	@echo Done: $@

# ========================
# Compilation
# ========================
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	@echo Compiling C $< ...
	$(CC) $(CFLAGS) $(INCLUDES) -MMD -MP -c "$<" -o "$@"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@echo Compiling C++ $< ...
	$(CXX) $(CXXFLAGS) $(INCLUDES) -MMD -MP -c "$<" -o "$@"

# ========================
# Directory creation
# ========================
$(OBJ_DIR):
	@$(MKDIR_OBJ)

$(BIN_DIR):
	@$(MKDIR_BIN)

# ========================
# Dependency tracking
# ========================
-include $(DEPS)

# ========================
# Cleanup
# ========================
clean:
	@echo Cleaning build artifacts for $(PLATFORM)...
ifeq ($(PLATFORM),Windows)
	@if exist "$(OBJ_BASE_DIR)\$(PLATFORM)" rmdir /s /q "$(OBJ_BASE_DIR)\$(PLATFORM)" 2>nul
	@if exist "$(TARGET_NATIVE)" del /q /f "$(TARGET_NATIVE)" 2>nul
	@if exist "$(OBJ_BASE_DIR)" rmdir "$(OBJ_BASE_DIR)" 2>nul
	@if exist "$(BIN_DIR)" rmdir "$(BIN_DIR)" 2>nul
else
	@rm -rf "$(OBJ_BASE_DIR)/$(PLATFORM)"
	@rmdir "$(OBJ_BASE_DIR)" 2>/dev/null || true
	@rm -f "$(TARGET)"
	@rmdir "$(BIN_DIR)" 2>/dev/null || true
endif
	@echo Done.

clean-output:
	@echo Removing output file...
	@$(RM_TARGET)
	@echo Done.

purge:
	@echo Removing ALL build artifacts...
ifeq ($(PLATFORM),Windows)
	@if exist "$(OBJ_BASE_DIR)" rmdir /s /q "$(OBJ_BASE_DIR)"
	@if exist "$(BIN_DIR)" rmdir /s /q "$(BIN_DIR)"
else
	@rm -rf "$(OBJ_BASE_DIR)" "$(BIN_DIR)"
endif
	@echo Done.

# ========================
# Help
# ========================
help:
	@$(BLANK_CMD)
	@echo Available targets:
	@echo   make              - Build release
	@echo   make debug        - Build debug
	@echo   make release      - Build release
	@echo   make run          - Build and run release
	@echo   make debug-run    - Build and run debug
	@echo   make clean        - Clean current platform
	@echo   make clean-output - Remove executable
	@echo   make purge        - Remove all build artifacts
	@echo   make info         - Show configuration
	@echo.
	@echo Configurable flags:
	@echo   WALL=$(WALL)
	@echo   WERROR=$(WERROR)
	@echo   WEXTRA=$(WEXTRA)
	@echo   WPEDANTIC=$(WPEDANTIC)
	@echo   WSHADOW=$(WSHADOW)
	@echo.
	@echo Example:
	@echo   make WERROR=false WSHADOW=true
	@echo   make C_STD=c11 MODE=debug

