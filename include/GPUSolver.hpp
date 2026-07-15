#pragma once
#include "Solver.hpp"

// ---------------------------------------------------------------------------
// OpenCL header location varies by platform:
//   macOS  : <OpenCL/opencl.h>   (system framework)
//   Windows: <CL/cl.h>           (AMD APP SDK / Intel OCL / NVIDIA CUDA Toolkit)
//   Linux  : <CL/cl.h>           (mesa / nvidia / amd packages)
// ---------------------------------------------------------------------------
#ifdef USE_OPENCL
#  if defined(__APPLE__) || defined(__MACOSX)
#    include <OpenCL/opencl.h>
#  else
#    include <CL/cl.h>
#  endif
#endif

#include <vector>
#include <atomic>

class GPUSolver : public Solver {
public:
    GPUSolver();
    ~GPUSolver();
    void start(int numThreads, uint128_t startRange, uint128_t endRange) override;
    uint64_t getHashes() override { return totalHashes.load(); }

private:
#ifdef USE_OPENCL
    void initOpenCL();
    void cleanupOpenCL();

    cl_platform_id   platform = nullptr;
    cl_device_id     device   = nullptr;
    cl_context       context  = nullptr;
    cl_command_queue queue    = nullptr;
    cl_program       program  = nullptr;
    cl_kernel        kernel   = nullptr;
#endif

    bool initialized = false;
};
