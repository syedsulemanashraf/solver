#include "RandomSolver.hpp"
#include <iostream>
#include <random>

void RandomSolver::start(int numThreads, uint128_t startRange, uint128_t endRange) {
    for (int i = 0; i < numThreads; ++i) {
        threadPool.emplace_back(&RandomSolver::worker, this, startRange, endRange, i);
    }

    for (auto& t : threadPool) {
        if (t.joinable()) t.join();
    }
}

void RandomSolver::worker(uint128_t start, uint128_t end, int id) {
    Crypto crypto;
    unsigned char hash[20];
    
    // Random number generator with unique seed per thread
    std::random_device rd;
    std::mt19937_64 gen(rd() + id);
    
    // Calculate range size
    uint128_t rangeSize = end - start;
    
    uint64_t localCount = 0;
    
    while (!stopFlag) {
        // Generate random key in range
        // For uint128_t, we need to generate it in parts
        uint64_t high = std::uniform_int_distribution<uint64_t>(0, (uint64_t)(rangeSize >> 64))(gen);
        uint64_t low = std::uniform_int_distribution<uint64_t>()(gen);
        
        uint128_t randomOffset = ((uint128_t)high << 64) | low;
        
        // Ensure we stay within range
        if (randomOffset > rangeSize) {
            randomOffset = randomOffset % rangeSize;
        }
        
        uint128_t randomKey = start + randomOffset;
        
        // Get hash for this random key
        crypto.getHash160(randomKey, hash);
        
        // Check if it matches
        if (checkHash(hash, randomKey)) {
            std::lock_guard<std::mutex> lock(outputMutex);
            std::cout << "\n[Random Thread " << id << "] FOUND KEY: " 
                      << Utils::uint128ToString(randomKey) << std::endl;
        }
        
        localCount++;
        
        if (localCount >= 10000) {
            totalHashes += localCount;
            localCount = 0;
        }
    }
    
    totalHashes += localCount;
}
