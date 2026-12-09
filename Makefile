.PHONY: all debug release test test-debug test-release clean help

EXE_NAME = rero

all: debug

debug:
	cmake --build --preset gcc-debug

release:
	cmake --build --preset gcc-release

test-debug: debug
	ctest --preset test-debug

test-release: release
	ctest --preset test-release

run-debug:
	./build/gcc-debug/bin/$(EXE_NAME)

run-release:
	./build/gcc-release/bin/$(EXE_NAME)

clean:
	cmake -E rm -rf build/

help:
	@echo "Available make targets:"
	@echo "  make debug         - Build project (debug)"
	@echo "  make run-debug     - Run project (debug)"
	@echo "  make test-debug    - Build and run tests (debug)"
	@echo "  make release       - Build project (release)"
	@echo "  make run-release   - Run project (release)"
	@echo "  make test-release  - Build and run tests (release)"
	@echo "  make clean         - Clean build directory"