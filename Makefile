# ==============================================================================
# User-configurable options
# ==============================================================================
CONFIG ?= Release
STATIC ?= OFF
CPU_ARCH ?= native
JOBS ?= 4

# Test target filter (e.g. TEST_TARGET=neighborhood or TEST_TARGET="neighborhood option")
TEST_TARGET ?=

# Support JOBS=max or JOBS=all to use all CPU cores
ifeq ($(JOBS),max)
  override JOBS :=
endif
ifeq ($(JOBS),all)
  override JOBS :=
endif

CXX ?= g++
CC  ?= gcc
TOP_DIR := $(CURDIR)

# ==============================================================================
# Supported targets
# ==============================================================================
TARGETS := application example extra test

# ==============================================================================
# Default target (build all)
# ==============================================================================
.PHONY: all $(TARGETS) run-test clean
all: $(TARGETS)

# ==============================================================================
# Generic build rule for each target
# ==============================================================================
$(TARGETS):
	@echo "=== Building target: $@ ==="
	$(eval BUILD_DIR := $(TOP_DIR)/build/$@/$(CONFIG))
	mkdir -p $(BUILD_DIR)
	@echo "CMake configure..."
	cd $(BUILD_DIR) && \
	cmake \
	    -DCMAKE_BUILD_TYPE=$(CONFIG) \
	    -DCMAKE_CXX_COMPILER=$(CXX) \
	    -DCMAKE_C_COMPILER=$(CC) \
	    -DCPU_ARCH=$(CPU_ARCH) \
	    -DTOP_DIR=$(TOP_DIR) \
	    -DLINK_STATIC=$(STATIC) \
	    $(TOP_DIR)/cmake/$@
	@echo "Building..."
	$(eval BUILD_TARGET_FLAGS := $(if $(and $(filter test,$@),$(TEST_TARGET)),$(foreach t,$(TEST_TARGET),--target $(if $(filter test_%,$(t)),$(t),test_$(t))),))
	cmake --build $(BUILD_DIR) $(BUILD_TARGET_FLAGS) --parallel $(JOBS)

# ==============================================================================
# Run test executables via CTest (all or filtered by TEST_TARGET)
# ==============================================================================
.PHONY: run-test
run-test: test
	@echo "=== Running test executables via CTest ==="
	$(eval CTEST_REGEX := $(if $(TEST_TARGET),-R "^test_($(shell echo $(patsubst test_%,%,$(TEST_TARGET)) | tr ' ' '|'))",))
	ctest --test-dir $(TOP_DIR)/build/test/$(CONFIG) $(CTEST_REGEX) --output-on-failure -j $(JOBS)

# Shortcut to build and run specific tests (e.g. make test-neighborhood, make run-test-neighborhood)
test-%:
	$(MAKE) test TEST_TARGET=$*

run-test-%:
	$(MAKE) run-test TEST_TARGET=$*

# ==============================================================================
# Debug shortcut
# ==============================================================================
.PHONY: debug
debug:
	$(MAKE) all CONFIG=Debug

# ==============================================================================
# Clean
# ==============================================================================
.PHONY: clean
clean:
	@echo "=== Cleaning all build directories ==="
	rm -rf $(TOP_DIR)/build
