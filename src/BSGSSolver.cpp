#include "BSGSSolver.hpp"
#include <iostream>
#include <cmath>
#include <cstring>
#include <openssl/evp.h>   // EVP_Digest — works on OpenSSL 1.1 and 3.x
#include <openssl/sha.h>   // SHA256_DIGEST_LENGTH

// ---------------------------------------------------------------------------
// uint128 -> 32-byte big-endian buffer (platform-agnostic)
// ---------------------------------------------------------------------------
static void u128ToBytes32(uint128_t val, unsigned char* buf) {
    memset(buf, 0, 32);
#if defined(__GNUC__) || defined(__clang__)
    for (int i = 0; i < 16; ++i) {
        buf[31 - i] = (unsigned char)(val & 0xFF);
        val >>= 8;
    }
#else
    // MSVC: uint128_t is the struct fallback defined in Utils.hpp
    for (int i = 0; i < 16; ++i) {
        buf[31 - i] = (unsigned char)(val.lo & 0xFF);
        val = val >> 8;
    }
#endif
}

// ---------------------------------------------------------------------------
// Hash160 = RIPEMD160( SHA256( data ) ) via EVP
// ---------------------------------------------------------------------------
static bool performHash160(const unsigned char* data, size_t len, unsigned char* out20) {
    unsigned char sha256[SHA256_DIGEST_LENGTH];
    if (!EVP_Digest(data, len, sha256, nullptr, EVP_sha256(), nullptr))
        return false;

    unsigned int ripeLen = 20;
    if (!EVP_Digest(sha256, SHA256_DIGEST_LENGTH, out20, &ripeLen, EVP_ripemd160(), nullptr))
        return false;

    return true;
}

// ---------------------------------------------------------------------------
// BSGSSolver helpers
// ---------------------------------------------------------------------------

std::string BSGSSolver::pubkeyToString(const secp256k1_pubkey& pub, secp256k1_context* ctx) {
    unsigned char serialized[33];
    size_t len = 33;
    secp256k1_ec_pubkey_serialize(ctx, serialized, &len, &pub, SECP256K1_EC_COMPRESSED);
    return std::string(reinterpret_cast<const char*>(serialized), 33);
}

void BSGSSolver::buildBabySteps(uint128_t babyStepSize, secp256k1_context* ctx) {
    std::cout << "Building baby step table (size: " << (uint64_t)babyStepSize << ")..." << std::endl;

    // Start from G (private key = 1)
    unsigned char privkey[32] = {0};
    privkey[31] = 1;

    secp256k1_pubkey currentPub;
    if (!secp256k1_ec_pubkey_create(ctx, &currentPub, privkey)) {
        std::cerr << "[BSGS] Failed to create initial pubkey." << std::endl;
        return;
    }

    babyStepTable[pubkeyToString(currentPub, ctx)] = 0;

    unsigned char tweak[32] = {0};
    tweak[31] = 1;

#if defined(__GNUC__) || defined(__clang__)
    for (uint128_t m = 1; m <= babyStepSize; ++m) {
        secp256k1_ec_pubkey_tweak_add(ctx, &currentPub, tweak);
        babyStepTable[pubkeyToString(currentPub, ctx)] = m;
        if ((uint64_t)m % 1000000 == 0)
            std::cout << "  Baby steps: " << (uint64_t)m << " / " << (uint64_t)babyStepSize << "\r" << std::flush;
    }
#else
    uint128_t m(1);
    while (m <= babyStepSize) {
        secp256k1_ec_pubkey_tweak_add(ctx, &currentPub, tweak);
        babyStepTable[pubkeyToString(currentPub, ctx)] = m;
        if ((uint64_t)(m) % 1000000 == 0)
            std::cout << "  Baby steps: " << (uint64_t)(m) << " / " << (uint64_t)(babyStepSize) << "\r" << std::flush;
        ++m;
    }
#endif

    std::cout << "\nBaby step table built with " << babyStepTable.size() << " entries" << std::endl;
}

