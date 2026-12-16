/* ============================================================
 * pw_core.cpp — Logic + C ABI implementation
 * ============================================================
 *
 * Expose ra ngoài qua 3 hàm extern "C": pw_generate, pw_entropy,
 * pw_version — định nghĩa trong pw.h.
 * ============================================================ */

#include "pw.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
    /* NOMINMAX được define qua CMake (target_compile_definitions)
     * → không cần #define trong code. Tránh warning "redefined"
     * khi MinGW đã define sẵn trong os_defines.h. */
    #include <windows.h>
    #include <bcrypt.h>
    #ifdef _MSC_VER
        #pragma comment(lib, "bcrypt.lib")
    #endif
#else
    #include <fstream>
#endif

namespace {

/* ── CSPRNG ─────────────────────────────────────────────── */
void random_bytes(void* buf, size_t n) {
    if (n == 0) return;

#ifdef _WIN32
    NTSTATUS st = BCryptGenRandom(
        nullptr, static_cast<PUCHAR>(buf),
        static_cast<ULONG>(n), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (st != 0)
        throw std::runtime_error("BCryptGenRandom failed");
#else
    std::ifstream urandom("/dev/urandom", std::ios::binary);
    if (!urandom)
        throw std::runtime_error("Cannot open /dev/urandom");

    char* p = static_cast<char*>(buf);
    size_t rem = n;
    while (rem > 0) {
        urandom.read(p, static_cast<std::streamsize>(rem));
        auto got = urandom.gcount();
        if (got <= 0)
            throw std::runtime_error("Read /dev/urandom failed");
        p += got;
        rem -= static_cast<size_t>(got);
        urandom.clear();
    }
#endif
}

/* ── Rejection sampling (chống modulo bias) ─────────────── */
static size_t random_below(size_t n) {
    if (n == 0) throw std::invalid_argument("random_below(0)");

    constexpr uint64_t RANGE = static_cast<uint64_t>(UINT32_MAX) + 1ULL;
    const uint64_t limit = RANGE - (RANGE % n);

    uint32_t r;
    do {
        random_bytes(&r, sizeof(r));
    } while (static_cast<uint64_t>(r) >= limit);

    return static_cast<size_t>(static_cast<uint64_t>(r) % n);
}

/* ── Fisher-Yates shuffle ───────────────────────────────── */
void fisher_yates_shuffle(std::string& s) {
    if (s.size() < 2) return;
    for (size_t i = s.size() - 1; i > 0; --i) {
        size_t j = random_below(i + 1);
        std::swap(s[i], s[j]);
    }
}

/* ── Charset ────────────────────────────────────────────── */
struct Charset {
    std::string all;
    std::vector<std::string> required;
};

Charset build_charset(int flags) {
    constexpr std::string_view LOWER   = "abcdefghijklmnopqrstuvwxyz";
    constexpr std::string_view UPPER   = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    constexpr std::string_view DIGITS  = "0123456789";
    constexpr std::string_view SYMBOLS = "!@#$%^&*()-_=+[]{}?.,";

    Charset cs;

    if (flags & PW_FLAG_PIN) {
        cs.all = std::string(DIGITS);
        return cs;
    }

    cs.all += LOWER;  cs.required.emplace_back(LOWER);
    cs.all += UPPER;  cs.required.emplace_back(UPPER);
    if (!(flags & PW_FLAG_NO_NUMBERS)) {
        cs.all += DIGITS;  cs.required.emplace_back(DIGITS);
    }
    if (!(flags & PW_FLAG_NO_SYMBOLS)) {
        cs.all += SYMBOLS; cs.required.emplace_back(SYMBOLS);
    }
    return cs;
}

/* ── Sinh password ──────────────────────────────────────── */
std::string generate_password(int length, int flags) {
    Charset cs = build_charset(flags);

    if (static_cast<size_t>(length) < cs.required.size())
        throw std::invalid_argument("length too short");
    if (length > 256)
        throw std::invalid_argument("length too large");

    std::string pw;
    pw.reserve(static_cast<size_t>(length));

    for (const auto& group : cs.required)
        pw.push_back(group[random_below(group.size())]);

    while (static_cast<int>(pw.size()) < length)
        pw.push_back(cs.all[random_below(cs.all.size())]);

    fisher_yates_shuffle(pw);
    return pw;
}

}  // namespace


/* ============================================================
 * C ABI implementation
 * ============================================================ */

extern "C" {

int pw_generate(char* out, int length, int flags, int out_size) {
    if (!out || length < 1 || length > 256)
        return PW_ERR_INVALID_ARG;
    if (out_size < length + 1)
        return PW_ERR_BUFFER_TOO_SMALL;

    try {
        std::string pw = generate_password(length, flags);
        std::memcpy(out, pw.c_str(), pw.size() + 1);
        return PW_OK;
    }
    catch (const std::invalid_argument&) {
        return PW_ERR_INVALID_ARG;
    }
    catch (const std::runtime_error&) {
        return PW_ERR_RNG_FAILED;
    }
    catch (...) {
        return PW_ERR_INTERNAL;
    }
}

double pw_entropy(int length, int flags) {
    if (length <= 0) return -1.0;
    Charset cs = build_charset(flags);
    if (cs.all.empty()) return -1.0;
    return static_cast<double>(length) *
           std::log2(static_cast<double>(cs.all.size()));
}

const char* pw_version(void) {
    return "1.0.0";
}

}  // extern "C"
