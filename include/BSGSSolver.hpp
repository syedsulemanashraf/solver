#pragma once
#include "Solver.hpp"
#include "Crypto.hpp"
#include <thread>
#include <vector>
#include <mutex>
#include <unordered_map>
#include <secp256k1.h>

// BSGS (Baby-Step Giant-Step) Algorithm
// Time complexity: O(sqrt(N)) instead of O(N)
// Space complexity: O(sqrt(N))
// 
// Algorithm:
// 1. Baby Steps: Compute and store mG for m = 0, 1, ..., sqrt(N)
// 2. Giant Steps: For target point P, compute P - jG*sqrt(N) for j = 0, 1, ...
// 3. Check if any giant step matches a baby step
// 4. If match found: private_key = j*sqrt(N) + m

class BSGSSolver : public Solver {
public:
    BSGSSolver() = default;
    ~BSGSSolver() override = default;

    void start(int numThreads, uint128_t startRange, uint128_t endRange) override;
    uint64_t getHashes() override { return totalHashes.load(); }

private:
    void buildBabySteps(uint128_t babyStepSize, secp256k1_context* ctx);
    void giantStepWorker(uint128_t start, uint128_t end, uint128_t babyStepSize, 
                         int id, secp256k1_context* ctx);
    
    std::string pubkeyToString(const secp256k1_pubkey& pub, secp256k1_context* ctx);
    
    // Baby step table: maps pubkey -> offset
    std::unordered_map<std::string, uint128_t> babyStepTable;
    
    std::vector<std::thread> threadPool;
    std::mutex outputMutex;
    std::mutex tableMutex;
};
