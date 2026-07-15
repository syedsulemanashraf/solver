#pragma once
#include "Solver.hpp"
#include <thread>
#include <mutex>

class CPUSolver : public Solver {
public:
    void start(int numThreads, uint128_t startRange, uint128_t endRange) override;
    
    // Get stats
    uint64_t getHashes() override { return totalHashes.load(); }

private:
    void worker(uint128_t start, uint128_t end, int id);
    std::vector<std::thread> threadPool;
    std::mutex outputMutex;
};
