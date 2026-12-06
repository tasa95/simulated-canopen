# Convenience wrapper around CMake.
# CMakeLists.txt stays the single source of truth for sources and options.

BUILD_DIR  ?= build
BUILD_TYPE ?= Debug
CAN_IFACE  ?= vcan0
NODE_ID    ?= 10
JOBS       ?= $(shell nproc)

# Use Ninja when available, otherwise CMake's default generator.
GENERATOR  ?= $(if $(shell command -v ninja 2>/dev/null),Ninja,Unix Makefiles)

CMAKE       ?= cmake
EXAMPLE_BIN := $(BUILD_DIR)/simulated_canopen_example

.DEFAULT_GOAL := build

.PHONY: help configure build rebuild release run clean distclean \
        check-root vcan-up vcan-down send-sdo candump e2e lint

help: ## Show this help
	@grep -E '^[a-zA-Z0-9_-]+:.*?## ' $(MAKEFILE_LIST) | \
		awk 'BEGIN {FS = ":.*?## "}; {printf "  \033[36m%-12s\033[0m %s\n", $$1, $$2}'
	@echo ""
	@echo "Variables: BUILD_DIR=$(BUILD_DIR) BUILD_TYPE=$(BUILD_TYPE) GENERATOR=\"$(GENERATOR)\""
	@echo "           CAN_IFACE=$(CAN_IFACE) NODE_ID=$(NODE_ID) (hex)"

$(BUILD_DIR)/CMakeCache.txt:
	$(CMAKE) -S . -B $(BUILD_DIR) -G "$(GENERATOR)" -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

configure: ## Run CMake configuration (always re-runs)
	$(CMAKE) -S . -B $(BUILD_DIR) -G "$(GENERATOR)" -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

build: $(BUILD_DIR)/CMakeCache.txt ## Build the library and the example (default)
	$(CMAKE) --build $(BUILD_DIR) -j $(JOBS)

rebuild: distclean build ## Delete the build directory and build from scratch

release: ## Build in Release mode into build-release/
	$(MAKE) build BUILD_DIR=build-release BUILD_TYPE=Release

run: build ## Run the example on CAN_IFACE
	./$(EXAMPLE_BIN) $(CAN_IFACE)

clean: ## Remove compiled objects (keep CMake configuration)
	@if [ -f $(BUILD_DIR)/CMakeCache.txt ]; then $(CMAKE) --build $(BUILD_DIR) --target clean; fi

distclean: ## Remove the whole build directory
	rm -rf $(BUILD_DIR)

# --- Virtual CAN bus (requires sudo and can-utils) -------------------------

# Targets that need root privileges must be run with "sudo make <target>".
check-root:
	@if [ "$$(id -u)" -ne 0 ]; then \
		echo "WARNING: '$(or $(MAKECMDGOALS),$@)' requires root privileges (current UID: $$(id -u))." >&2; \
		echo "         Run: sudo make $(MAKECMDGOALS)" >&2; \
		exit 1; \
	fi

vcan-up: check-root ## Create and bring up the virtual CAN interface CAN_IFACE (sudo make)
	@[ -d /sys/module/vcan ] || modprobe vcan
	@ip link show $(CAN_IFACE) >/dev/null 2>&1 || ip link add dev $(CAN_IFACE) type vcan
	ip link set up $(CAN_IFACE)

vcan-down: check-root ## Delete the virtual CAN interface CAN_IFACE (sudo make)
	-ip link delete $(CAN_IFACE)

send-sdo: ## Send the SDO request expected by the example (0x600 + NODE_ID)
	cansend $(CAN_IFACE) $(shell printf '%03X' $$((0x600 + 0x$(NODE_ID))))#2F00100000000000

candump: ## Display all frames on CAN_IFACE
	candump -tz $(CAN_IFACE)

e2e: build ## Run the end-to-end smoke test on CAN_IFACE (needs vcan-up)
	./scripts/e2e_smoke.sh $(EXAMPLE_BIN) $(CAN_IFACE)

lint: build ## Check the naming convention with clang-tidy (see .clang-tidy)
	clang-tidy -p $(BUILD_DIR) --quiet $(wildcard *.cpp */*.cpp)
