.DEFAULT_GOAL := build
.RECIPEPREFIX := >
SHELL := /bin/bash
JOBS ?= 4
BUILD_DIR ?= build/win
AEROFLY_DIR ?=
.PHONY: setup build deploy test clean
setup:
>sudo apt-get update
>sudo apt-get install -y cmake ninja-build git gcc-mingw-w64-x86-64-posix g++-mingw-w64-x86-64-posix
build:
>cmake -S . -B "$(BUILD_DIR)" -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-x64.cmake -DCMAKE_BUILD_TYPE=Release -DPAP3_BUILD_TESTS=OFF
>cmake --build "$(BUILD_DIR)" --parallel "$(JOBS)"
deploy: build
>test -n "$(AEROFLY_DIR)" || { echo 'Set AEROFLY_DIR to your Aerofly FS 4 Documents directory'; exit 1; }
>mkdir -p "$(AEROFLY_DIR)/external_dll"
>cp "$(BUILD_DIR)/winctrl-pap3.dll" "$(AEROFLY_DIR)/external_dll/"
test:
>cmake -S . -B build/test -DPAP3_BUILD_TESTS=ON
>cmake --build build/test
>ctest --test-dir build/test --output-on-failure
clean:
>rm -rf build
