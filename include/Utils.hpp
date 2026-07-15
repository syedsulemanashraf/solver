#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <cstdint>

// ---------------------------------------------------------------------------
// uint128_t compatibility
// GCC and Clang (including MinGW-w64) support __uint128_t natively.
// MSVC does not. For MSVC we provide a minimal struct that supports the
// arithmetic operations used in this project.
// ---------------------------------------------------------------------------
#if defined(__GNUC__) || defined(__clang__)
    using uint128_t = unsigned __int128;
#else
    // MSVC fallback: 128-bit integer as two 64-bit halves
    struct uint128_t {
        uint64_t lo = 0;
        uint64_t hi = 0;

        constexpr uint128_t() = default;
        constexpr uint128_t(uint64_t v) : lo(v), hi(0) {}
        constexpr uint128_t(uint64_t hi_, uint64_t lo_) : lo(lo_), hi(hi_) {}

        // Comparison
        bool operator==(const uint128_t& o) const { return hi == o.hi && lo == o.lo; }
        bool operator!=(const uint128_t& o) const { return !(*this == o); }
        bool operator< (const uint128_t& o) const { return hi == o.hi ? lo < o.lo : hi < o.hi; }
        bool operator<=(const uint128_t& o) const { return !(o < *this); }
        bool operator> (const uint128_t& o) const { return o < *this; }
        bool operator>=(const uint128_t& o) const { return !(*this < o); }

        // Arithmetic
        uint128_t operator+(const uint128_t& o) const {
            uint128_t r;
            r.lo = lo + o.lo;
            r.hi = hi + o.hi + (r.lo < lo ? 1 : 0);
            return r;
        }
        uint128_t operator-(const uint128_t& o) const {
            uint128_t r;
            r.lo = lo - o.lo;
            r.hi = hi - o.hi - (lo < o.lo ? 1 : 0);
            return r;
        }
        uint128_t operator*(const uint128_t& o) const {
            // Only the lower 128 bits of the product
            uint64_t a1 = hi, a0 = lo;
            uint64_t b1 = o.hi, b0 = o.lo;
            // a0*b0 (128-bit result) + (a0*b1 + a1*b0) << 64
            // We use __umul128-style split for portability
            auto mul64 = [](uint64_t x, uint64_t y, uint64_t& hi_out) -> uint64_t {
                // Split into 32-bit halves
                uint64_t xl = x & 0xFFFFFFFF, xh = x >> 32;
                uint64_t yl = y & 0xFFFFFFFF, yh = y >> 32;
                uint64_t ll = xl * yl, hl = xh * yl, lh = xl * yh, hh = xh * yh;
                uint64_t mid = (ll >> 32) + (hl & 0xFFFFFFFF) + (lh & 0xFFFFFFFF);
                hi_out = hh + (hl >> 32) + (lh >> 32) + (mid >> 32);
                return (ll & 0xFFFFFFFF) | (mid << 32);
            };
            uint64_t p0hi;
            uint64_t p0lo = mul64(a0, b0, p0hi);
            uint128_t r;
            r.lo = p0lo;
            r.hi = p0hi + a0 * b1 + a1 * b0;
            return r;
        }
        uint128_t operator/(const uint128_t& o) const {
            if (o.hi == 0 && o.lo == 0) return {}; // div by zero guard
            if (*this < o) return {};
            if (o.hi == 0 && hi == 0) {
                // Both fit in 64 bits
                return uint128_t(lo / o.lo);
            }
            // Binary long division
            uint128_t q, r;
            for (int i = 127; i >= 0; --i) {
                r = (r << 1);
                uint64_t bit = (i >= 64) ? ((hi >> (i - 64)) & 1) : ((lo >> i) & 1);
                r.lo |= bit;
                if (r >= o) { r = r - o; q = q | (uint128_t(1) << i); }
            }
            return q;
        }
        uint128_t operator%(const uint128_t& o) const {
            if (o.hi == 0 && o.lo == 0) return *this;
            if (*this < o) return *this;
            if (o.hi == 0 && hi == 0) return uint128_t(lo % o.lo);
            uint128_t r;
            for (int i = 127; i >= 0; --i) {
                r = (r << 1);
                uint64_t bit = (i >= 64) ? ((hi >> (i - 64)) & 1) : ((lo >> i) & 1);
                r.lo |= bit;
                if (r >= o) r = r - o;
            }
            return r;
        }

        // Bit operations
        uint128_t operator<<(int n) const {
            if (n == 0) return *this;
            if (n >= 128) return {};
            if (n >= 64) return uint128_t(lo << (n - 64), 0);
            return uint128_t((hi << n) | (lo >> (64 - n)), lo << n);
        }
        uint128_t operator>>(int n) const {
            if (n == 0) return *this;
            if (n >= 128) return {};
            if (n >= 64) return uint128_t(0, hi >> (n - 64));
            return uint128_t(hi >> n, (lo >> n) | (hi << (64 - n)));
        }
        uint128_t operator|(const uint128_t& o) const { return uint128_t(hi | o.hi, lo | o.lo); }
        uint128_t operator&(const uint128_t& o) const { return uint128_t(hi & o.hi, lo & o.lo); }
        uint128_t operator^(const uint128_t& o) const { return uint128_t(hi ^ o.hi, lo ^ o.lo); }

        // Compound assignment
        uint128_t& operator+=(const uint128_t& o) { *this = *this + o; return *this; }
        uint128_t& operator-=(const uint128_t& o) { *this = *this - o; return *this; }
        uint128_t& operator*=(const uint128_t& o) { *this = *this * o; return *this; }
        uint128_t& operator/=(const uint128_t& o) { *this = *this / o; return *this; }
        uint128_t& operator%=(const uint128_t& o) { *this = *this % o; return *this; }
        uint128_t& operator|=(const uint128_t& o) { *this = *this | o; return *this; }

        // Increment / decrement
        uint128_t& operator++() { *this = *this + uint128_t(1); return *this; }
        uint128_t  operator++(int) { auto t = *this; ++(*this); return t; }

        // Cast to scalar (used for double approximations and printf-style helpers)
        explicit operator uint64_t() const { return lo; }
        explicit operator double() const { return (double)hi * 18446744073709551616.0 + (double)lo; }
        explicit operator bool() const { return hi != 0 || lo != 0; }
    };
