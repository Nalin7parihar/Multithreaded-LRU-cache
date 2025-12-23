#!/bin/bash

##############################################################################
# Build Script for Thread-Safe LRU Cache Project
# 
# Usage:
#   ./build.sh              # Build in Release mode
#   ./build.sh debug        # Build in Debug mode
#   ./build.sh clean        # Clean build artifacts
#   ./build.sh test         # Build and run tests
#   ./build.sh benchmark    # Build and run benchmarks
#   ./build.sh all          # Build, test, and benchmark
##############################################################################

set -e  # Exit on first error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
# PROJECT_DIR should point to the repo root (one level above scripts/)
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"
BUILD_TYPE="Release"
NUM_JOBS=$(nproc || echo 4)

# Functions
print_header() {
    echo -e "${BLUE}╔════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║${NC} $1"
    echo -e "${BLUE}╚════════════════════════════════════════════════════════════╝${NC}"
}

print_status() {
    echo -e "${GREEN}✓${NC} $1"
}

print_error() {
    echo -e "${RED}✗${NC} $1"
}

print_info() {
    echo -e "${YELLOW}ℹ${NC} $1"
}

# Main script
main() {
    local command="${1:-build}"

    case "$command" in
        debug)
            print_header "Building in Debug Mode"
            build_project "Debug"
            ;;
        release)
            print_header "Building in Release Mode"
            build_project "Release"
            ;;
        clean)
            print_header "Cleaning Build Artifacts"
            clean_build
            ;;
        test)
            print_header "Building and Running Unit Tests"
            build_project "Release"
            run_tests
            ;;
        benchmark)
            print_header "Building and Running Benchmarks"
            build_project "Release"
            run_benchmark
            ;;
        all)
            print_header "Full Build, Test, and Benchmark Suite"
            build_project "Release"
            run_tests
            run_benchmark
            ;;
        help)
            print_help
            ;;
        *)
            print_error "Unknown command: $command"
            print_help
            exit 1
            ;;
    esac
}

build_project() {
    local build_type="$1"
    
    print_info "Build Type: $build_type"
    print_info "Number of Jobs: $NUM_JOBS"
    print_info "Build Directory: $BUILD_DIR"

    # Create build directory
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"

    # Run CMake
    print_status "Running CMake configuration..."
    cmake -DCMAKE_BUILD_TYPE="$build_type" \
          -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
          "$PROJECT_DIR"

    # Build project
    print_status "Compiling project (using $NUM_JOBS jobs)..."
    make -j"$NUM_JOBS"

    print_status "Build completed successfully!"
    echo ""
    ls -lh lru_benchmark lru_tests 2>/dev/null || true
}

clean_build() {
    if [ -d "$BUILD_DIR" ]; then
        print_status "Removing build directory..."
        rm -rf "$BUILD_DIR"
        print_status "Build artifacts cleaned!"
    else
        print_info "Build directory not found, nothing to clean"
    fi
}

run_tests() {
    if [ ! -f "$BUILD_DIR/lru_tests" ]; then
        print_error "Tests executable not found. Building first..."
        build_project "Release"
    fi

    echo ""
    print_status "Running unit tests..."
    echo ""
    
    cd "$BUILD_DIR"
    ./lru_tests

    if [ $? -eq 0 ]; then
        print_status "All tests passed!"
    else
        print_error "Tests failed!"
        exit 1
    fi
}

run_benchmark() {
    if [ ! -f "$BUILD_DIR/lru_benchmark" ]; then
        print_error "Benchmark executable not found. Building first..."
        build_project "Release"
    fi

    echo ""
    print_status "Running benchmarks..."
    echo ""
    
    cd "$BUILD_DIR"
    ./lru_benchmark

    if [ $? -eq 0 ]; then
        print_status "Benchmarks completed successfully!"
    else
        print_error "Benchmarks failed!"
        exit 1
    fi
}

print_help() {
    cat << EOF
${BLUE}Thread-Safe LRU Cache - Build Script${NC}

${BLUE}Usage:${NC}
    ./build.sh [COMMAND]

${BLUE}Commands:${NC}
    debug              Build with debug symbols and no optimization
    release            Build with optimization (default)
    clean              Remove all build artifacts
    test               Build (release) and run unit tests
    benchmark          Build (release) and run benchmarks
    all                Full suite: build, test, and benchmark
    help               Show this help message

${BLUE}Examples:${NC}
    ./build.sh                 # Build in release mode
    ./build.sh debug           # Build in debug mode
    ./build.sh test            # Build and run tests
    ./build.sh clean && ./build.sh all  # Full rebuild with tests

${BLUE}Build Configuration:${NC}
    Build Directory: $BUILD_DIR
    Number of Jobs: $NUM_JOBS cores
    Default Build Type: Release

${BLUE}For more information, see:${NC}
    • README.md - Project overview and quick start
    • docs/DESIGN.md - Architecture and design decisions
    • docs/PERFORMANCE.md - Benchmarking guide

EOF
}

# Run main function
main "$@"
