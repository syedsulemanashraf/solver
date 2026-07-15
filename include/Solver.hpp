#pragma once
#include <vector>
#include <string>
#include <functional>
#include <atomic>
#include <memory>
#include "Crypto.hpp"
#include "BloomFilter.hpp"
#include "Utils.hpp"

struct TargetResult {
    uint128_t privateKey;
    std::string address;
    std::string hash160;
};

class Solver {
public:
    Solver() : stopFlag(false) {}
    virtual ~Solver() {}

    void setTargets(const std::vector<std::string>& hash160s) {
        targets.clear();
        for(const auto& h : hash160s) {
            targets.push_back(Utils::fromHex(h));
        }
        // Initialize Bloom Filter
        bloom = std::make_unique<BloomFilter>(targets.size(), 0.001);
        for(const auto& t : targets) {
            bloom->add(t);
        }
    }

    void setCallback(std::function<void(TargetResult)> cb) {
        onFound = cb;
    }

    virtual void start(int threads, uint128_t startRange, uint128_t endRange) = 0;
    
    virtual uint64_t getHashes() { return 0; }
    
    void stop() {
        stopFlag = true;
    }

protected:
    std::vector<std::vector<unsigned char>> targets;
    std::unique_ptr<BloomFilter> bloom;
    std::function<void(TargetResult)> onFound;
    std::atomic<bool> stopFlag;
    std::atomic<uint64_t> totalHashes{0};

    bool checkHash(const unsigned char* hash, uint128_t key) {
        std::vector<unsigned char> h(hash, hash + 20);
        if (bloom->possiblyContains(h)) {
            // Check exact
            for(const auto& t : targets) {
                if(t == h) {
                    if(onFound) {
                        TargetResult res;
                        res.privateKey = key;
                        res.hash160 = Utils::toHex(hash, 20);
                        res.address = "TODO"; // Generate full address if needed
                        onFound(res);
                    }
                    return true;
                }
            }
        }
        return false;
    }
};
