#include "CPUSolver.hpp"
#include <iostream>

void CPUSolver::start(int numThreads, uint128_t startRange, uint128_t endRange) {
    uint128_t rangeSize = endRange - startRange;
    uint128_t chunk = rangeSize / numThreads;

    for (int i = 0; i < numThreads; ++i) {
        uint128_t tStart = startRange + (chunk * i);
        uint128_t tEnd = (i == numThreads - 1) ? endRange : tStart + chunk;
        
        threadPool.emplace_back(&CPUSolver::worker, this, tStart, tEnd, i);
    }

    // Threads are detached or joined? 
    // Usually we want to join them when stopping.
    // For this app, we might block in main, so we can join here or just let them run.
    // If start is blocking, we join.
    for (auto& t : threadPool) {
        if (t.joinable()) t.join();
    }
}

void CPUSolver::worker(uint128_t start, uint128_t end, int id) {
    Crypto crypto;
    // crypto.init() is called in constructor
    
    Crypto::SearchContext ctx = crypto.createSearchContext(start);
    unsigned char hash[20];
    
    uint128_t current = start;
    uint64_t localCount = 0;

    while (!stopFlag && current <= end) {
        // Step
        crypto.stepSearchContext(ctx, hash);
        
        // Check
        if (checkHash(hash, current)) {
            // Found!
            // Callback is handled in checkHash
             {
                std::lock_guard<std::mutex> lock(outputMutex);
                std::cout << "\n[Thread " << id << "] FOUND KEY: " << Utils::uint128ToString(current) << std::endl;
            }
        }
        
        current++;
        localCount++;
        
        if (localCount >= 10000) {
            totalHashes += localCount;
            localCount = 0;
        }
    }
    totalHashes += localCount; // flush remainder
    crypto.freeSearchContext(ctx);
}
