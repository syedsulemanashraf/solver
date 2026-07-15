# Building BitSolver on Windows

Two toolchains are supported. **MinGW-w64 via MSYS2** is the easier path because
it uses the same GCC/Clang compiler the project was originally written for.
**MSVC** (Visual Studio) also works thanks to the compatibility shims added to
the source.

---

## Option A — MinGW-w64 via MSYS2 (recommended)

### 1. Install MSYS2

Download and run the installer from <https://www.msys2.org/>, then open the
**MSYS2 UCRT64** shell.

### 2. Install dependencies

```bash
pacman -Syu
pacman -S \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-openssl \
  mingw-w64-ucrt-x86_64-git
```

> CUDA and OpenCL are optional. If you have an NVIDIA GPU, install the
> [CUDA Toolkit](https://developer.nvidia.com/cuda-downloads) for Windows
> and the pacman package `mingw-w64-ucrt-x86_64-opencl-headers` for OpenCL.

### 3. Clone and build

```bash
git clone https://github.com/your-repo/BtcSolver.git
cd BtcSolver

cmake -S . -B build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The binary lands at `build/BitSolver.exe`.

### 4. Run

```bash
./build/BitSolver.exe --puzzle 66 --algorithm random --threads 8
```

---

## Option B — MSVC (Visual Studio 2019 / 2022)

### 1. Install prerequisites

| Tool | Where to get it |
|------|-----------------|
| Visual Studio 2019 or 2022 | <https://visualstudio.microsoft.com/> — select the **"Desktop development with C++"** workload |
| CMake ≥ 3.14 | Bundled with Visual Studio, or <https://cmake.org/download/> |
| Git | <https://git-scm.com/download/win> |
| OpenSSL (x64) | Easiest via **vcpkg** (see below) or [Shining Light Productions](https://slproweb.com/products/Win32OpenSSL.html) |

#### Installing OpenSSL with vcpkg

```powershell
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
C:\vcpkg\vcpkg install openssl:x64-windows
```

Set the environment variable so CMake picks it up automatically:

```powershell
$env:VCPKG_ROOT = "C:\vcpkg"
```

Or pass it explicitly at configure time:

```powershell
-DOPENSSL_ROOT_DIR="C:\vcpkg\installed\x64-windows"
```

### 2. Configure and build (Developer PowerShell)

Open a **Developer PowerShell for VS** (or `x64 Native Tools Command Prompt`):

```powershell
git clone https://github.com/your-repo/BtcSolver.git
cd BtcSolver

cmake -S . -B build `
      -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_TOOLCHAIN_FILE="C:/vcpkg/scripts/buildsystems/vcpkg.cmake"

cmake --build build --config Release --parallel
```

The binary lands at `build\Release\BitSolver.exe`.

### 3. Run

```powershell
.\build\Release\BitSolver.exe --puzzle 66 --algorithm random --threads 8
```

---

## Optional: CUDA (NVIDIA GPU)

1. Install the [CUDA Toolkit](https://developer.nvidia.com/cuda-downloads)
   (12.x recommended).
2. Make sure `nvcc` is on your `PATH` (`nvcc --version` should print a version).
3. Re-run CMake — it will detect CUDA automatically and compile `src/CUDASolver.cu`.

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Run with CUDA:

```powershell
.\build\Release\BitSolver.exe --puzzle 66 --gpu
```

---

## Optional: OpenCL (AMD / Intel GPU)

Install the GPU vendor's OpenCL runtime:

| Vendor | Package |
|--------|---------|
| NVIDIA | Included with the CUDA Toolkit |
| AMD    | [AMD Software / ROCm](https://www.amd.com/en/support) |
| Intel  | [Intel oneAPI Base Toolkit](https://www.intel.com/content/www/us/en/developer/tools/oneapi/base-toolkit.html) |

CMake will find OpenCL automatically once the runtime is installed.

---

## Troubleshooting

| Symptom | Fix |
|---------|-----|
| `Could NOT find OpenSSL` | Set `-DOPENSSL_ROOT_DIR=<path>` pointing to the folder that contains `include/openssl/ssl.h` |
| `EVP_ripemd160` returns `NULL` at runtime | Your OpenSSL 3.x install is missing the legacy provider. Install the full OpenSSL package, or use the vcpkg build which includes it. |
| `secp256k1` fetch fails | Ensure `git` is on `PATH` and you have internet access during configure. |
| MSVC `error C2719` on uint128 | You are on MSVC — the `uint128_t` struct shim in `Utils.hpp` should handle this automatically. Check that you are on C++17 (`/std:c++17`). |
| Linker error: `WSAStartup` / `CryptAcquireContext` | Add `-DCMAKE_BUILD_TYPE=Release` and make sure the CMake `ws2_32`/`crypt32` link step ran (requires the updated `CMakeLists.txt`). |
