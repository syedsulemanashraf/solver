#include "Crypto.hpp"
#include <openssl/evp.h>   // EVP_Digest — works on OpenSSL 1.1 and 3.x
#include <openssl/sha.h>   // SHA256_DIGEST_LENGTH constant
#include <cstring>
#include <iostream>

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
// Hash160 = RIPEMD160( SHA256( data ) )
//
// Uses the OpenSSL EVP interface so it compiles and runs correctly against
// both OpenSSL 1.1 and OpenSSL 3.x without requiring <openssl/ripemd.h>
// or the legacy provider.
// ---------------------------------------------------------------------------
static bool performHash160(const unsigned char* data, size_t len, unsigned char* out20) {
    // Step 1 — SHA-256
    unsigned char sha256[SHA256_DIGEST_LENGTH]; // 32 bytes
    if (!EVP_Digest(data, len, sha256, nullptr, EVP_sha256(), nullptr))
        return false;

    // Step 2 — RIPEMD-160
    unsigned int ripeLen = 20;
    if (!EVP_Digest(sha256, SHA256_DIGEST_LENGTH, out20, &ripeLen, EVP_ripemd160(), nullptr))
        return false;

    return true;
}

// ---------------------------------------------------------------------------
// Crypto implementation
// ---------------------------------------------------------------------------

Crypto::Crypto() {
    init();
}

Crypto::~Crypto() {
    if (global_ctx) secp256k1_context_destroy(global_ctx);
}

void Crypto::init() {
    // SIGN flag is required for secp256k1_ec_pubkey_create (base-point multiply).
    // VERIFY flag is required for pubkey tweak operations.
    global_ctx = secp256k1_context_create(SECP256K1_CONTEXT_SIGN | SECP256K1_CONTEXT_VERIFY);

    // Randomise context to harden against side-channel attacks.
    unsigned char randomize[32] = {0};
    secp256k1_context_randomize(global_ctx, randomize);
}

Crypto::SearchContext Crypto::createSearchContext(uint128_t startKey) {
    SearchContext sctx;
    sctx.ctx              = global_ctx;
    sctx.current_priv_key = startKey;

    unsigned char priv32[32];
    u128ToBytes32(startKey, priv32);

    if (!secp256k1_ec_pubkey_create(sctx.ctx, &sctx.pub_struct, priv32)) {
        std::cerr << "[Crypto] Failed to create pubkey for start key." << std::endl;
    }

    size_t pubLen = 33;
    secp256k1_ec_pubkey_serialize(sctx.ctx, sctx.pubKey, &pubLen,
                                  &sctx.pub_struct, SECP256K1_EC_COMPRESSED);
    return sctx;
}

void Crypto::stepSearchContext(SearchContext& sctx, unsigned char* outputHash) {
    // Hash the CURRENT serialised public key.
    performHash160(sctx.pubKey, 33, outputHash);

    // Advance the public key by adding scalar 1 to the EC point.
    unsigned char tweak[32] = {0};
    tweak[31] = 1;
    secp256k1_ec_pubkey_tweak_add(sctx.ctx, &sctx.pub_struct, tweak);

    // Re-serialise so the next call hashes the updated key.
    size_t pubLen = 33;
    secp256k1_ec_pubkey_serialize(sctx.ctx, sctx.pubKey, &pubLen,
                                  &sctx.pub_struct, SECP256K1_EC_COMPRESSED);

    ++sctx.current_priv_key;
}

void Crypto::freeSearchContext(SearchContext& /*ctx*/) {
    // Global context is shared — nothing to free per SearchContext.
}

void Crypto::getHash160(uint128_t privateKey, unsigned char* output) {
    unsigned char priv32[32];
    u128ToBytes32(privateKey, priv32);

    secp256k1_pubkey pubkey;
    if (!secp256k1_ec_pubkey_create(global_ctx, &pubkey, priv32)) return;

    unsigned char compressed[33];
    size_t len = 33;
    secp256k1_ec_pubkey_serialize(global_ctx, compressed, &len,
                                  &pubkey, SECP256K1_EC_COMPRESSED);

    performHash160(compressed, 33, output);
}

void Crypto::generateAddress(uint128_t /*privateKey*/, std::string& /*out*/) {
    // stub — implement Base58Check encoding if needed
}
