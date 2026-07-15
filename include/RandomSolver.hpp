#pragma once
#include "Solver.hpp"
#include "Crypto.hpp"
#include <thread>
#include <vector>
#include <mutex>
#include <random>

class RandomSolver : public Solver {
public:
    RandomSolver() = default;
    ~RandomSolver() override = default;

    void start(int numThreads, uint128_t startRange, uint128_t endRange) override;
    uint64_t getHashes() override { return totalHashes.load(); }

private:
    void worker(uint128_t start, uint128_t end, int id);
    
    std::vector<std::thread> threadPool;
    std::mutex outputMutex;
};
