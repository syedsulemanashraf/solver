#pragma once
#include <vector>
#include <string>
#include <cmath>

class BloomFilter {
public:
    BloomFilter(size_t itemCount, double falsePositiveProb) {
        // m = -(n ln p) / (ln 2)^2
        // k = (m/n) ln 2
        size_t n = itemCount;
        double p = falsePositiveProb;
        size_t m = (size_t)(-(double)n * log(p) / (0.480453)); // ln2^2 approx
        int k = (int)((double)m / n * 0.693147); // ln2 approx
        
        this->size = m;
        this->hashes = k;
        bits.resize((m + 7) / 8, 0);
    }

    void add(const std::vector<unsigned char>& data) {
        for(int i=0; i<hashes; i++) {
            size_t idx = hash(data, i) % size;
            bits[idx / 8] |= (1 << (idx % 8));
        }
    }

    bool possiblyContains(const std::vector<unsigned char>& data) const {
        for(int i=0; i<hashes; i++) {
            size_t idx = hash(data, i) % size;
            if (!(bits[idx / 8] & (1 << (idx % 8)))) return false;
        }
        return true;
    }

private:
    std::vector<unsigned char> bits;
    size_t size;
    int hashes;

    size_t hash(const std::vector<unsigned char>& data, int seed) const {
        // Simple Murmur3/FNV variant or just mix
        size_t h = 14695981039346656037ULL + seed; // FNV offset basis
        for (unsigned char c : data) {
            h ^= c;
            h *= 1099511628211ULL; // FNV prime
        }
        return h;
    }
};
