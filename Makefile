# ==============================================================================
# User-configurable options
# ==============================================================================
CONFIG ?= Release
STATIC ?= OFF
CPU_ARCH ?= native
JOBS ?= 4
PGO ?= OFF
PGO_TIME_LIMIT ?= 30
PGO_INSTANCE_DIR ?=
PYTHON ?= python3

# Test target filter (e.g. TEST_TARGET=neighborhood or TEST_TARGET="neighborhood option")
TEST_TARGET ?=
GCOVR ?= gcovr
GCOV ?= $(if $(findstring g++,$(CXX)),$(subst g++,gcov,$(CXX)),gcov)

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
.PHONY: all $(TARGETS) run-test coverage clean
all: $(TARGETS)

# ==============================================================================
# Generic build rule for each target
# ==============================================================================
$(TARGETS):
ifeq ($(PGO),ON)
	@if [ "$@" = "application" ]; then \
		echo "=== Building target: $@ (PGO=ON) ==="; \
		$(PYTHON) $(TOP_DIR)/script/build_pgo.py \
			--top-dir "$(TOP_DIR)" \
			--config "$(CONFIG)" \
			--cc "$(CC)" \
			--cxx "$(CXX)" \
			--cpu-arch "$(CPU_ARCH)" \
			--static "$(STATIC)" \
			--jobs "$(JOBS)" \
			--time-limit "$(PGO_TIME_LIMIT)" \
			$(if $(PGO_INSTANCE_DIR),--instance-dir "$(PGO_INSTANCE_DIR)",); \
	else \
		echo "=== Building target: $@ (PGO is only applied to application) ==="; \
		mkdir -p "$(TOP_DIR)/build/$@/$(CONFIG)"; \
		cd "$(TOP_DIR)/build/$@/$(CONFIG)" && \
		cmake \
			-DCMAKE_BUILD_TYPE=$(CONFIG) \
			-DCMAKE_CXX_COMPILER=$(CXX) \
			-DCMAKE_C_COMPILER=$(CC) \
			-DCPU_ARCH=$(CPU_ARCH) \
			-DTOP_DIR=$(TOP_DIR) \
			-DLINK_STATIC=$(STATIC) \
			-DPGO_MODE=OFF \
			$(TOP_DIR)/cmake/$@; \
		cmake --build "$(TOP_DIR)/build/$@/$(CONFIG)" $(if $(and $(filter test,$@),$(TEST_TARGET)),$(foreach t,$(TEST_TARGET),--target $(if $(filter test_%,$(t)),$(t),test_$(t))),) --parallel $(JOBS); \
	fi
else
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
	    -DPGO_MODE=OFF \
	    $(TOP_DIR)/cmake/$@
	@echo "Building..."
	$(eval BUILD_TARGET_FLAGS := $(if $(and $(filter test,$@),$(TEST_TARGET)),$(foreach t,$(TEST_TARGET),--target $(if $(filter test_%,$(t)),$(t),test_$(t))),))
	cmake --build $(BUILD_DIR) $(BUILD_TARGET_FLAGS) --parallel $(JOBS)
endif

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
# Code coverage via GCC gcov + gcovr (all or filtered by TEST_TARGET)
# ==============================================================================
.PHONY: coverage
coverage:
	@echo "=== Building and running tests with code coverage ==="
	$(eval COV_BUILD_DIR := $(TOP_DIR)/build/test/Coverage)
	$(eval COV_REPORT_DIR := $(COV_BUILD_DIR)/coverage_report)
	mkdir -p $(COV_BUILD_DIR) $(COV_REPORT_DIR)
	cd $(COV_BUILD_DIR) && \
	cmake \
		-DCMAKE_BUILD_TYPE=Debug \
		-DCMAKE_CXX_COMPILER=$(CXX) \
		-DCMAKE_C_COMPILER=$(CC) \
		-DCPU_ARCH=none \
		-DTOP_DIR=$(TOP_DIR) \
		-DLINK_STATIC=OFF \
		-DPGO_MODE=OFF \
		-DENABLE_COVERAGE=ON \
		$(TOP_DIR)/cmake/test
	$(eval COV_TARGET_FLAGS := $(if $(TEST_TARGET),$(foreach t,$(TEST_TARGET),--target $(if $(filter test_%,$(t)),$(t),test_$(t))),))
	cmake --build $(COV_BUILD_DIR) $(COV_TARGET_FLAGS) --parallel $(JOBS)
	find $(COV_BUILD_DIR) -name '*.gcda' -delete
	$(eval COV_CTEST_REGEX := $(if $(TEST_TARGET),-R "^test_($(shell echo $(patsubst test_%,%,$(TEST_TARGET)) | tr ' ' '|'))",))
	ctest --test-dir $(COV_BUILD_DIR) $(COV_CTEST_REGEX) --output-on-failure -j $(JOBS)
	$(GCOVR) \
		--root $(TOP_DIR) \
		--filter $(TOP_DIR)/printemps/ \
		--gcov-executable $(GCOV) \
		--exclude-throw-branches \
		--gcov-ignore-parse-errors=negative_hits.warn_once_per_file \
		--txt \
		--print-summary \
		--html-details $(COV_REPORT_DIR)/index.html \
		--html-title "Printemps Code Coverage" \
		$(if $(JOBS),-j $(JOBS),) \
		$(COV_BUILD_DIR)
	@echo "=== Coverage report: $(COV_REPORT_DIR)/index.html ==="

coverage-%:
	$(MAKE) coverage TEST_TARGET=$*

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
