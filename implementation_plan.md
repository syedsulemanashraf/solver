# BitSolver - Bitcoin Puzzle Solver Implementation Plan (Updated)

## Overview
BitSolver is a high-performance C++ application designed to solve Bitcoin puzzles. 

**v2.0 Updates**:
- **libsecp256k1**: Replacing OpenSSL with the highly optimized Bitcoin Core library for massive CPU speedup.
- **CUDA Support**: Adding architecture for NVIDIA GPU acceleration (Linux/Windows targets).

## Architecture Updates

### 1. Dependencies
- **libsecp256k1**: Integrated via CMake FetchContent.
- **CUDA**: Optional dependency found via standard CMake modules.

### 2. Modules
- **Crypto (Refactored)**:
    - Replaces `EC_POINT` (OpenSSL) with `secp256k1_ge` / `secp256k1_gej` (Group Element Jacobian) raw arithmetic for internal loops if accessible, or standard public API `secp256k1_ec_pubkey_create` for safety, though internal modules are faster for sequential incrementing.
    - *Decision*: We will link statically acts `secp256k1` and use the public API for initialization, but for the "Step" function, we might want to use the precomputed context if the library exposes it, or just use `secp256k1_ec_pubkey_tweak_add` which is designed exactly for `P = P + G`.

- **CUDASolver**:
    - New `.cu` file for CUDA kernels.
    - Implements a basic parallel search kernel.

## Step-by-Step Implementation

1.  **CMake Upgrade**: Add `FetchContent` for `libsecp256k1`. Add CUDA detection.
2.  **Crypto Upgrade**: Rewrite `src/Crypto.cpp` to use `secp256k1` context and `tweak_add` for fast stepping.
3.  **CUDA Module**: Create `src/CUDASolver.cu` and `include/CUDASolver.hpp`.
4.  **Main Logic**: Integrate `CUDASolver` into `main.cpp` behind a runtime check.

## Progress
- [x] Basic CPU Solver (OpenSSL)
- [ ] libsecp256k1 Integration
- [ ] CUDA Integration
