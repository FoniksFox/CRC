# CRC Library

A header-only C++ library for CRC (Cyclic Redundancy Check) calculations.

## Overview

This library provides efficient policy-based CRC calculation functions with a clean, modern C++ interface. Header-only because it is heavily reliant on templates.

## Features

- Header-only design - no compilation required + templated design
- Optimized for embedded/firmware use
- Well-documented with Doxygen
- Comprehensive test coverage
- CMake integration ready

## Quick Start

### Installation

Since this is a header-only library, simply include the header file:

```cpp
#include "crc.hpp"

int main() {
    say_hello();  // Test function
    return 0;
}
```

### Using with CMake

Add this library to your CMake project:

```cmake
# In your CMakeLists.txt
add_subdirectory(path/to/crc)
target_link_libraries(your_target crc)
```

## API Documentation

Detailed API documentation is generated with Doxygen. To build and view the documentation:

```bash
doxygen Doxyfile
# Open docs/html/index.html in your browser
```

## Building (Development)

For development and testing:

```bash
# Configure
cmake --preset gcc-14.2.0-ucrt64

# Build
cmake --build out/build/gcc-14.2.0-ucrt64

# Run tests (when implemented)
ctest --test-dir out/build/gcc-14.2.0-ucrt64
```

## Usage Examples

```cpp
#include "crc.hpp"

// TODO: Add actual CRC calculation examples when implemented
```

## Requirements

- C++23 or later
- CMake 3.10+ (for building)
- Doxygen (for documentation generation)

---

For detailed API reference, see the [Doxygen documentation](docs/html/index.html).