.PHONY: all build test bench clean

BUILD_DIR ?= build
BUILD_TYPE ?= Release

all: build

$(BUILD_DIR)/Makefile:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

build: $(BUILD_DIR)/Makefile
	cmake --build $(BUILD_DIR) -j

test: build
	./$(BUILD_DIR)/test/test_basic
	./$(BUILD_DIR)/test/test_seq
	./$(BUILD_DIR)/test/test_random

bench: build
	@echo "Собраны исполняемые файлы для бенчмаркинга:"
	@echo "  ./$(BUILD_DIR)/bench/io-load"
	@echo "  ./$(BUILD_DIR)/bench/vtpc_loader_optimal"

clean:
	rm -rf $(BUILD_DIR)
