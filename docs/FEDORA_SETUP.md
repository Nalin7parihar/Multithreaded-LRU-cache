# Setup Guide for Fedora Linux

## Prerequisites Installation (Fedora)

### Install Build Tools

```bash
# Install CMake, GCC/G++, and Make
sudo dnf install -y cmake gcc gcc-c++ make

# Verify installations
cmake --version
g++ --version
make --version
```

### Alternative: Install Development Tools Group

```bash
# Install all development tools at once
sudo dnf groupinstall -y "Development Tools"

# Optionally add CMake if not included
sudo dnf install -y cmake
```

---

## Quick Build Steps (Fedora)

### Option 1: Using Build Script (Recommended)

```bash
cd /path/to/CPP_Project

# Make build script executable
chmod +x scripts/build.sh

# Build and run tests
./scripts/build.sh test

# Run benchmarks
./scripts/build.sh benchmark

# Full suite
./scripts/build.sh all
```

### Option 2: Manual CMake Build

```bash
cd /path/to/CPP_Project

# Create build directory
mkdir -p build && cd build

# Configure and build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)

# Run tests
./lru_tests

# Run benchmarks
./lru_benchmark
```

---

## Common Fedora Commands

### For Your Specific Setup

```bash
# Install dependencies
sudo dnf install -y cmake gcc-c++ make

# Navigate to project
cd ~/Documents/CPP_Project

# Build
./scripts/build.sh test

# Or manually
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make
./lru_tests
```

### Verify C++17 Support

```bash
g++ -std=c++17 --version
```

If version is GCC 7+, you're good to go.

---

## Troubleshooting on Fedora

### CMake not found
```bash
sudo dnf install -y cmake
```

### g++ not found
```bash
sudo dnf install -y gcc-c++
```

### Make not found
```bash
sudo dnf install -y make
```

### All at once
```bash
sudo dnf groupinstall -y "Development Tools" && sudo dnf install -y cmake
```

---

## Next Steps

Once tools are installed:

```bash
cd ~/Documents/CPP_Project
./scripts/build.sh all
```

This will:
1. Build the project in release mode
2. Run all 12 unit tests
3. Execute the benchmark suite with scalability analysis

Enjoy!
