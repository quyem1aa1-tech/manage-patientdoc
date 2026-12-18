.DEFAULT_GOAL := help
SHELL         := /usr/bin/env bash

.PHONY: help build test format tidy clean gen run run-%

## help: Show this help message
help:
	@echo "Usage: make [target]"
	@echo ""
	@echo "Available targets:"
	@grep -E '^## [a-zA-Z0-9_%-]+: .*$$' $(MAKEFILE_LIST) | \
		awk 'BEGIN {FS = "(: |## )"}; {printf "  \033[36m%-12s\033[0m %s\n", $$2, $$3}'

## update: cmake --build build/debug
update:
	@cmake --build build/debug

## build: Configure and build the project (Debug mode)
build:
	@cmake --preset debug
	@cmake --build --preset debug

## tidy: Run static analysis with clang-tidy
tidy:
	@if [ ! -f "build/debug/compile_commands.json" ]; then \
		echo "compile_commands.json not found. Configuring CMake first..."; \
		cmake --preset debug;
	fi
	clang-tidy $$(find src/ -name "*.cpp" -o -name "*.hpp") -p build/
	@echo "Static analysis completed."

## clean: Remove all build artifacts
clean:
	@rm -rf build/
	@echo "Cleaned build directory."

## gen-sample: Generate mock student dataset
gen-sample:
	@python3 scripts/gen_sample.py
	@echo "Test sample data generated."

## run-%: Pattern rule matching any test identifier

run: 
	./scripts/run_local.sh
run-%:
	@bash scripts/run.sh $*