#endif // MSVC uint128 fallback

namespace Utils {

    inline std::string toHex(const unsigned char* data, size_t len) {
        std::stringstream ss;
        ss << std::hex << std::setfill('0');
        for (size_t i = 0; i < len; ++i)
            ss << std::setw(2) << (int)data[i];
        return ss.str();
    }

    inline std::vector<unsigned char> fromHex(const std::string& hex) {
        std::vector<unsigned char> bytes;
        for (unsigned int i = 0; i < hex.length(); i += 2) {
            std::string byteString = hex.substr(i, 2);
            unsigned char byte = (unsigned char)strtol(byteString.c_str(), NULL, 16);
            bytes.push_back(byte);
        }
        return bytes;
    }

    // Helper for uint128 printing
    inline std::string uint128ToString(uint128_t value) {
#if defined(__GNUC__) || defined(__clang__)
        std::string s;
        if (value == 0) return "0";
        while (value > 0) {
            s.insert(0, 1, (char)('0' + (int)(value % 10)));
            value /= 10;
        }
        return s;
#else
        if (!value) return "0";
        std::string s;
        uint128_t ten(10);
        while (value > uint128_t(0)) {
            s.insert(0, 1, (char)('0' + (int)(uint64_t)(value % ten)));
            value = value / ten;
        }
        return s;
#endif
    }

    inline uint128_t stringToUint128(const std::string& s) {
        uint128_t res{};
        if (s.size() > 2 && s.substr(0, 2) == "0x") {
            // Explicit "0x..." hex
            for (size_t i = 2; i < s.size(); ++i) {
                char c = s[i];
                int v = 0;
                if (c >= '0' && c <= '9') v = c - '0';
                else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
#if defined(__GNUC__) || defined(__clang__)
                res = res * (uint128_t)16 + (uint128_t)v;
#else
                res = res * uint128_t(16) + uint128_t(v);
#endif
            }
        } else {
            // Bare hex string (no 0x prefix) — puzzle CSV uses these
            bool isHex = false;
            for (char c : s) {
                if ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) { isHex = true; break; }
            }
            for (size_t i = 0; i < s.size(); ++i) {
                char c = s[i];
                int v = 0;
                if (c >= '0' && c <= '9') v = c - '0';
                else if (c >= 'a' && c <= 'f') { v = c - 'a' + 10; isHex = true; }
                else if (c >= 'A' && c <= 'F') { v = c - 'A' + 10; isHex = true; }
#if defined(__GNUC__) || defined(__clang__)
                res = res * (uint128_t)(isHex ? 16 : 10) + (uint128_t)v;
#else
                res = res * uint128_t(isHex ? 16 : 10) + uint128_t(v);
#endif
            }
        }
        return res;
    }

} // namespace Utils
