#pragma once
#include <string>
#include <vector>
#include <secp256k1.h>

#include "Utils.hpp"

class Crypto {
public:
    Crypto();
    ~Crypto();

    void init();

    // Context for sequential search
    struct SearchContext {
        secp256k1_context* ctx;
        secp256k1_pubkey pub_struct; // Kept in memory to avoid parsing
        unsigned char pubKey[33]; // Compressed serialization buffer
        
        uint128_t current_priv_key; // Keep track of the scalar for result reporting
    };

    SearchContext createSearchContext(uint128_t startKey);
    void stepSearchContext(SearchContext& ctx, unsigned char* outputHash);
    void freeSearchContext(SearchContext& ctx);

    // Helpers
    void getHash160(uint128_t privateKey, unsigned char* output);
    static void generateAddress(uint128_t privateKey, std::string& out);

private:
    secp256k1_context* global_ctx;
};