void BSGSSolver::giantStepWorker(uint128_t start, uint128_t end, uint128_t babyStepSize,
                                  int id, secp256k1_context* ctx) {
    uint64_t localCount = 0;

    for (const auto& targetHash : targets) {
        if (stopFlag) break;

        std::cout << "[BSGS Thread " << id << "] Starting giant steps..." << std::endl;

        // Iterate giant steps: stride = babyStepSize
#if defined(__GNUC__) || defined(__clang__)
        for (uint128_t j = 0; j * babyStepSize <= (end - start); ++j) {
#else
        for (uint128_t j(0); j * babyStepSize <= (end - start); ++j) {
#endif
            if (stopFlag) break;

            uint128_t giantStepKey = start + (j * babyStepSize);
            if (giantStepKey > end) break;

            unsigned char giantPriv[32];
            u128ToBytes32(giantStepKey, giantPriv);

            secp256k1_pubkey giantPub;
            if (!secp256k1_ec_pubkey_create(ctx, &giantPub, giantPriv))
                continue;

            // Walk baby steps from this giant-step base
            secp256k1_pubkey testPub = giantPub;

#if defined(__GNUC__) || defined(__clang__)
            for (uint128_t m = 0; m <= babyStepSize && (giantStepKey + m) <= end; ++m) {
#else
            for (uint128_t m(0); m <= babyStepSize && (giantStepKey + m) <= end; ++m) {
#endif
                unsigned char serialized[33];
                size_t slen = 33;
                secp256k1_ec_pubkey_serialize(ctx, serialized, &slen, &testPub, SECP256K1_EC_COMPRESSED);

                unsigned char hash[20];
                performHash160(serialized, 33, hash);

                uint128_t currentKey = giantStepKey + m;
                if (checkHash(hash, currentKey)) {
                    std::lock_guard<std::mutex> lock(outputMutex);
                    std::cout << "\n[BSGS Thread " << id << "] FOUND KEY: "
                              << Utils::uint128ToString(currentKey) << std::endl;
                }

                ++localCount;
                if (localCount >= 10000) {
                    totalHashes += localCount;
                    localCount = 0;
                }

                // Advance pubkey by 1 for the next baby step
#if defined(__GNUC__) || defined(__clang__)
                if (m < babyStepSize) {
#else
                if (m < babyStepSize) {
#endif
                    unsigned char tweak[32] = {0};
                    tweak[31] = 1;
                    secp256k1_ec_pubkey_tweak_add(ctx, &testPub, tweak);
                }
            }
        }
    }

    totalHashes += localCount;
}

void BSGSSolver::start(int numThreads, uint128_t startRange, uint128_t endRange) {
    uint128_t rangeSize = endRange - startRange;

    // Practical baby-step size capped at memory budget (~5 GB @ 50 bytes/entry)
    uint128_t babyStepSize(10000000); // default: 10 M

    if (rangeSize < (uint128_t(1) << 60)) {
        double rangeSizeDouble = (double)(uint64_t)rangeSize;
        babyStepSize = uint128_t((uint64_t)std::sqrt(rangeSizeDouble));

        if (babyStepSize > uint128_t(100000000))
            babyStepSize = uint128_t(100000000);
        if (babyStepSize < uint128_t(1000000))
            babyStepSize = uint128_t(1000000);
    }

    std::cout << "BSGS Configuration:" << std::endl;
    std::cout << "  Range size:       ~2^" << (int)std::log2((double)(uint64_t)rangeSize) << std::endl;
    std::cout << "  Baby step size:   " << (uint64_t)babyStepSize << std::endl;
    std::cout << "  Estimated memory: ~" << (uint64_t)(babyStepSize) * 50 / 1024 / 1024 << " MB" << std::endl;

    secp256k1_context* ctx = secp256k1_context_create(SECP256K1_CONTEXT_SIGN | SECP256K1_CONTEXT_VERIFY);

    buildBabySteps(babyStepSize, ctx);

    std::cout << "Starting " << numThreads << " giant step workers..." << std::endl;

    uint128_t chunkSize = rangeSize / uint128_t(numThreads);
    for (int i = 0; i < numThreads; ++i) {
        uint128_t tStart = startRange + (chunkSize * uint128_t(i));
        uint128_t tEnd   = (i == numThreads - 1) ? endRange : tStart + chunkSize;
        threadPool.emplace_back(&BSGSSolver::giantStepWorker, this,
                                tStart, tEnd, babyStepSize, i, ctx);
    }

    for (auto& t : threadPool) {
        if (t.joinable()) t.join();
    }

    secp256k1_context_destroy(ctx);
}
