#pragma once
#include "Solver.hpp"

#ifdef USE_CUDA
class CUDASolver : public Solver {
public:
    void start(int numThreads, uint128_t startRange, uint128_t endRange) override;
    // We override stop to ensure CUDA streams are handled if needed
};
#endif
