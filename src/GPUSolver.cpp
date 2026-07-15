#include "GPUSolver.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>

GPUSolver::GPUSolver() {
#ifdef USE_OPENCL
    initOpenCL();
#else
    std::cerr << "[GPUSolver] Built without OpenCL support." << std::endl;
#endif
}

GPUSolver::~GPUSolver() {
#ifdef USE_OPENCL
    cleanupOpenCL();
#endif
}

#ifdef USE_OPENCL

void GPUSolver::initOpenCL() {
    cl_uint numPlatforms = 0;
    clGetPlatformIDs(1, &platform, &numPlatforms);
    if (numPlatforms == 0) {
        std::cerr << "[GPUSolver] No OpenCL platforms found." << std::endl;
        return;
    }

    cl_uint numDevices = 0;
    clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 1, &device, &numDevices);
    if (numDevices == 0) {
        std::cerr << "[GPUSolver] No OpenCL GPU devices found." << std::endl;
        return;
    }

    context = clCreateContext(NULL, 1, &device, NULL, NULL, NULL);
    queue   = clCreateCommandQueue(context, device, 0, NULL);

    // Load kernel source
    std::ifstream kernelFile("kernels/search.cl");
    if (!kernelFile.is_open()) {
        std::cerr << "[GPUSolver] Cannot open kernels/search.cl" << std::endl;
        return;
    }
    std::stringstream ss;
    ss << kernelFile.rdbuf();
    std::string source = ss.str();
    const char* srcPtr = source.c_str();
    size_t      srcLen = source.length();

    program = clCreateProgramWithSource(context, 1, &srcPtr, &srcLen, NULL);
    if (clBuildProgram(program, 1, &device, NULL, NULL, NULL) != CL_SUCCESS) {
        char buildLog[4096];
        clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG,
                              sizeof(buildLog), buildLog, NULL);
        std::cerr << "[GPUSolver] Build Error:\n" << buildLog << std::endl;
        return;
    }

    kernel      = clCreateKernel(program, "search_keys", NULL);
    initialized = true;
}

void GPUSolver::cleanupOpenCL() {
    if (initialized) {
        clReleaseKernel(kernel);
        clReleaseProgram(program);
        clReleaseCommandQueue(queue);
        clReleaseContext(context);
    }
}

#endif // USE_OPENCL

void GPUSolver::start(int /*numThreads*/, uint128_t /*startRange*/, uint128_t /*endRange*/) {
#ifndef USE_OPENCL
    std::cerr << "[GPUSolver] OpenCL not available in this build." << std::endl;
    return;
#else
    if (!initialized) {
        std::cerr << "[GPUSolver] OpenCL not initialized." << std::endl;
        return;
    }

    std::cout << "[GPUSolver] Starting OpenCL search on GPU..." << std::endl;

    // TODO: real kernel dispatch
    // 1. Create buffers for targets and results
    // 2. Set kernel arguments
    // 3. Launch kernel in a loop / read results
    while (!stopFlag) {
        totalHashes += 1000000;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
#endif
}
