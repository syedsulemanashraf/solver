cmake_minimum_required(VERSION 3.14)
project(BitSolver LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
enable_language(C)

# Set output directories to build folder
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# ---------------------------------------------------------------------------
# Platform-specific compiler flags
# ---------------------------------------------------------------------------
if(MSVC)
    # Disable warnings about unsafe CRT functions and POSIX name deprecation
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
    # Enable multi-processor compilation
    add_compile_options(/MP)
    # Treat warnings as warnings, not errors (secp256k1 triggers some W4 warnings)
    add_compile_options(/W3)
    # Required for large object files that secp256k1 can produce
    add_compile_options(/bigobj)
else()
    # GCC / Clang / MinGW-w64
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

# ---------------------------------------------------------------------------
# 1. OpenSSL
#    On Windows, tell CMake where to look if the user installed via vcpkg,
#    Chocolatey (C:/Program Files/OpenSSL-Win64), or a manual install.
#    The user can override by passing -DOPENSSL_ROOT_DIR=<path> to cmake.
# ---------------------------------------------------------------------------
if(APPLE)
    # Homebrew on Apple Silicon or Intel
    if(EXISTS "/opt/homebrew/opt/openssl@3")
        set(OPENSSL_ROOT_DIR "/opt/homebrew/opt/openssl@3")
    elseif(EXISTS "/usr/local/opt/openssl@3")
        set(OPENSSL_ROOT_DIR "/usr/local/opt/openssl@3")
    endif()
elseif(WIN32)
    # Try common Windows install locations in priority order.
    # vcpkg is the recommended path; the others are fallbacks.
    if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED OPENSSL_ROOT_DIR)
        # vcpkg triplet depends on architecture; try both
        set(_vcpkg_x64 "$ENV{VCPKG_ROOT}/installed/x64-windows")
        set(_vcpkg_x64s "$ENV{VCPKG_ROOT}/installed/x64-windows-static")
        if(EXISTS "${_vcpkg_x64}/include/openssl/ssl.h")
            set(OPENSSL_ROOT_DIR "${_vcpkg_x64}")
        elseif(EXISTS "${_vcpkg_x64s}/include/openssl/ssl.h")
            set(OPENSSL_ROOT_DIR "${_vcpkg_x64s}")
        endif()
    endif()
    if(NOT DEFINED OPENSSL_ROOT_DIR)
        foreach(_candidate
            "C:/Program Files/OpenSSL-Win64"
            "C:/Program Files/OpenSSL"
            "C:/OpenSSL-Win64"
            "C:/OpenSSL"
            "C:/tools/OpenSSL")
            if(EXISTS "${_candidate}/include/openssl/ssl.h")
                set(OPENSSL_ROOT_DIR "${_candidate}")
                break()
            endif()
        endforeach()
    endif()
endif()

find_package(OpenSSL REQUIRED)
message(STATUS "OpenSSL version : ${OPENSSL_VERSION}")
message(STATUS "OpenSSL include : ${OPENSSL_INCLUDE_DIR}")

# ---------------------------------------------------------------------------
# 2. Threads
# ---------------------------------------------------------------------------
find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# 3. libsecp256k1 (FetchContent)
# ---------------------------------------------------------------------------
include(FetchContent)
message(STATUS "Fetching libsecp256k1...")
FetchContent_Declare(
    secp256k1
    GIT_REPOSITORY https://github.com/bitcoin-core/secp256k1.git
    GIT_TAG        master
)

set(SECP256K1_ENABLE_MODULE_RECOVERY   OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_EXPERIMENTAL      ON  CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_ENDOMORPHISM      ON  CACHE BOOL "" FORCE)
# Disable the secp256k1 test and benchmark executables so they don't
# pollute the build tree or drag in Python/valgrind dependencies.
set(SECP256K1_BUILD_TESTS              OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_EXHAUSTIVE_TESTS   OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_BENCHMARK          OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(secp256k1)

# ---------------------------------------------------------------------------
# 4. OpenCL (optional)
# ---------------------------------------------------------------------------
find_package(OpenCL QUIET)
if(OpenCL_FOUND)
    message(STATUS "OpenCL found: ${OpenCL_VERSION_STRING}")
else()
    message(STATUS "OpenCL NOT found – GPU (OpenCL) path disabled.")
endif()

# ---------------------------------------------------------------------------
# 5. CUDA (optional)
# ---------------------------------------------------------------------------
include(CheckLanguage)
check_language(CUDA)
if(CMAKE_CUDA_COMPILER)
    enable_language(CUDA)
    message(STATUS "CUDA found: ${CMAKE_CUDA_COMPILER}")
    set(CUDA_FOUND TRUE)
else()
    message(STATUS "CUDA NOT found – GPU acceleration limited to OpenCL.")
    set(CUDA_FOUND FALSE)
endif()

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------
include_directories(include)
include_directories(${OPENSSL_INCLUDE_DIR})

file(GLOB SOURCES "src/*.cpp")
set(CUDA_SOURCES "")

if(CUDA_FOUND)
    file(GLOB CUDA_SOURCES "src/*.cu")
    set_source_files_properties(${CUDA_SOURCES} PROPERTIES LANGUAGE CUDA)
endif()

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(BitSolver ${SOURCES} ${CUDA_SOURCES})

# ---------------------------------------------------------------------------
# Link
# ---------------------------------------------------------------------------
target_link_libraries(BitSolver PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    Threads::Threads
    secp256k1
)

# On Windows, Winsock2 is needed by OpenSSL internals at link time
if(WIN32)
    target_link_libraries(BitSolver PRIVATE ws2_32 crypt32)
endif()

if(OpenCL_FOUND)
    target_link_libraries(BitSolver PRIVATE OpenCL::OpenCL)
    target_compile_definitions(BitSolver PRIVATE USE_OPENCL)
endif()

if(CUDA_FOUND)
    target_compile_definitions(BitSolver PRIVATE USE_CUDA)
    set_property(TARGET BitSolver PROPERTY CUDA_ARCHITECTURES 75 80 86 89)
endif()
